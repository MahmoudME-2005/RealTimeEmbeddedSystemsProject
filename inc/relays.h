#ifndef RELAY_H_
#define RELAY_H_

#include <stdint.h>
#include "board_pins.h"

#ifndef RELAY_ACTIVE_LOW
#define RELAY_ACTIVE_LOW 0U
#endif

void Relays_Init(void);
void Relays_SetLamp(uint8_t state);
void Relays_SetPlug(uint8_t state);
uint8_t Relays_GetLamp(void);
uint8_t Relays_GetPlug(void);

#endif /* RELAY_H_ */