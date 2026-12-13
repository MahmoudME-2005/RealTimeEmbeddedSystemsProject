#include <stddef.h>
#include "app_core.h"
#include "board_pins.h"
#include "relays.h"
#include "door.h"
#include "temp.h"
#include "comm_uart1.h"

/* Cap commands drained per main-loop iteration so bursts never starve timing */
#define APP_MAX_CMDS_PER_STEP   8U

static SystemState_t g_state;

static void App_HandleCommand(const AppCommand_t *cmd)
{
    uint8_t new_alarm = 0U;

    switch (cmd->type) {
    case CMD_LAMP: {
        uint8_t target = (cmd->value != 0) ? 1U : 0U;
        Relays_SetLamp(target);
        g_state.lamp_on = (Relays_GetLamp() != 0U) ? 1U : 0U;
        Comm_SendAckLamp(g_state.lamp_on);
        break;
    }

    case CMD_PLUG: {
        uint8_t target = (cmd->value != 0) ? 1U : 0U;
        Relays_SetPlug(target);
        g_state.plug_on = (Relays_GetPlug() != 0U) ? 1U : 0U;
        Comm_SendAckPlug(g_state.plug_on);
        break;
    }

    case CMD_LIMIT: {
        if ((cmd->value < TEMP_LIMIT_MIN_C) || (cmd->value > TEMP_LIMIT_MAX_C)) {
            /* Ignore out-of-range limit without sending a misleading ACK */
            break;
        }
        Temp_SetLimit(cmd->value);
        g_state.temp_limit_c = Temp_GetLimit();
        Comm_SendAckLimit(g_state.temp_limit_c);

        /* Immediately re-evaluate alarm against the latest temperature */
        if (Temp_UpdateAlarm(g_state.temp_c_x10, &new_alarm) != 0U) {
            g_state.alarm_active = new_alarm;
            Comm_SendAlarm(g_state.alarm_active);
        } else {
            g_state.alarm_active = new_alarm;
        }
        break;
    }

    case CMD_STATUS: {
        /* Refresh snapshot from module getters before sending 5-line reply */
        g_state.lamp_on      = (Relays_GetLamp() != 0U) ? 1U : 0U;
        g_state.plug_on      = (Relays_GetPlug() != 0U) ? 1U : 0U;
        g_state.door_state   = Door_GetState();
        g_state.temp_limit_c = Temp_GetLimit();
        g_state.alarm_active = (Temp_GetAlarmState() != 0U) ? 1U : 0U;
        Comm_SendStatus(&g_state);
        break;
    }

    case CMD_NONE:
    default:
        break;
    }
}

void App_Init(void)
{
    uint8_t initial_alarm = 0U;

    /* 1. Initialize hardware drivers in safe order (relays default OFF) */
    Relays_Init();
    Door_Init();
    Temp_Init(DEFAULT_TEMP_LIMIT_C);
    Comm_Init();

    /* 2. Populate initial shared state so an immediate STATUS? is accurate */
    g_state.lamp_on      = (Relays_GetLamp() != 0U) ? 1U : 0U;
    g_state.plug_on      = (Relays_GetPlug() != 0U) ? 1U : 0U;
    g_state.door_state   = Door_GetState();
    g_state.temp_limit_c = Temp_GetLimit();
    g_state.temp_c_x10   = Temp_ReadCelsiusX10();

    /* Latch initial alarm state silently (no unsolicited boot message) */
    (void)Temp_UpdateAlarm(g_state.temp_c_x10, &initial_alarm);
    g_state.alarm_active = initial_alarm;
}

void App_Step(uint32_t now_ms, uint8_t tick_1s_elapsed)
{
    AppCommand_t cmd;
    uint8_t processed = 0U;
    uint8_t new_alarm = 0U;

    /* 1. Poll and dispatch incoming Bluetooth commands */
    while ((processed < APP_MAX_CMDS_PER_STEP) && (Comm_PollCommand(&cmd) != 0U)) {
        App_HandleCommand(&cmd);
        processed++;
    }

    /* 2. Update debounced door state and report any confirmed transition */
    if (Door_Update(now_ms) != 0U) {
        g_state.door_state = Door_GetState();
        Comm_SendDoor(g_state.door_state);
    }

    /* 3. Every 1.0 second: sample temperature, report TEMP:, check ALARM: */
    if (tick_1s_elapsed != 0U) {
        g_state.temp_c_x10 = Temp_ReadCelsiusX10();
        Comm_SendTemp(g_state.temp_c_x10);

        if (Temp_UpdateAlarm(g_state.temp_c_x10, &new_alarm) != 0U) {
            g_state.alarm_active = new_alarm;
            Comm_SendAlarm(g_state.alarm_active);
        } else {
            g_state.alarm_active = new_alarm;
        }
    }
}

const SystemState_t *App_GetState(void)
{
    return &g_state;
}
