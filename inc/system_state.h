#ifndef SYSTEM_STATE_H
#define SYSTEM_STATE_H

#include <stdint.h>

/* ==========================================================================
 * CSE322 — Home Appliances Control (TM4C123GH6PM)
 * Shared Data Types & System State Contract
 *
 * LOCKED CONTRACT: Shared across Members 1-5 (Member 5 owns).
 * ========================================================================== */

/* Logical door state reported to app as DOOR:CLOSED or DOOR:OPEN */
typedef enum {
    DOOR_STATE_CLOSED = 0,
    DOOR_STATE_OPEN   = 1
} DoorState_t;

/* Parsed incoming Bluetooth command types (Member 4 -> Member 5) */
typedef enum {
    CMD_NONE = 0,
    CMD_LAMP,       /* LAMP:1 or LAMP:0         -> value = 1 or 0        */
    CMD_PLUG,       /* PLUG:1 or PLUG:0         -> value = 1 or 0        */
    CMD_LIMIT,      /* LIMIT:<whole_number>     -> value = temp limit °C */
    CMD_STATUS      /* STATUS?                  -> value unused          */
} AppCmdType_t;

/* Command event returned by Comm_PollCommand() */
typedef struct {
    AppCmdType_t type;
    int16_t      value;
} AppCommand_t;

/* Central system state snapshot owned by Member 5 (app_core.c) */
typedef struct {
    uint8_t     lamp_on;        /* 0 = OFF, 1 = ON                           */
    uint8_t     plug_on;        /* 0 = OFF, 1 = ON                           */
    DoorState_t door_state;     /* DOOR_STATE_CLOSED or DOOR_STATE_OPEN      */
    int16_t     temp_c_x10;     /* Tenths of deg C (e.g., 275 => 27.5 deg C) */
    int16_t     temp_limit_c;   /* Whole-number threshold in deg C (e.g., 30)*/
    uint8_t     alarm_active;   /* 0 = at/below limit, 1 = strictly above    */
} SystemState_t;

#endif /* SYSTEM_STATE_H */
