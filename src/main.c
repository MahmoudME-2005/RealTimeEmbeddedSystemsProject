#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "board_pins.h"
#include "app_core.h"

/* ==========================================================================
 * Member 5 — TM4C123GH6PM Entry Point, 16 MHz Clock & 1 ms SysTick Timer
 * Target IDE: IAR Embedded Workbench for ARM (direct register style)
 * ========================================================================== */

#if defined(__ICCARM__)
  #include <intrinsics.h>
  #define SYS_DISABLE_IRQ()     __disable_interrupt()
  #define SYS_ENABLE_IRQ()      __enable_interrupt()
#elif defined(__GNUC__)
  #define SYS_DISABLE_IRQ()     __asm volatile ("cpsid i")
  #define SYS_ENABLE_IRQ()      __asm volatile ("cpsie i")
#else
  #define SYS_DISABLE_IRQ()     ((void)0)
  #define SYS_ENABLE_IRQ()      ((void)0)
#endif

static volatile uint32_t g_ms_ticks     = 0UL;
static volatile uint32_t g_ms_accum     = 0UL;
static volatile uint8_t  g_tick_1s_flag = 0U;

/* Ensure the MCU runs from the 16 MHz Precision Internal Oscillator (PIOSC) */
static void System_ClockInit16MHz(void)
{
    SYSCTL_RCC2_R &= ~SYSCTL_RCC2_USERCC2;
    SYSCTL_RCC_R  |=  SYSCTL_RCC_BYPASS;
    SYSCTL_RCC_R  &= ~SYSCTL_RCC_USESYSDIV;
    SYSCTL_RCC_R   = (SYSCTL_RCC_R & ~SYSCTL_RCC_OSCSRC_M) | SYSCTL_RCC_OSCSRC_INT;
    SYSCTL_RCC_R  |=  SYSCTL_RCC_PWRDN;
}

/* Configure ARM Cortex-M4 SysTick for an exact 1.000 ms interrupt @ 16 MHz */
static void System_SysTickInit1ms(void)
{
    NVIC_ST_CTRL_R    = 0UL;
    NVIC_ST_RELOAD_R  = SYSTICK_RELOAD_1MS;
    NVIC_ST_CURRENT_R = 0UL;
    NVIC_ST_CTRL_R    = NVIC_ST_CTRL_ENABLE | NVIC_ST_CTRL_INTEN | NVIC_ST_CTRL_CLK_SRC;
}

/* IAR/CMSIS SysTick vector handler (runs every 1 ms) */
void SysTick_Handler(void)
{
    g_ms_ticks++;
    g_ms_accum++;
    if (g_ms_accum >= TEMP_REPORT_PERIOD_MS) {
        g_ms_accum     = 0UL;
        g_tick_1s_flag = 1U;
    }
}

uint32_t System_GetMillis(void)
{
    return g_ms_ticks;
}

int main(void)
{
    uint8_t tick_1s = 0U;

    SYS_DISABLE_IRQ();

    System_ClockInit16MHz();
    App_Init();
    System_SysTickInit1ms();

    SYS_ENABLE_IRQ();

    while (1) {
        /* Atomically consume the 1-second periodic flag */
        SYS_DISABLE_IRQ();
        tick_1s        = g_tick_1s_flag;
        g_tick_1s_flag = 0U;
        SYS_ENABLE_IRQ();

        App_Step(System_GetMillis(), tick_1s);
    }
}
