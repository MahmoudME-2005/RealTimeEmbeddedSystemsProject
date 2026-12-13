#ifndef RELAYS_H
#define RELAYS_H

#include <stdint.h>

/* ==========================================================================
 * Member 1 Contract — Relay & Appliance Output Driver (relays.c)
 * Hardware: PA2 (Lamp relay IN), PA3 (Plug relay IN)
 *
 * NOTE: PA2/PA3 share GPIO Port A with Member 2 (PA4).
 *       Always use bitwise |= and &= ~ on Port A registers!
 * ========================================================================== */

/* Configure PA2 and PA3 as digital outputs with BOTH relays safely OFF. */
void Relays_Init(void);

/* Set lamp relay state: on = 1 (ON), on = 0 (OFF).
 * Handle active-low vs. active-high relay board polarity inside relays.c. */
void Relays_SetLamp(uint8_t on);

/* Set plug relay state: on = 1 (ON), on = 0 (OFF).
 * Handle active-low vs. active-high relay board polarity inside relays.c. */
void Relays_SetPlug(uint8_t on);

/* Return actual logical lamp state: 1 (ON) or 0 (OFF). */
uint8_t Relays_GetLamp(void);

/* Return actual logical plug state: 1 (ON) or 0 (OFF). */
uint8_t Relays_GetPlug(void);

#endif /* RELAYS_H */
