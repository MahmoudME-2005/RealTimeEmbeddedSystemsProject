/* ==========================================================================
 * TM4C123GH6PM Startup Vector Table for IAR Embedded Workbench (Arm 9.x)
 *
 * Add this file to your IAR project alongside main.c, app_core.c, relays.c,
 * door.c, temp.c, and comm_uart1.c.
 *
 * Wired Interrupt Handlers:
 *   - Slot 15 (SysTick)     -> SysTick_Handler (Member 5, src/main.c)
 *   - Slot 22 (IRQ 6 UART1) -> UART1_Handler   (Member 4, src/comm_uart1.c)
 * ========================================================================== */

#if defined(__ICCARM__)

#pragma language=extended
#pragma segment="CSTACK"

extern void __iar_program_start(void);
extern void SysTick_Handler(void);
extern void UART1_Handler(void);

static void NmiSR(void)             { while (1) {} }
static void FaultISR(void)          { while (1) {} }
static void IntDefaultHandler(void) { while (1) {} }

typedef void (*intfunc)(void);
typedef union {
    intfunc __fun;
    void   *__ptr;
} intvec_elem;

__root const intvec_elem __vector_table[] @ ".intvec" =
{
    { .__ptr = __sfe("CSTACK") },   /*   0: Initial Stack Pointer            */
    __iar_program_start,            /*   1: Reset Handler                    */
    NmiSR,                          /*   2: NMI Handler                      */
    FaultISR,                       /*   3: Hard Fault Handler               */
    IntDefaultHandler,              /*   4: MPU Fault Handler                */
    IntDefaultHandler,              /*   5: Bus Fault Handler                */
    IntDefaultHandler,              /*   6: Usage Fault Handler              */
    0,                              /*   7: Reserved                         */
    0,                              /*   8: Reserved                         */
    0,                              /*   9: Reserved                         */
    0,                              /*  10: Reserved                         */
    IntDefaultHandler,              /*  11: SVCall Handler                   */
    IntDefaultHandler,              /*  12: Debug Monitor Handler            */
    0,                              /*  13: Reserved                         */
    IntDefaultHandler,              /*  14: PendSV Handler                   */
    SysTick_Handler,                /*  15: SysTick Handler (Member 5)       */

    /* TM4C123GH6PM Peripheral Interrupts (IRQ 0 .. 138 -> Slots 16 .. 154)  */
    IntDefaultHandler,              /*  16: IRQ   0 - GPIO Port A            */
    IntDefaultHandler,              /*  17: IRQ   1 - GPIO Port B            */
    IntDefaultHandler,              /*  18: IRQ   2 - GPIO Port C            */
    IntDefaultHandler,              /*  19: IRQ   3 - GPIO Port D            */
    IntDefaultHandler,              /*  20: IRQ   4 - GPIO Port E            */
    IntDefaultHandler,              /*  21: IRQ   5 - UART0 Rx and Tx        */
    UART1_Handler,                  /*  22: IRQ   6 - UART1 Rx and Tx (M4)   */
    IntDefaultHandler,              /*  23: IRQ   7 - SSI0                   */
    IntDefaultHandler,              /*  24: IRQ   8 - I2C0                   */
    IntDefaultHandler,              /*  25: IRQ   9 - PWM0 Fault             */
    IntDefaultHandler,              /*  26: IRQ  10 - PWM0 Generator 0       */
    IntDefaultHandler,              /*  27: IRQ  11 - PWM0 Generator 1       */
    IntDefaultHandler,              /*  28: IRQ  12 - PWM0 Generator 2       */
    IntDefaultHandler,              /*  29: IRQ  13 - Quadrature Encoder 0   */
    IntDefaultHandler,              /*  30: IRQ  14 - ADC0 Sequence 0        */
    IntDefaultHandler,              /*  31: IRQ  15 - ADC0 Sequence 1        */
    IntDefaultHandler,              /*  32: IRQ  16 - ADC0 Sequence 2        */
    IntDefaultHandler,              /*  33: IRQ  17 - ADC0 Sequence 3        */
    IntDefaultHandler,              /*  34: IRQ  18 - Watchdog Timers 0/1    */
    IntDefaultHandler,              /*  35: IRQ  19 - Timer 0A               */
    IntDefaultHandler,              /*  36: IRQ  20 - Timer 0B               */
    IntDefaultHandler,              /*  37: IRQ  21 - Timer 1A               */
    IntDefaultHandler,              /*  38: IRQ  22 - Timer 1B               */
    IntDefaultHandler,              /*  39: IRQ  23 - Timer 2A               */
    IntDefaultHandler,              /*  40: IRQ  24 - Timer 2B               */
    IntDefaultHandler,              /*  41: IRQ  25 - Analog Comparator 0    */
    IntDefaultHandler,              /*  42: IRQ  26 - Analog Comparator 1    */
    IntDefaultHandler,              /*  43: IRQ  27 - Reserved               */
    IntDefaultHandler,              /*  44: IRQ  28 - System Control         */
    IntDefaultHandler,              /*  45: IRQ  29 - Flash Control          */
    IntDefaultHandler,              /*  46: IRQ  30 - GPIO Port F            */
    IntDefaultHandler,              /*  47: IRQ  31 - Reserved               */
    IntDefaultHandler,              /*  48: IRQ  32 - Reserved               */
    IntDefaultHandler,              /*  49: IRQ  33 - UART2                  */
    IntDefaultHandler,              /*  50: IRQ  34 - SSI1                   */
    IntDefaultHandler,              /*  51: IRQ  35 - Timer 3A               */
    IntDefaultHandler,              /*  52: IRQ  36 - Timer 3B               */
    IntDefaultHandler,              /*  53: IRQ  37 - I2C1                   */
    IntDefaultHandler,              /*  54: IRQ  38 - Quadrature Encoder 1   */
    IntDefaultHandler,              /*  55: IRQ  39 - CAN0                   */
    IntDefaultHandler,              /*  56: IRQ  40 - CAN1                   */
    IntDefaultHandler,              /*  57: IRQ  41 - Reserved               */
    IntDefaultHandler,              /*  58: IRQ  42 - Reserved               */
    IntDefaultHandler,              /*  59: IRQ  43 - Hibernation            */
    IntDefaultHandler,              /*  60: IRQ  44 - USB0                   */
    IntDefaultHandler,              /*  61: IRQ  45 - PWM0 Generator 3       */
    IntDefaultHandler,              /*  62: IRQ  46 - uDMA Software          */
    IntDefaultHandler,              /*  63: IRQ  47 - uDMA Error             */
    IntDefaultHandler,              /*  64: IRQ  48 - ADC1 Sequence 0        */
    IntDefaultHandler,              /*  65: IRQ  49 - ADC1 Sequence 1        */
    IntDefaultHandler,              /*  66: IRQ  50 - ADC1 Sequence 2        */
    IntDefaultHandler,              /*  67: IRQ  51 - ADC1 Sequence 3        */
    IntDefaultHandler,              /*  68: IRQ  52 - Reserved               */
    IntDefaultHandler,              /*  69: IRQ  53 - Reserved               */
    IntDefaultHandler,              /*  70: IRQ  54 - Reserved               */
    IntDefaultHandler,              /*  71: IRQ  55 - Reserved               */
    IntDefaultHandler,              /*  72: IRQ  56 - Reserved               */
    IntDefaultHandler,              /*  73: IRQ  57 - SSI2                   */
    IntDefaultHandler,              /*  74: IRQ  58 - SSI3                   */
    IntDefaultHandler,              /*  75: IRQ  59 - UART3                  */
    IntDefaultHandler,              /*  76: IRQ  60 - UART4                  */
    IntDefaultHandler,              /*  77: IRQ  61 - UART5                  */
    IntDefaultHandler,              /*  78: IRQ  62 - UART6                  */
    IntDefaultHandler,              /*  79: IRQ  63 - UART7                  */
    IntDefaultHandler,              /*  80: IRQ  64 - Reserved               */
    IntDefaultHandler,              /*  81: IRQ  65 - Reserved               */
    IntDefaultHandler,              /*  82: IRQ  66 - Reserved               */
    IntDefaultHandler,              /*  83: IRQ  67 - Reserved               */
    IntDefaultHandler,              /*  84: IRQ  68 - I2C2                   */
    IntDefaultHandler,              /*  85: IRQ  69 - I2C3                   */
    IntDefaultHandler,              /*  86: IRQ  70 - Timer 4A               */
    IntDefaultHandler,              /*  87: IRQ  71 - Timer 4B               */
    IntDefaultHandler,              /*  88: IRQ  72 - Reserved               */
    IntDefaultHandler,              /*  89: IRQ  73 - Reserved               */
    IntDefaultHandler,              /*  90: IRQ  74 - Reserved               */
    IntDefaultHandler,              /*  91: IRQ  75 - Reserved               */
    IntDefaultHandler,              /*  92: IRQ  76 - Reserved               */
    IntDefaultHandler,              /*  93: IRQ  77 - Reserved               */
    IntDefaultHandler,              /*  94: IRQ  78 - Reserved               */
    IntDefaultHandler,              /*  95: IRQ  79 - Reserved               */
    IntDefaultHandler,              /*  96: IRQ  80 - Reserved               */
    IntDefaultHandler,              /*  97: IRQ  81 - Reserved               */
    IntDefaultHandler,              /*  98: IRQ  82 - Reserved               */
    IntDefaultHandler,              /*  99: IRQ  83 - Reserved               */
    IntDefaultHandler,              /* 100: IRQ  84 - Reserved               */
    IntDefaultHandler,              /* 101: IRQ  85 - Reserved               */
    IntDefaultHandler,              /* 102: IRQ  86 - Reserved               */
    IntDefaultHandler,              /* 103: IRQ  87 - Reserved               */
    IntDefaultHandler,              /* 104: IRQ  88 - Reserved               */
    IntDefaultHandler,              /* 105: IRQ  89 - Reserved               */
    IntDefaultHandler,              /* 106: IRQ  90 - Reserved               */
    IntDefaultHandler,              /* 107: IRQ  91 - Reserved               */
    IntDefaultHandler,              /* 108: IRQ  92 - Timer 5A               */
    IntDefaultHandler,              /* 109: IRQ  93 - Timer 5B               */
    IntDefaultHandler,              /* 110: IRQ  94 - Wide Timer 0A          */
    IntDefaultHandler,              /* 111: IRQ  95 - Wide Timer 0B          */
    IntDefaultHandler,              /* 112: IRQ  96 - Wide Timer 1A          */
    IntDefaultHandler,              /* 113: IRQ  97 - Wide Timer 1B          */
    IntDefaultHandler,              /* 114: IRQ  98 - Wide Timer 2A          */
    IntDefaultHandler,              /* 115: IRQ  99 - Wide Timer 2B          */
    IntDefaultHandler,              /* 116: IRQ 100 - Wide Timer 3A          */
    IntDefaultHandler,              /* 117: IRQ 101 - Wide Timer 3B          */
    IntDefaultHandler,              /* 118: IRQ 102 - Wide Timer 4A          */
    IntDefaultHandler,              /* 119: IRQ 103 - Wide Timer 4B          */
    IntDefaultHandler,              /* 120: IRQ 104 - Wide Timer 5A          */
    IntDefaultHandler,              /* 121: IRQ 105 - Wide Timer 5B          */
    IntDefaultHandler,              /* 122: IRQ 106 - System Exception       */
    IntDefaultHandler,              /* 123: IRQ 107 - Reserved               */
    IntDefaultHandler,              /* 124: IRQ 108 - Reserved               */
    IntDefaultHandler,              /* 125: IRQ 109 - Reserved               */
    IntDefaultHandler,              /* 126: IRQ 110 - Reserved               */
    IntDefaultHandler,              /* 127: IRQ 111 - Reserved               */
    IntDefaultHandler,              /* 128: IRQ 112 - Reserved               */
    IntDefaultHandler,              /* 129: IRQ 113 - Reserved               */
    IntDefaultHandler,              /* 130: IRQ 114 - Reserved               */
    IntDefaultHandler,              /* 131: IRQ 115 - Reserved               */
    IntDefaultHandler,              /* 132: IRQ 116 - Reserved               */
    IntDefaultHandler,              /* 133: IRQ 117 - Reserved               */
    IntDefaultHandler,              /* 134: IRQ 118 - Reserved               */
    IntDefaultHandler,              /* 135: IRQ 119 - Reserved               */
    IntDefaultHandler,              /* 136: IRQ 120 - Reserved               */
    IntDefaultHandler,              /* 137: IRQ 121 - Reserved               */
    IntDefaultHandler,              /* 138: IRQ 122 - Reserved               */
    IntDefaultHandler,              /* 139: IRQ 123 - Reserved               */
    IntDefaultHandler,              /* 140: IRQ 124 - Reserved               */
    IntDefaultHandler,              /* 141: IRQ 125 - Reserved               */
    IntDefaultHandler,              /* 142: IRQ 126 - Reserved               */
    IntDefaultHandler,              /* 143: IRQ 127 - Reserved               */
    IntDefaultHandler,              /* 144: IRQ 128 - Reserved               */
    IntDefaultHandler,              /* 145: IRQ 129 - Reserved               */
    IntDefaultHandler,              /* 146: IRQ 130 - Reserved               */
    IntDefaultHandler,              /* 147: IRQ 131 - Reserved               */
    IntDefaultHandler,              /* 148: IRQ 132 - Reserved               */
    IntDefaultHandler,              /* 149: IRQ 133 - Reserved               */
    IntDefaultHandler,              /* 150: IRQ 134 - PWM1 Generator 0       */
    IntDefaultHandler,              /* 151: IRQ 135 - PWM1 Generator 1       */
    IntDefaultHandler,              /* 152: IRQ 136 - PWM1 Generator 2       */
    IntDefaultHandler,              /* 153: IRQ 137 - PWM1 Generator 3       */
    IntDefaultHandler               /* 154: IRQ 138 - PWM1 Fault             */
};

/* Compile-time guard: TM4C123GH6PM has exactly 155 vectors (Slots 0..154) */
typedef char tm4c_vector_table_size_check[
    (sizeof(__vector_table) / sizeof(__vector_table[0]) == 155U) ? 1 : -1
];

#endif /* __ICCARM__ */