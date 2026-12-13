#include <stddef.h>
#include "comm_uart1.h"

/* ==========================================================================
 * Stage-1 Stub for Member 4 (comm_uart1.c)
 * Replace this file with src/comm_uart1.c once Member 4 completes UART1.
 * ========================================================================== */

void Comm_Init(void)
{
}

uint8_t Comm_PollCommand(AppCommand_t *out_cmd)
{
    if (out_cmd != NULL) {
        out_cmd->type  = CMD_NONE;
        out_cmd->value = 0;
    }
    return 0U;
}

void Comm_SendAckLamp(uint8_t on)
{
    (void)on;
}

void Comm_SendAckPlug(uint8_t on)
{
    (void)on;
}

void Comm_SendAckLimit(int16_t limit_c)
{
    (void)limit_c;
}

void Comm_SendTemp(int16_t temp_c_x10)
{
    (void)temp_c_x10;
}

void Comm_SendDoor(DoorState_t state)
{
    (void)state;
}

void Comm_SendAlarm(uint8_t active)
{
    (void)active;
}

void Comm_SendStatus(const SystemState_t *state)
{
    (void)state;
}
