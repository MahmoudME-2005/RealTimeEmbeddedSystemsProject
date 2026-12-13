#ifndef DOOR_H
#define DOOR_H

#include <stdint.h>
#include "system_state.h"

/* ==========================================================================
 * Member 2 Contract — Magnetic Door Sensor & Debounce Driver (door.c)
 * Hardware: PA4 (Digital input with internal pull-up; other wire to GND)
 *
 * NOTE: PA4 shares GPIO Port A with Member 1 (PA2, PA3).
 *       Always use bitwise |= and &= ~ on Port A registers!
 * ========================================================================== */

/* Configure PA4 as digital input with internal pull-up enabled and latch the
 * initial physical door state (must NOT trigger a false change on boot). */
void Door_Init(void);

/* Non-blocking debounce update called frequently from main loop.
 * Uses now_ms (from System_GetMillis()) and DOOR_DEBOUNCE_MS.
 * Returns 1 ONLY when the debounced state has changed (OPEN <-> CLOSED);
 * returns 0 otherwise. */
uint8_t Door_Update(uint32_t now_ms);

/* Return the latest confirmed (debounced) door state. */
DoorState_t Door_GetState(void);

#endif /* DOOR_H */
