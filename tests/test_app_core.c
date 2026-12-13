#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app_core.h"
#include "board_pins.h"
#include "relays.h"
#include "door.h"
#include "temp.h"
#include "comm_uart1.h"

/* ==========================================================================
 * Automated Host Unit Test Suite for Member 5 (app_core.c)
 * Build & Run:
 *   gcc -Wall -Wextra -Werror -std=c99 -Iinc src/app_core.c tests/test_app_core.c -o tests/test_app_core.exe
 *   .\tests\test_app_core.exe
 * ========================================================================== */

/* --- Mock Hardware & UART Capture Buffers --------------------------------- */
#define MAX_TX_LOG   32
#define MAX_RX_QUEUE 16

static char         g_tx_log[MAX_TX_LOG][64];
static int          g_tx_count = 0;

static AppCommand_t g_rx_queue[MAX_RX_QUEUE];
static int          g_rx_head = 0;
static int          g_rx_tail = 0;

static uint8_t      m_lamp_on = 0U;
static uint8_t      m_plug_on = 0U;
static DoorState_t  m_door_state = DOOR_STATE_CLOSED;
static uint8_t      m_door_changed = 0U;
static int16_t      m_temp_c_x10 = 250;
static int16_t      m_temp_limit_c = DEFAULT_TEMP_LIMIT_C;
static uint8_t      m_alarm_state = 0U;

static void mock_reset(void)
{
    g_tx_count     = 0;
    g_rx_head      = 0;
    g_rx_tail      = 0;
    m_lamp_on      = 0U;
    m_plug_on      = 0U;
    m_door_state   = DOOR_STATE_CLOSED;
    m_door_changed = 0U;
    m_temp_c_x10   = 250;
    m_temp_limit_c = DEFAULT_TEMP_LIMIT_C;
    m_alarm_state  = 0U;
}

static void mock_clear_tx(void)
{
    g_tx_count = 0;
}

static void mock_push_cmd(AppCmdType_t type, int16_t value)
{
    assert(g_rx_tail < MAX_RX_QUEUE);
    g_rx_queue[g_rx_tail].type  = type;
    g_rx_queue[g_rx_tail].value = value;
    g_rx_tail++;
}

static void log_tx_line(const char *line)
{
    assert(g_tx_count < MAX_TX_LOG);
    snprintf(g_tx_log[g_tx_count], sizeof(g_tx_log[0]), "%s", line);
    g_tx_count++;
}

static void format_temp_line(char *buf, size_t sz, int16_t temp_c_x10)
{
    int16_t abs_val = (temp_c_x10 < 0) ? (int16_t)(-temp_c_x10) : temp_c_x10;
    int16_t whole   = (int16_t)(abs_val / 10);
    int16_t frac    = (int16_t)(abs_val % 10);
    if (temp_c_x10 < 0) {
        snprintf(buf, sz, "TEMP:-%d.%d\n", (int)whole, (int)frac);
    } else {
        snprintf(buf, sz, "TEMP:%d.%d\n", (int)whole, (int)frac);
    }
}

/* --- Mock Implementations of Members 1-4 ---------------------------------- */
void Relays_Init(void)            { m_lamp_on = 0U; m_plug_on = 0U; }
void Relays_SetLamp(uint8_t on)   { m_lamp_on = on ? 1U : 0U; }
void Relays_SetPlug(uint8_t on)   { m_plug_on = on ? 1U : 0U; }
uint8_t Relays_GetLamp(void)      { return m_lamp_on; }
uint8_t Relays_GetPlug(void)      { return m_plug_on; }

void Door_Init(void)              { m_door_changed = 0U; }
DoorState_t Door_GetState(void)   { return m_door_state; }
uint8_t Door_Update(uint32_t now_ms)
{
    (void)now_ms;
    if (m_door_changed != 0U) {
        m_door_changed = 0U;
        return 1U;
    }
    return 0U;
}

void Temp_Init(int16_t default_limit_c)
{
    m_temp_limit_c = default_limit_c;
    m_alarm_state  = 0U;
}
int16_t Temp_ReadCelsiusX10(void) { return m_temp_c_x10; }
void Temp_SetLimit(int16_t lim)   { m_temp_limit_c = lim; }
int16_t Temp_GetLimit(void)       { return m_temp_limit_c; }
uint8_t Temp_GetAlarmState(void)  { return m_alarm_state; }
uint8_t Temp_UpdateAlarm(int16_t temp_c_x10, uint8_t *out_alarm_state)
{
    uint8_t evaluated = ((int32_t)temp_c_x10 > ((int32_t)m_temp_limit_c * 10L)) ? 1U : 0U;
    uint8_t changed   = (evaluated != m_alarm_state) ? 1U : 0U;
    m_alarm_state = evaluated;
    if (out_alarm_state != NULL) {
        *out_alarm_state = m_alarm_state;
    }
    return changed;
}

void Comm_Init(void) {}

uint8_t Comm_PollCommand(AppCommand_t *out_cmd)
{
    if (g_rx_head < g_rx_tail) {
        *out_cmd = g_rx_queue[g_rx_head++];
        return 1U;
    }
    return 0U;
}

void Comm_SendAckLamp(uint8_t on)
{
    log_tx_line(on ? "ACK:LAMP:1\n" : "ACK:LAMP:0\n");
}

void Comm_SendAckPlug(uint8_t on)
{
    log_tx_line(on ? "ACK:PLUG:1\n" : "ACK:PLUG:0\n");
}

void Comm_SendAckLimit(int16_t limit_c)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "ACK:LIMIT:%d\n", (int)limit_c);
    log_tx_line(buf);
}

void Comm_SendTemp(int16_t temp_c_x10)
{
    char buf[32];
    format_temp_line(buf, sizeof(buf), temp_c_x10);
    log_tx_line(buf);
}

void Comm_SendDoor(DoorState_t state)
{
    log_tx_line((state == DOOR_STATE_OPEN) ? "DOOR:OPEN\n" : "DOOR:CLOSED\n");
}

void Comm_SendAlarm(uint8_t active)
{
    log_tx_line(active ? "ALARM:1\n" : "ALARM:0\n");
}

void Comm_SendStatus(const SystemState_t *state)
{
    char buf[32];
    log_tx_line(state->lamp_on ? "LAMP:1\n" : "LAMP:0\n");
    log_tx_line(state->plug_on ? "PLUG:1\n" : "PLUG:0\n");
    log_tx_line((state->door_state == DOOR_STATE_OPEN) ? "DOOR:OPEN\n" : "DOOR:CLOSED\n");
    format_temp_line(buf, sizeof(buf), state->temp_c_x10);
    log_tx_line(buf);
    log_tx_line(state->alarm_active ? "ALARM:1\n" : "ALARM:0\n");
}

/* --- Test Cases ----------------------------------------------------------- */

static void test_boot_state(void)
{
    mock_reset();
    m_temp_c_x10 = 245; /* 24.5 C */
    App_Init();

    const SystemState_t *st = App_GetState();
    assert(st->lamp_on == 0U);
    assert(st->plug_on == 0U);
    assert(st->door_state == DOOR_STATE_CLOSED);
    assert(st->temp_c_x10 == 245);
    assert(st->temp_limit_c == DEFAULT_TEMP_LIMIT_C);
    assert(st->alarm_active == 0U);
    assert(g_tx_count == 0); /* No unsolicited boot UART messages */
    printf("[PASS] test_boot_state\n");
}

static void test_lamp_and_plug_commands(void)
{
    mock_reset();
    App_Init();

    mock_push_cmd(CMD_LAMP, 1);
    mock_push_cmd(CMD_PLUG, 1);
    mock_push_cmd(CMD_LAMP, 0);
    mock_push_cmd(CMD_PLUG, 0);
    App_Step(10UL, 0U);

    assert(g_tx_count == 4);
    assert(strcmp(g_tx_log[0], "ACK:LAMP:1\n") == 0);
    assert(strcmp(g_tx_log[1], "ACK:PLUG:1\n") == 0);
    assert(strcmp(g_tx_log[2], "ACK:LAMP:0\n") == 0);
    assert(strcmp(g_tx_log[3], "ACK:PLUG:0\n") == 0);
    assert(App_GetState()->lamp_on == 0U);
    assert(App_GetState()->plug_on == 0U);
    printf("[PASS] test_lamp_and_plug_commands\n");
}

static void test_periodic_temp_and_alarm_edges(void)
{
    mock_reset();
    m_temp_c_x10 = 299; /* 29.9 C */
    App_Init();

    /* Tick 1: 29.9 C <= 30 -> TEMP only */
    App_Step(1000UL, 1U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "TEMP:29.9\n") == 0);

    /* Tick 2: 30.0 C == 30 -> still <= limit, TEMP only */
    mock_clear_tx();
    m_temp_c_x10 = 300;
    App_Step(2000UL, 1U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "TEMP:30.0\n") == 0);
    assert(App_GetState()->alarm_active == 0U);

    /* Tick 3: 30.1 C > 30 -> TEMP + ALARM:1 */
    mock_clear_tx();
    m_temp_c_x10 = 301;
    App_Step(3000UL, 1U);
    assert(g_tx_count == 2);
    assert(strcmp(g_tx_log[0], "TEMP:30.1\n") == 0);
    assert(strcmp(g_tx_log[1], "ALARM:1\n") == 0);
    assert(App_GetState()->alarm_active == 1U);

    /* Tick 4: 31.5 C > 30 -> TEMP only (no duplicate ALARM:1) */
    mock_clear_tx();
    m_temp_c_x10 = 315;
    App_Step(4000UL, 1U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "TEMP:31.5\n") == 0);

    /* Tick 5: 30.0 C <= 30 -> TEMP + ALARM:0 */
    mock_clear_tx();
    m_temp_c_x10 = 300;
    App_Step(5000UL, 1U);
    assert(g_tx_count == 2);
    assert(strcmp(g_tx_log[0], "TEMP:30.0\n") == 0);
    assert(strcmp(g_tx_log[1], "ALARM:0\n") == 0);
    assert(App_GetState()->alarm_active == 0U);

    printf("[PASS] test_periodic_temp_and_alarm_edges\n");
}

static void test_limit_command_and_bounds(void)
{
    mock_reset();
    m_temp_c_x10 = 275; /* 27.5 C */
    App_Init();

    /* Lower limit to 25 -> ACK:LIMIT:25 + immediate ALARM:1 */
    mock_push_cmd(CMD_LIMIT, 25);
    App_Step(100UL, 0U);
    assert(g_tx_count == 2);
    assert(strcmp(g_tx_log[0], "ACK:LIMIT:25\n") == 0);
    assert(strcmp(g_tx_log[1], "ALARM:1\n") == 0);
    assert(App_GetState()->alarm_active == 1U);

    /* Raise limit to 28 -> ACK:LIMIT:28 + immediate ALARM:0 */
    mock_clear_tx();
    mock_push_cmd(CMD_LIMIT, 28);
    App_Step(200UL, 0U);
    assert(g_tx_count == 2);
    assert(strcmp(g_tx_log[0], "ACK:LIMIT:28\n") == 0);
    assert(strcmp(g_tx_log[1], "ALARM:0\n") == 0);
    assert(App_GetState()->alarm_active == 0U);

    /* Raise limit to 35 -> ACK:LIMIT:35 only (no ALARM change) */
    mock_clear_tx();
    mock_push_cmd(CMD_LIMIT, 35);
    App_Step(300UL, 0U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "ACK:LIMIT:35\n") == 0);

    /* Out-of-range limits ignored silently */
    mock_clear_tx();
    mock_push_cmd(CMD_LIMIT, -1);
    mock_push_cmd(CMD_LIMIT, 151);
    App_Step(400UL, 0U);
    assert(g_tx_count == 0);
    assert(App_GetState()->temp_limit_c == 35);

    printf("[PASS] test_limit_command_and_bounds\n");
}

static void test_door_events(void)
{
    mock_reset();
    App_Init();

    /* No change -> no TX */
    App_Step(50UL, 0U);
    assert(g_tx_count == 0);

    /* Door opens */
    m_door_state   = DOOR_STATE_OPEN;
    m_door_changed = 1U;
    App_Step(80UL, 0U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "DOOR:OPEN\n") == 0);
    assert(App_GetState()->door_state == DOOR_STATE_OPEN);

    /* Door closes */
    mock_clear_tx();
    m_door_state   = DOOR_STATE_CLOSED;
    m_door_changed = 1U;
    App_Step(150UL, 0U);
    assert(g_tx_count == 1);
    assert(strcmp(g_tx_log[0], "DOOR:CLOSED\n") == 0);
    assert(App_GetState()->door_state == DOOR_STATE_CLOSED);

    printf("[PASS] test_door_events\n");
}

static void test_status_five_separate_lines(void)
{
    mock_reset();
    m_temp_c_x10 = 312; /* 31.2 C -> above default 30 C -> alarm = 1 */
    App_Init();

    /* Turn lamp ON, open door */
    mock_push_cmd(CMD_LAMP, 1);
    App_Step(20UL, 0U);
    m_door_state   = DOOR_STATE_OPEN;
    m_door_changed = 1U;
    App_Step(60UL, 0U);
    mock_clear_tx();

    /* Request STATUS? -> exact 5 lines, NO ACK:STATUS? */
    mock_push_cmd(CMD_STATUS, 0);
    App_Step(100UL, 0U);

    assert(g_tx_count == 5);
    assert(strcmp(g_tx_log[0], "LAMP:1\n") == 0);
    assert(strcmp(g_tx_log[1], "PLUG:0\n") == 0);
    assert(strcmp(g_tx_log[2], "DOOR:OPEN\n") == 0);
    assert(strcmp(g_tx_log[3], "TEMP:31.2\n") == 0);
    assert(strcmp(g_tx_log[4], "ALARM:1\n") == 0);

    printf("[PASS] test_status_five_separate_lines\n");
}

int main(void)
{
    test_boot_state();
    test_lamp_and_plug_commands();
    test_periodic_temp_and_alarm_edges();
    test_limit_command_and_bounds();
    test_door_events();
    test_status_five_separate_lines();
    printf("ALL MEMBER 5 TESTS PASSED!\n");
    return 0;
}
