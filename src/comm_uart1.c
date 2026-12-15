#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "tm4c123gh6pm.h"
#include "board_pins.h"
#include "comm_uart1.h"

/* ==========================================================================
 * Member 4 - HC-05 UART1 Link & ASCII Protocol Parser (src/comm_uart1.c)
 *
 * Hardware : PB0 (U1Rx <- HC-05 TXD), PB1 (U1Tx -> HC-05 RXD)
 * Settings : 9600 baud, 8N1, 16 MHz (IBRD = 104, FBRD = 11), FIFOs enabled
 *
 * How it works
 *   RX : a byte arrives from the Bluetooth module -> UART1 RX interrupt
 *        (UART1_Handler) -> byte goes into a 64-byte ring buffer.
 *        Comm_PollCommand() (main loop) pulls bytes out, builds a line until
 *        '\n' (ignoring '\r'), parses it and returns an AppCommand_t.
 *   TX : Comm_Send*() formats one message, copies it into a TX ring buffer
 *        and returns immediately. The UART1 TX interrupt feeds the hardware
 *        FIFO, so nothing in the main loop ever busy-waits on the UART.
 *
 * Only PB0/PB1, UART1 and its NVIC line (IRQ 6) are touched here.
 * Clock and SysTick are owned by main.c and are NOT touched.
 * ========================================================================== */

/* ------------------------------ Local config ----------------------------- */
#define COMM_LINE_MAX        32U     /* longest accepted command line (chars)  */
#define COMM_TX_BUF_SIZE     128U    /* TX ring size (>= 2 STATUS replies)     */
#define COMM_MSG_MAX         64U     /* longest single outgoing message        */
#define UART_DR_ERR_MASK     0x00000F00UL   /* OE | BE | PE | FE bits in UARTDR */
#define UART1_IRQ_BIT        (1UL << 6)     /* UART1 = NVIC IRQ #6              */

/* ------------------------------ Interrupt masking ------------------------ */
#if defined(__ICCARM__)
  #include <intrinsics.h>
  typedef __istate_t irq_state_t;
  static irq_state_t Irq_Save(void)
  {
      irq_state_t s = __get_interrupt_state();
      __disable_interrupt();
      return s;
  }
  static void Irq_Restore(irq_state_t s) { __set_interrupt_state(s); }
#elif defined(__GNUC__) && defined(__arm__)
  typedef uint32_t irq_state_t;
  static irq_state_t Irq_Save(void)
  {
      uint32_t primask;
      __asm volatile ("mrs %0, primask" : "=r" (primask) :: "memory");
      __asm volatile ("cpsid i" ::: "memory");
      return primask;
  }
  static void Irq_Restore(irq_state_t s)
  {
      __asm volatile ("msr primask, %0" :: "r" (s) : "memory");
  }
#else   /* host build (unit tests) */
  typedef uint32_t irq_state_t;
  static irq_state_t Irq_Save(void)           { return 0U; }
  static void Irq_Restore(irq_state_t s)      { (void)s;   }
#endif

/* ------------------------------ Driver state ----------------------------- */
/* RX ring: ISR is the only writer of head, main loop is the only writer of tail */
static volatile uint8_t  s_rx_buf[UART1_RX_BUF_SIZE];
static volatile uint32_t s_rx_head     = 0U;
static volatile uint32_t s_rx_tail     = 0U;
static volatile uint8_t  s_rx_corrupt  = 0U;   /* overflow / framing error seen */

/* TX ring: only touched with interrupts masked (main) or inside the ISR */
static volatile uint8_t  s_tx_buf[COMM_TX_BUF_SIZE];
static volatile uint32_t s_tx_head     = 0U;
static volatile uint32_t s_tx_tail     = 0U;

/* Line assembler (main-loop context only) */
static char     s_line[COMM_LINE_MAX];
static uint32_t s_line_len = 0U;
static uint8_t  s_line_bad = 0U;               /* line too long or corrupted    */

/* ------------------------------ RX ring (ISR side) ----------------------- */
static void Rx_Push(uint8_t byte)
{
    uint32_t next = (s_rx_head + 1U) % UART1_RX_BUF_SIZE;

    if (next == s_rx_tail) {            /* full: drop byte, flag the line bad  */
        s_rx_corrupt = 1U;
        return;
    }
    s_rx_buf[s_rx_head] = byte;
    s_rx_head = next;
}

/* ------------------------------ TX ring ---------------------------------- */
/* Move bytes from the TX ring into the hardware FIFO while there is room.
 * Must be called with UART1 interrupts masked (main) or from the ISR.        */
static void Tx_Pump(void)
{
    while ((s_tx_tail != s_tx_head) && ((UART1_FR_R & UART_FR_TXFF) == 0UL)) {
        UART1_DR_R = s_tx_buf[s_tx_tail];
        s_tx_tail  = (s_tx_tail + 1U) % COMM_TX_BUF_SIZE;
    }
}

/* Queue one complete message. If it does not fit, the WHOLE message is
 * dropped so the app never receives a half-sent line.                        */
static void Tx_Queue(const char *msg, uint32_t len)
{
    irq_state_t st = Irq_Save();
    uint32_t    free_bytes =
        (s_tx_tail + COMM_TX_BUF_SIZE - s_tx_head - 1U) % COMM_TX_BUF_SIZE;

    if (len <= free_bytes) {
        uint32_t i;
        for (i = 0U; i < len; i++) {
            s_tx_buf[s_tx_head] = (uint8_t)msg[i];
            s_tx_head = (s_tx_head + 1U) % COMM_TX_BUF_SIZE;
        }

        /* Prime the hardware FIFO now. If bytes are still left in the ring
         * the FIFO is full, so draining it will raise the TX interrupt.      */
        Tx_Pump();
        if (s_tx_tail != s_tx_head) {
            UART1_IM_R |= UART_IM_TXIM;
        }
    }
    Irq_Restore(st);
}

/* ------------------------------ UART1 ISR -------------------------------- */
/* Must be wired into the vector table as UART1_Handler (see README step 5). */
void UART1_Handler(void)
{
    uint32_t mis = UART1_MIS_R;

    /* RX: FIFO reached trigger level, or receive time-out (trailing bytes)   */
    if ((mis & (UART_MIS_RXMIS | UART_MIS_RTMIS)) != 0UL) {
        UART1_ICR_R = (UART_ICR_RXIC | UART_ICR_RTIC);

        while ((UART1_FR_R & UART_FR_RXFE) == 0UL) {
            uint32_t d = UART1_DR_R;
            if ((d & UART_DR_ERR_MASK) != 0UL) {
                s_rx_corrupt = 1U;      /* framing/overrun/break: bad line     */
            } else {
                Rx_Push((uint8_t)(d & 0xFFUL));
            }
        }
    }

    /* TX: FIFO drained below trigger level, refill from the TX ring          */
    if ((mis & UART_MIS_TXMIS) != 0UL) {
        UART1_ICR_R = UART_ICR_TXIC;
        Tx_Pump();
        if (s_tx_tail == s_tx_head) {
            UART1_IM_R &= ~UART_IM_TXIM;    /* nothing left to send           */
        }
    }
}

/* ------------------------------ Init ------------------------------------- */
void Comm_Init(void)
{
    /* Clocks: UART1 and GPIO Port B */
    SYSCTL_RCGCUART_R |= SYSCTL_RCGCUART_R1;
    SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R1;
    while ((SYSCTL_PRUART_R & SYSCTL_PRUART_R1) == 0UL) {}
    while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R1) == 0UL) {}

    /* PB0 = U1Rx, PB1 = U1Tx (only these two bits are modified) */
    GPIO_PORTB_AFSEL_R |=  (PIN_UART1_RX_MASK | PIN_UART1_TX_MASK);
    GPIO_PORTB_PCTL_R   = (GPIO_PORTB_PCTL_R & ~0x000000FFUL)
                        | (GPIO_PCTL_PB0_U1RX | GPIO_PCTL_PB1_U1TX);
    GPIO_PORTB_AMSEL_R &= ~(PIN_UART1_RX_MASK | PIN_UART1_TX_MASK);
    GPIO_PORTB_DEN_R   |=  (PIN_UART1_RX_MASK | PIN_UART1_TX_MASK);

    /* Reset software state */
    s_rx_head = s_rx_tail = 0U;
    s_tx_head = s_tx_tail = 0U;
    s_rx_corrupt = 0U;
    s_line_len   = 0U;
    s_line_bad   = 0U;

    /* UART1: disable while configuring */
    UART1_CTL_R &= ~UART_CTL_UARTEN;

    UART1_IBRD_R = UART1_IBRD_VAL;                       /* 104 */
    UART1_FBRD_R = UART1_FBRD_VAL;                       /* 11  */
    UART1_LCRH_R = (UART_LCRH_WLEN_8 | UART_LCRH_FEN);   /* 8N1, FIFOs on */
    UART1_CC_R   = 0x0UL;                                /* system clock source */

    /* RX interrupt at >= 1/8 FIFO (2 bytes); time-out covers a lone last byte.
     * TX interrupt when FIFO <= 1/8 full.                                    */
    UART1_IFLS_R = (UART_IFLS_RX1_8 | UART_IFLS_TX1_8);

    UART1_ICR_R  = 0x000007FFUL;                         /* clear everything  */
    UART1_IM_R   = (UART_IM_RXIM | UART_IM_RTIM);        /* TXIM only when needed */

    /* Enable UART1 interrupt line in the NVIC (IRQ #6) */
    NVIC_EN0_R   = UART1_IRQ_BIT;                        /* write-1-to-set */

    UART1_CTL_R |= (UART_CTL_UARTEN | UART_CTL_TXE | UART_CTL_RXE);
}

/* ------------------------------ Command parser --------------------------- */
/* Accepts only the exact protocol lines. Anything else returns 0 (discard). */
static uint8_t Parse_Line(const char *s, AppCommand_t *out)
{
    if (strcmp(s, "LAMP:1") == 0) {
        out->type = CMD_LAMP;   out->value = 1;  return 1U;
    }
    if (strcmp(s, "LAMP:0") == 0) {
        out->type = CMD_LAMP;   out->value = 0;  return 1U;
    }
    if (strcmp(s, "PLUG:1") == 0) {
        out->type = CMD_PLUG;   out->value = 1;  return 1U;
    }
    if (strcmp(s, "PLUG:0") == 0) {
        out->type = CMD_PLUG;   out->value = 0;  return 1U;
    }
    if (strcmp(s, "STATUS?") == 0) {
        out->type = CMD_STATUS; out->value = 0;  return 1U;
    }

    if (strncmp(s, "LIMIT:", 6U) == 0) {
        const char *p        = s + 6;
        uint8_t     negative = 0U;
        uint32_t    digits   = 0U;
        int32_t     value    = 0;

        if (*p == '-') {
            negative = 1U;
            p++;
        }
        while ((*p >= '0') && (*p <= '9')) {
            if (digits >= 5U) { return 0U; }             /* too long          */
            value = (value * 10) + (int32_t)(*p - '0');
            digits++;
            p++;
        }
        if ((digits == 0U) || (*p != '\0')) { return 0U; } /* "LIMIT:" or junk */
        if (negative != 0U) { value = -value; }
        if ((value < -32768) || (value > 32767)) { return 0U; }

        /* Range (0..150) is validated by app_core.c, as it already does. */
        out->type  = CMD_LIMIT;
        out->value = (int16_t)value;
        return 1U;
    }

    return 0U;
}

uint8_t Comm_PollCommand(AppCommand_t *out_cmd)
{
    AppCommand_t cmd;

    cmd.type  = CMD_NONE;
    cmd.value = 0;

    /* Drain whatever the ISR has buffered. Bounded by the ring size, so this
     * never blocks the main loop.                                            */
    while (s_rx_tail != s_rx_head) {
        char c = (char)s_rx_buf[s_rx_tail];
        s_rx_tail = (s_rx_tail + 1U) % UART1_RX_BUF_SIZE;

        if (c == '\r') {
            continue;                                   /* "\r\n" or "\n"      */
        }

        if (c == '\n') {
            uint8_t ok = 0U;

            /* An ISR error/overflow taints whatever line is in progress */
            if (s_rx_corrupt != 0U) {
                s_rx_corrupt = 0U;
                s_line_bad   = 1U;
            }

            if ((s_line_bad == 0U) && (s_line_len > 0U)) {
                s_line[s_line_len] = '\0';
                ok = Parse_Line(s_line, &cmd);
            }

            s_line_len = 0U;
            s_line_bad = 0U;

            if (ok != 0U) {
                if (out_cmd != NULL) { *out_cmd = cmd; }
                return 1U;                              /* one command per call */
            }
            continue;                                   /* malformed: discard   */
        }

        if (s_line_len < (COMM_LINE_MAX - 1U)) {
            s_line[s_line_len++] = c;
        } else {
            s_line_bad = 1U;                            /* too long: resync at \n */
        }
    }

    if (out_cmd != NULL) {
        out_cmd->type  = CMD_NONE;
        out_cmd->value = 0;
    }
    return 0U;
}

/* ------------------------------ Message formatting ----------------------- */
/* No printf / floating point: tiny helpers that append to a char buffer.     */
static uint32_t Put_Str(char *b, uint32_t pos, const char *s)
{
    while (*s != '\0') { b[pos++] = *s++; }
    return pos;
}

static uint32_t Put_UInt(char *b, uint32_t pos, uint32_t v)
{
    char     tmp[10];
    uint32_t n = 0U;

    do {
        tmp[n++] = (char)('0' + (v % 10U));
        v /= 10U;
    } while (v != 0U);

    while (n != 0U) { b[pos++] = tmp[--n]; }
    return pos;
}

static uint32_t Put_Int(char *b, uint32_t pos, int32_t v)
{
    if (v < 0) {
        b[pos++] = '-';
        return Put_UInt(b, pos, (uint32_t)(-v));
    }
    return Put_UInt(b, pos, (uint32_t)v);
}

/* 275 -> "27.5", -35 -> "-3.5", 5 -> "0.5" */
static uint32_t Put_Temp(char *b, uint32_t pos, int16_t temp_c_x10)
{
    int32_t a = (int32_t)temp_c_x10;

    if (a < 0) {
        b[pos++] = '-';
        a = -a;
    }
    pos = Put_UInt(b, pos, (uint32_t)(a / 10));
    b[pos++] = '.';
    b[pos++] = (char)('0' + (a % 10));
    return pos;
}

static uint32_t Put_Door(char *b, uint32_t pos, DoorState_t state)
{
    pos = Put_Str(b, pos, "DOOR:");
    return Put_Str(b, pos, (state == DOOR_STATE_OPEN) ? "OPEN\n" : "CLOSED\n");
}

/* ------------------------------ Public senders --------------------------- */
void Comm_SendAckLamp(uint8_t on)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Str(m, 0U, "ACK:LAMP:");
    n = Put_Str(m, n, (on != 0U) ? "1\n" : "0\n");
    Tx_Queue(m, n);
}

void Comm_SendAckPlug(uint8_t on)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Str(m, 0U, "ACK:PLUG:");
    n = Put_Str(m, n, (on != 0U) ? "1\n" : "0\n");
    Tx_Queue(m, n);
}

void Comm_SendAckLimit(int16_t limit_c)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Str(m, 0U, "ACK:LIMIT:");
    n = Put_Int(m, n, (int32_t)limit_c);
    m[n++] = '\n';
    Tx_Queue(m, n);
}

void Comm_SendTemp(int16_t temp_c_x10)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Str(m, 0U, "TEMP:");
    n = Put_Temp(m, n, temp_c_x10);
    m[n++] = '\n';
    Tx_Queue(m, n);
}

void Comm_SendDoor(DoorState_t state)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Door(m, 0U, state);
    Tx_Queue(m, n);
}

void Comm_SendAlarm(uint8_t active)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = Put_Str(m, 0U, "ALARM:");
    n = Put_Str(m, n, (active != 0U) ? "1\n" : "0\n");
    Tx_Queue(m, n);
}

/* STATUS? reply: 5 lines, in this exact order, queued as ONE message so no
 * other line can be interleaved in the middle of it. */
void Comm_SendStatus(const SystemState_t *state)
{
    char     m[COMM_MSG_MAX];
    uint32_t n = 0U;

    if (state == NULL) { return; }

    n = Put_Str(m, n, "LAMP:");
    n = Put_Str(m, n, (state->lamp_on != 0U) ? "1\n" : "0\n");
    n = Put_Str(m, n, "PLUG:");
    n = Put_Str(m, n, (state->plug_on != 0U) ? "1\n" : "0\n");
    n = Put_Door(m, n, state->door_state);
    n = Put_Str(m, n, "TEMP:");
    n = Put_Temp(m, n, state->temp_c_x10);
    m[n++] = '\n';
    n = Put_Str(m, n, "ALARM:");
    n = Put_Str(m, n, (state->alarm_active != 0U) ? "1\n" : "0\n");

    Tx_Queue(m, n);
}