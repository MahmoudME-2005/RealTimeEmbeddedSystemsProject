#include "door.h"

/* ==========================================================================
 * Stage-1 Stub for Member 2 (door.c)
 * Replace this file with src/door.c once Member 2 completes PA4 debounce.
 * ========================================================================== */

static DoorState_t s_door_state = DOOR_STATE_CLOSED;

void Door_Init(void)
{
    s_door_state = DOOR_STATE_CLOSED;
}

uint8_t Door_Update(uint32_t now_ms)
{
    (void)now_ms;
    return 0U;
}

DoorState_t Door_GetState(void)
{
    return s_door_state;
}
