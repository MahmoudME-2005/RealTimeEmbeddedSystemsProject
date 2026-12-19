#include <stddef.h>
#include "temp.h"
#include "board_pins.h"
#include "tm4c123gh6pm.h"

/* ==========================================================================
 * Member 3 — LM35 ADC & Temperature Alarm Module (src/temp.c)
 * Board: TM4C123GH6PM, LM35 OUT -> PE3 (ADC0 channel AIN0), 10 mV / deg C
 *
 * Merged & adapted to locked inc/temp.h contract:
 *   - Fixed header include ("temp.h" instead of "tempreture.h")
 *   - Added SYSCTL_PRGPIO_R / SYSCTL_PRADC_R readiness polling (prevents BusFault)
 *   - Preserved 16-sample software averaging with nearest-tenth integer rounding
 * ========================================================================== */

#define ADC_SAMPLES         16UL
#define ADC_MAX_COUNT       4095UL
#define ADC_VREF_MV         3300UL
#define ADC_SS3_MASK        0x08UL
#define ADC_SS3_EMUX_MASK   0xF000UL
#define ADC_SSCTL3_IE0_END0 0x06UL

static int16_t s_limit_c     = DEFAULT_TEMP_LIMIT_C;
static uint8_t s_alarm_state = 0U;

/* Trigger one software conversion on ADC0 Sample Sequencer 3 (12-bit: 0..4095) */
static uint32_t ADC_ReadOnce(void)
{
    uint32_t value;

    ADC0_PSSI_R = ADC_SS3_MASK;
    while ((ADC0_RIS_R & ADC_SS3_MASK) == 0UL) {
        /* Wait for conversion complete */
    }
    value = (uint32_t)(ADC0_SSFIFO3_R & 0x0FFFUL);
    ADC0_ISC_R = ADC_SS3_MASK;
    return value;
}

void Temp_Init(int16_t default_limit_c)
{
    s_limit_c     = default_limit_c;
    s_alarm_state = 0U;

    /* 1. Enable clocks for GPIO Port E and ADC0 and wait until ready */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R4;
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R4) == 0UL) {}

    SYSCTL_RCGCADC_R |= SYSCTL_RCGCADC_R0;
    while ((SYSCTL_PRADC_R & SYSCTL_PRADC_R0) == 0UL) {}

    /* 2. Configure PE3 (AIN0) as analog input */
    GPIO_PORTE_DIR_R   &= ~PIN_LM35_ADC_MASK;
    GPIO_PORTE_AFSEL_R |=  PIN_LM35_ADC_MASK;
    GPIO_PORTE_DEN_R   &= ~PIN_LM35_ADC_MASK;
    GPIO_PORTE_AMSEL_R |=  PIN_LM35_ADC_MASK;

    /* 3. Configure ADC0 clock (16 MHz PIOSC), sample rate (125 ksps), and SS3 */
    ADC0_PC_R     =  ADC_PC_SR_125K;
    ADC0_SSPRI_R  =  0x0123UL;
    ADC0_ACTSS_R  &= ~ADC_SS3_MASK;
    ADC0_EMUX_R   &= ~ADC_SS3_EMUX_MASK;
    ADC0_SSMUX3_R  =  LM35_ADC_CHANNEL;
    ADC0_SSCTL3_R  =  ADC_SSCTL3_IE0_END0;
    ADC0_CTL_R    &= ~ADC_CTL_VREF_M;
    ADC0_CC_R      =  ADC_CC_CS_PIOSC;
    ADC0_ISC_R     =  ADC_SS3_MASK;
    ADC0_ACTSS_R  |=  ADC_SS3_MASK;
}

int16_t Temp_ReadCelsiusX10(void)
{
    uint32_t sum = 0UL;
    uint32_t i;
    uint32_t denom = ADC_SAMPLES * ADC_MAX_COUNT;
    uint32_t tenths;

    for (i = 0UL; i < ADC_SAMPLES; i++) {
        sum += ADC_ReadOnce();
    }

    /* LM35 outputs 10 mV/deg C (1 mV == 0.1 deg C), so mV == tenths of deg C */
    tenths = ((sum * ADC_VREF_MV) + (denom / 2UL)) / denom;
    return (int16_t)tenths;
}

void Temp_SetLimit(int16_t limit_c)
{
    s_limit_c = limit_c;
}

int16_t Temp_GetLimit(void)
{
    return s_limit_c;
}

uint8_t Temp_UpdateAlarm(int16_t temp_c_x10, uint8_t *out_alarm_state)
{
    int32_t limit_x10 = (int32_t)s_limit_c * 10L;
    uint8_t evaluated = ((int32_t)temp_c_x10 > limit_x10) ? 1U : 0U;
    uint8_t changed   = (evaluated != s_alarm_state) ? 1U : 0U;

    s_alarm_state = evaluated;
    if (out_alarm_state != NULL) {
        *out_alarm_state = s_alarm_state;
    }
    return changed;
}

uint8_t Temp_GetAlarmState(void)
{
    return s_alarm_state;
}