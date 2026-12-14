#include <stdint.h>
#include "tm4c123gh6pm.h"
#include "board_pins.h"
#include "door.h"

/* Member 2: magnetic door switch on PA4 (other wire to GND)
 * Internal pull-up: contact closed -> PA4 reads 0, contact open -> PA4 reads 1 */

/* Pin level when the door is closed (magnet near).
 * Change to 1 if your sensor works the other way round. */
#define DOOR_CLOSED_LEVEL   0U

static DoorState_t s_state;       /* confirmed (debounced) state        */
static DoorState_t s_last_raw;    /* last reading taken from the pin    */
static uint32_t    s_change_ms;   /* when the reading last changed      */

static DoorState_t Door_ReadRaw(void)
{
    uint32_t level = ((GPIO_PORTA_DATA_R & PIN_DOOR_SWITCH_MASK) != 0U) ? 1U : 0U;

    return (level == DOOR_CLOSED_LEVEL) ? DOOR_STATE_CLOSED : DOOR_STATE_OPEN;
}

void Door_Init(void)
{
    volatile uint32_t delay;

    /* Enable Port A clock and wait until the port is ready */
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0;
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0U) {}

    /* PA4 only: digital input with pull-up (PA2/PA3 belong to the relays) */
    GPIO_PORTA_DIR_R   &= ~PIN_DOOR_SWITCH_MASK;
    GPIO_PORTA_AFSEL_R &= ~PIN_DOOR_SWITCH_MASK;
    GPIO_PORTA_AMSEL_R &= ~PIN_DOOR_SWITCH_MASK;
    GPIO_PORTA_PUR_R   |=  PIN_DOOR_SWITCH_MASK;
    GPIO_PORTA_DEN_R   |=  PIN_DOOR_SWITCH_MASK;

    /* Short wait so the pull-up can raise the pin before the first read */
    for (delay = 0U; delay < 1000U; delay++) {}

    /* Take the starting state without reporting it as a change */
    s_state     = Door_ReadRaw();
    s_last_raw  = s_state;
    s_change_ms = 0U;
}

uint8_t Door_Update(uint32_t now_ms)
{
    DoorState_t raw = Door_ReadRaw();

    /* Reading moved (real change or bounce): restart the timer */
    if (raw != s_last_raw) {
        s_last_raw  = raw;
        s_change_ms = now_ms;
        return 0U;
    }

    /* Accept a new state only after it stays stable long enough */
    if ((raw != s_state) && ((now_ms - s_change_ms) >= DOOR_DEBOUNCE_MS)) {
        s_state = raw;
        return 1U;
    }

    return 0U;
}

DoorState_t Door_GetState(void)
{
    return s_state;
}
