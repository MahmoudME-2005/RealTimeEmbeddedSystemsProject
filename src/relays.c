#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "relays.h"

#ifndef PIN_LAMP_RELAY_MASK
#define PIN_LAMP_RELAY_MASK (1U << 2)
#endif

#ifndef PIN_PLUG_RELAY_MASK
#define PIN_PLUG_RELAY_MASK (1U << 3)
#endif

#define GPIOA_CLOCK_BIT (1U << 0)

static uint8_t g_lamp_on = 0U;
static uint8_t g_plug_on = 0U;

static uint8_t Relay_LogicalToPinLevel(uint8_t logical_on)
{
    uint8_t active = (logical_on != 0U) ? 1U : 0U;
#if RELAY_ACTIVE_LOW
    return (active != 0U) ? 0U : 1U;
#else
    return active;
#endif
}

static void Relay_ApplyPinMask(uint8_t pin_mask, uint8_t logical_on)
{
    uint8_t pin_level = Relay_LogicalToPinLevel(logical_on);

    /* Modify only this relay's bit on Port A so PA4 stays untouched */
    if (pin_level != 0U)
    {
        GPIO_PORTA_DATA_R |= pin_mask;
    }
    else
    {
        GPIO_PORTA_DATA_R &= (uint32_t)(~pin_mask);
    }
}

void Relays_Init(void)
{
    /* Enable clock to GPIO Port A and wait until ready */
    SYSCTL_RCGCGPIO_R |= GPIOA_CLOCK_BIT;
    while ((SYSCTL_PRGPIO_R & GPIOA_CLOCK_BIT) == 0U)
    {
    }

    /* Configure PA2 (Lamp) and PA3 (Plug) as digital outputs */
    GPIO_PORTA_DIR_R |= (PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK);
    GPIO_PORTA_DEN_R |= (PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK);

    /* Safe boot state: both appliances start OFF (logical 0) */
    g_lamp_on = 0U;
    g_plug_on = 0U;
    Relay_ApplyPinMask(PIN_LAMP_RELAY_MASK, g_lamp_on);
    Relay_ApplyPinMask(PIN_PLUG_RELAY_MASK, g_plug_on);
}

void Relays_SetLamp(uint8_t state)
{
    g_lamp_on = (state != 0U) ? 1U : 0U;
    Relay_ApplyPinMask(PIN_LAMP_RELAY_MASK, g_lamp_on);
}

void Relays_SetPlug(uint8_t state)
{
    g_plug_on = (state != 0U) ? 1U : 0U;
    Relay_ApplyPinMask(PIN_PLUG_RELAY_MASK, g_plug_on);
}

uint8_t Relays_GetLamp(void)
{
    return g_lamp_on;
}

uint8_t Relays_GetPlug(void)
{
    return g_plug_on;
}