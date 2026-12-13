#ifndef COMM_UART1_H
#define COMM_UART1_H

#include <stdint.h>
#include "system_state.h"

/* ==========================================================================
 * Member 4 Contract — HC-05 UART1 Link & ASCII Protocol Parser (comm_uart1.c)
 * Hardware: PB0 (U1Rx <- HC-05 TXD), PB1 (U1Tx -> HC-05 RXD)
 * Settings: 9600 baud, 8N1 at 16 MHz (IBRD = 104, FBRD = 11)
 * Protocol: ASCII lines terminated by '\n' (strip optional '\r' on RX)
 * ========================================================================== */

/* Configure UART1 on PB0/PB1 at 9600 baud (8N1) with RX interrupt buffering. */
void Comm_Init(void);

/* Poll for a complete, valid incoming command line.
 * If a valid command arrived, fills *out_cmd and returns 1.
 * Invalid/malformed lines are discarded silently and return 0. */
uint8_t Comm_PollCommand(AppCommand_t *out_cmd);

/* Outgoing newline-terminated ASCII message transmitters (Board -> App) */
void Comm_SendAckLamp(uint8_t on);              /* "ACK:LAMP:1\n" or "ACK:LAMP:0\n"   */
void Comm_SendAckPlug(uint8_t on);              /* "ACK:PLUG:1\n" or "ACK:PLUG:0\n"   */
void Comm_SendAckLimit(int16_t limit_c);        /* "ACK:LIMIT:<n>\n"                  */
void Comm_SendTemp(int16_t temp_c_x10);         /* "TEMP:<xx.x>\n" (1 decimal place)  */
void Comm_SendDoor(DoorState_t state);          /* "DOOR:OPEN\n" or "DOOR:CLOSED\n"   */
void Comm_SendAlarm(uint8_t active);            /* "ALARM:1\n" or "ALARM:0\n"         */

/* Reply to STATUS? with 5 separate newline-terminated lines (NO ACK:STATUS?):
 *   LAMP:<0|1>\n
 *   PLUG:<0|1>\n
 *   DOOR:<OPEN|CLOSED>\n
 *   TEMP:<xx.x>\n
 *   ALARM:<0|1>\n                                                             */
void Comm_SendStatus(const SystemState_t *state);

#endif /* COMM_UART1_H */
