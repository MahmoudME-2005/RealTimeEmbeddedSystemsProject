#include "relays.h"

/* ==========================================================================
 * Stage-1 Stub for Member 1 (relays.c)
 * Replace this file with src/relays.c once Member 1 completes PA2/PA3 driver.
 * ========================================================================== */

static uint8_t s_lamp_on = 0U;
static uint8_t s_plug_on = 0U;

void Relays_Init(void)
{
    s_lamp_on = 0U;
    s_plug_on = 0U;
}

void Relays_SetLamp(uint8_t on)
{
    s_lamp_on = (on != 0U) ? 1U : 0U;
}

void Relays_SetPlug(uint8_t on)
{
    s_plug_on = (on != 0U) ? 1U : 0U;
}

uint8_t Relays_GetLamp(void)
{
    return s_lamp_on;
}

uint8_t Relays_GetPlug(void)
{
    return s_plug_on;
}
