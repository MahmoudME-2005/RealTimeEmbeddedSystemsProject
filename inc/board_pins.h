#ifndef BOARD_PINS_H
#define BOARD_PINS_H

/* ==========================================================================
 * CSE322 — Home Appliances Control (TM4C123GH6PM)
 * Shared Hardware Pin Map, Clock & Protocol Constants
 *
 * LOCKED CONTRACT: Do not modify without team agreement (Member 5 owns).
 * ========================================================================== */

/* --- System Clock & Timing (16 MHz PIOSC, 1 ms SysTick) ------------------- */
#define SYSCLK_HZ               16000000UL
#define SYSTICK_TICK_HZ         1000UL
#define SYSTICK_RELOAD_1MS      ((SYSCLK_HZ / SYSTICK_TICK_HZ) - 1UL) /* 15999 */
#define TEMP_REPORT_PERIOD_MS   1000UL
#define DOOR_DEBOUNCE_MS        30UL

/* --- UART1 (HC-05 Bluetooth) @ 16 MHz, 9600 baud, 8N1 --------------------- */
/* BRD = 16,000,000 / (16 * 9600) = 104.166667                                */
/* IBRD = 104, FBRD = round(0.166667 * 64) = 11                               */
#define UART1_BAUD_RATE         9600UL
#define UART1_IBRD_VAL          104U
#define UART1_FBRD_VAL          11U
#define UART1_RX_BUF_SIZE       64U

/* --- GPIO Port A (SHARED by Member 1 & Member 2!) ------------------------- */
/* IMPORTANT: Both relays.c and door.c MUST use bitwise |= and &= ~ only!     */
#define PIN_LAMP_RELAY_MASK     (1U << 2)   /* PA2 -> Lamp relay IN (Member 1) */
#define PIN_PLUG_RELAY_MASK     (1U << 3)   /* PA3 -> Plug relay IN (Member 1) */
#define PIN_DOOR_SWITCH_MASK    (1U << 4)   /* PA4 -> Door switch   (Member 2) */

/* --- GPIO Port E (Member 3: LM35 ADC0 AIN0) ------------------------------- */
#define PIN_LM35_ADC_MASK       (1U << 3)   /* PE3 -> LM35 OUT (AIN0)          */
#define LM35_ADC_CHANNEL        0U          /* AIN0                            */

/* --- GPIO Port B (Member 4: HC-05 UART1) ---------------------------------- */
#define PIN_UART1_RX_MASK       (1U << 0)   /* PB0 (U1Rx) <- HC-05 TXD         */
#define PIN_UART1_TX_MASK       (1U << 1)   /* PB1 (U1Tx) -> HC-05 RXD         */

/* --- Temperature Limit Defaults & Bounds (Whole Degrees Celsius) ---------- */
#define DEFAULT_TEMP_LIMIT_C    30
#define TEMP_LIMIT_MIN_C        0
#define TEMP_LIMIT_MAX_C        150

#endif /* BOARD_PINS_H */
