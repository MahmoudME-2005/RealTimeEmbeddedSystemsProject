#ifndef APP_CORE_H
#define APP_CORE_H

#include <stdint.h>
#include "system_state.h"

/* ==========================================================================
 * Member 5 — System Core, Scheduler & Time Base (app_core.c / main.c)
 * ========================================================================== */

/* Initialize all peripheral drivers and populate initial shared system state. */
void App_Init(void);

/* Execute one non-blocking iteration of the main control loop:
 *   1. Dispatch all pending Bluetooth commands (LAMP, PLUG, LIMIT, STATUS?)
 *   2. Update door debounce state and transmit DOOR:OPEN / DOOR:CLOSED on change
 *   3. On 1-second tick, read LM35 temperature, transmit TEMP:<xx.x>, and
 *      transmit ALARM:1 / ALARM:0 on threshold crossing. */
void App_Step(uint32_t now_ms, uint8_t tick_1s_elapsed);

/* Read-only access to the current system state (useful for diagnostics/tests). */
const SystemState_t *App_GetState(void);

/* Monotonic millisecond counter provided by main.c SysTick ISR (1 ms resolution).
 * Available to Member 2 (door.c) or any driver needing non-blocking timing. */
uint32_t System_GetMillis(void);

#endif /* APP_CORE_H */
