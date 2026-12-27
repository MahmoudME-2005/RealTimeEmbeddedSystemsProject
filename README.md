# Team 17 — CSE322 Real Time Embedded Project — Home Appliances Control Firmware (TM4C123GH6PM)

Team firmware workspace for **TM4C123GH6PM** using **IAR Embedded Workbench for ARM**, **direct register access (`tm4c123gh6pm.h`)**, and a **16 MHz** system clock.

This README explains how **Members 1–4** plug their drivers into **Member 5's** core firmware and lists every hardware/register rule you must follow so all 5 modules integrate cleanly without bugs or merge conflicts.


---

Project Video: [https://drive.google.com/file/d/1S1CaM3bce4f6urLYQY7J88Ah5jnv7Ny5/view?usp=sharing]

---

## 1. Project Folder Structure & Ownership

```text
project/
├── tm4c123gh6pm.h                # TI direct-register header (shared, do not edit)
├── README.md                     # This guide (Member 5)
├── inc/                          # LOCKED shared headers (Member 5 owns — do not edit without team agreement)
│   ├── board_pins.h              # Clock (16 MHz), UART1 (9600), pin masks, defaults
│   ├── system_state.h            # Shared enums, AppCommand_t, SystemState_t
│   ├── app_core.h                # Member 5 public API + System_GetMillis()
│   ├── relays.h                  # Member 1 function contract
│   ├── door.h                    # Member 2 function contract
│   ├── temp.h                    # Member 3 function contract
│   └── comm_uart1.h              # Member 4 function contract
├── src/
│   ├── main.c                    # Member 5: 16 MHz clock, 1 ms SysTick ISR, main loop
│   ├── app_core.c                # Member 5: State manager, command dispatcher, 1 s & door flow
│   ├── stubs/                    # Temporary Stage-1 mocks (replace one by one in Stage 2)
│   │   ├── relays_stub.c         # Replaced by src/relays.c      (Member 1)
│   │   ├── door_stub.c           # Replaced by src/door.c        (Member 2)
│   │   ├── temp_stub.c           # Replaced by src/temp.c        (Member 3)
│   │   └── comm_uart1_stub.c     # Replaced by src/comm_uart1.c  (Member 4)
│   └── (Add your real driver .c files directly inside src/)
└── tests/
    └── test_app_core.c           # Host GCC unit tests for Member 5 core logic
```

| Member | File You Create | Locked Header You Implement | Hardware Pins |
|---|---|---|---|
| **Member 1** | `src/relays.c` | `inc/relays.h` | `PA2` (Lamp), `PA3` (Plug) |
| **Member 2** | `src/door.c` | `inc/door.h` | `PA4` (Door switch + GND) |
| **Member 3** | `src/temp.c` | `inc/temp.h` | `PE3` (`AIN0` / ADC0) |
| **Member 4** | `src/comm_uart1.c` | `inc/comm_uart1.h` | `PB0` (`U1Rx`), `PB1` (`U1Tx`) |
| **Member 5** | `src/main.c`, `src/app_core.c` | `inc/app_core.h`, `inc/board_pins.h`, `inc/system_state.h` | 16 MHz Clock & SysTick |

---

## 2. How to Set Up & Build in IAR Embedded Workbench

1. **Create / Open Project** targeting `Texas Instruments → TM4C123 → TM4C123GH6PM`.
2. **Set Include Paths:**
   - Go to **Project → Options → C/C++ Compiler → Preprocessor → Additional include directories** and add:
     ```text
     $PROJ_DIR$
     $PROJ_DIR$\inc
     ```
3. **Add Core Source Files to the Project:**
   - `src/main.c`
   - `src/app_core.c`
   - All four stubs in `src/stubs/` initially so the project builds with 0 errors right away.
4. **How to Plug In Your Real Driver:**
   - Put your `.c` file inside `src/` (e.g., `src/relays.c`) and add it to the IAR project.
   - Right-click your matching stub (e.g., `src/stubs/relays_stub.c`) → **Options → Exclude from build** (or remove it from the project).
   - Rebuild (**Project → Rebuild All**). You should **never** need to modify `main.c` or `app_core.c` to plug in your driver.
5. **Verify Interrupt Vector Names in IAR Startup File:**
   - Member 5's `main.c` defines `void SysTick_Handler(void)`.
   - Member 4's `comm_uart1.c` should define `void UART1_Handler(void)` (or whatever exact UART1 vector symbol your IAR `startup_TM4C123.s` / `cstartup_M.c` uses).
   - Double-check your startup file so both handlers are wired into the vector table (not left on `Default_Handler`).

---

## 3. Master Pin Map, Clock & Power Reference

| Component | Module Pin | TM4C123 Pin | Macro in `board_pins.h` |
|---|---|---|---|
| Lamp relay module | `IN` | `PA2` | `PIN_LAMP_RELAY_MASK` (`1U << 2`) |
| Plug relay module | `IN` | `PA3` | `PIN_PLUG_RELAY_MASK` (`1U << 3`) |
| Magnetic door switch | One wire (other to GND) | `PA4` | `PIN_DOOR_SWITCH_MASK` (`1U << 4`) |
| LM35 temperature sensor | `OUT` (`10 mV/°C`) | `PE3` (`AIN0`) | `PIN_LM35_ADC_MASK` (`1U << 3`) |
| HC-05 Bluetooth module | `TXD` | `PB0` (`U1Rx`) | `PIN_UART1_RX_MASK` (`1U << 0`) |
| HC-05 Bluetooth module | `RXD` | `PB1` (`U1Tx`) | `PIN_UART1_TX_MASK` (`1U << 1`) |

- **System Clock:** `16 MHz` PIOSC (`SYSCLK_HZ = 16000000UL`). Configured by Member 5 in `main.c`.
- **SysTick Time Base:** `1 ms` interrupt (`System_GetMillis()` returns uptime in ms; 1.0 s periodic report handled by Member 5).
- **UART1 Baud Rate (9600 @ 16 MHz):** `UART1_IBRD_R = 104` (`UART1_IBRD_VAL`), `UART1_FBRD_R = 11` (`UART1_FBRD_VAL`), 8N1.
- **Power & Ground Rule:** Power the relays, LM35, and HC-05 from the **external 5 V (≥ 1 A) supply**, and tie the external supply's **GND** to a **GND** pin on the TM4C123 LaunchPad. Power the LaunchPad via USB.

---

## 4. Bluetooth ASCII Protocol (9600 baud, `\n`-terminated)

### Incoming (App → Board)
| Message | Parsed `AppCommand_t` (Member 4) | Board Behavior & Reply |
|---|---|---|
| `LAMP:1` / `LAMP:0` | `{ CMD_LAMP, 1 or 0 }` | Switches `PA2` relay, replies `ACK:LAMP:1\n` or `ACK:LAMP:0\n` |
| `PLUG:1` / `PLUG:0` | `{ CMD_PLUG, 1 or 0 }` | Switches `PA3` relay, replies `ACK:PLUG:1\n` or `ACK:PLUG:0\n` |
| `LIMIT:<n>` | `{ CMD_LIMIT, n }` | Sets limit (`0..150` °C), replies `ACK:LIMIT:<n>\n`, immediately emits `ALARM:1\n` or `ALARM:0\n` if threshold crossed |
| `STATUS?` | `{ CMD_STATUS, 0 }` | Replies with **5 separate lines** (no `ACK:STATUS?`) |

### Outgoing (Board → App)
- `TEMP:27.5\n` — Sent automatically every 1.0 second (1 decimal place).
- `DOOR:OPEN\n` / `DOOR:CLOSED\n` — Sent immediately on every debounced door state change.
- `ALARM:1\n` / `ALARM:0\n` — Sent only when temperature crosses strictly above limit (`1`) or returns at/below limit (`0`).
- `ACK:LAMP:<0|1>\n`, `ACK:PLUG:<0|1>\n`, `ACK:LIMIT:<n>\n` — Sent immediately upon valid command.
- `STATUS?` reply (exact 5 lines, in this order, **no** `ACK:STATUS?`):
  ```text
  LAMP:1
  PLUG:0
  DOOR:OPEN
  TEMP:27.5
  ALARM:0
  ```

---

## 5. Per-Member Implementation Guide

### Member 1 — `src/relays.c` (`inc/relays.h`)
- **Functions to implement:** `Relays_Init()`, `Relays_SetLamp(uint8_t on)`, `Relays_SetPlug(uint8_t on)`, `Relays_GetLamp()`, `Relays_GetPlug()`.
- **What to do:**
  1. Enable Port A clock (`SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0;`) and wait for `SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0`.
  2. Configure **only** `PA2` and `PA3` (`PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK`) as digital outputs using bitwise `|=` and `&= ~`.
  3. **Drive both outputs to the physical OFF level BEFORE or immediately when enabling outputs** so relays never glitch ON at boot.
  4. Handle active-low vs. active-high relay trigger polarity **inside `relays.c`** (e.g., `#define RELAY_ACTIVE_LOW 1`), so callers always pass `1 = ON` and `0 = OFF`, and `Relays_GetLamp()` / `Relays_GetPlug()` always return logical `1 = ON` or `0 = OFF`.
  5. **Hardware check:** Many 5 V optocoupler relay modules are active-low and can struggle to turn fully OFF from a 3.3 V GPIO pin. Test your exact 2-channel relay board on `PA2`/`PA3` early in Stage 1 (if it stays faintly ON at 3.3 V, configure `GPIO_PORTA_ODR_R` open-drain or use a small NPN transistor stage).

### Member 2 — `src/door.c` (`inc/door.h`)
- **Functions to implement:** `Door_Init()`, `Door_Update(uint32_t now_ms)`, `Door_GetState()`.
- **What to do:**
  1. Enable Port A clock (`|= SYSCTL_RCGCGPIO_R0`) and wait for `SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0`.
  2. Configure **only** `PA4` (`PIN_DOOR_SWITCH_MASK`) as digital input (`DIR &= ~mask`, `DEN |= mask`) with **internal pull-up enabled** (`GPIO_PORTA_PUR_R |= mask`).
  3. In `Door_Init()`, read the current physical pin level and latch it into your confirmed state so booting never emits a fake `DOOR:...` event.
  4. In `Door_Update(uint32_t now_ms)`, implement **non-blocking debouncing** using `now_ms` and `DOOR_DEBOUNCE_MS` (30 ms). Only return `1` when the debounced state actually flips (`OPEN <-> CLOSED`).
  5. **Hardware check:** Test your physical magnetic reed switch with the magnet near vs. away to verify whether magnet-closed reads `0` (normally-open reed switch closes to GND when magnet is near) or `1` (normally-closed reed switch), and map accordingly to `DOOR_STATE_CLOSED` / `DOOR_STATE_OPEN`.

### Member 3 — `src/temp.c` (`inc/temp.h`)
- **Functions to implement:** `Temp_Init(int16_t default_limit_c)`, `Temp_ReadCelsiusX10()`, `Temp_SetLimit(int16_t limit_c)`, `Temp_GetLimit()`, `Temp_UpdateAlarm(int16_t temp_c_x10, uint8_t *out_alarm_state)`, `Temp_GetAlarmState()`.
- **What to do:**
  1. Enable GPIO Port E (`SYSCTL_RCGCGPIO_R4`) and ADC0 (`SYSCTL_RCGCADC_R0`), waiting for `PRGPIO` and `PRADC`.
  2. Configure `PE3` as analog input: `AFSEL |= mask`, `DEN &= ~mask`, `AMSEL |= mask`.
  3. Configure ADC0 Sample Sequencer 3 (`SS3`) for software trigger (`EMUX`), channel `0` (`AIN0`), and single-sample interrupt flag (`IE0 | END0`).
  4. In `Temp_ReadCelsiusX10()`, take multiple samples (e.g., 16 samples), average them (`adc_avg`), and convert to **tenths of a °C** (`int16_t`) using integer math:
     ```c
     /* 3.3 V VREF = 3300 mV; LM35 = 10 mV/°C = 1 mV per 0.1 °C */
     int16_t temp_c_x10 = (int16_t)(((uint32_t)adc_avg * 3300UL + 2047UL) / 4095UL);
     ```
     Example: `27.5 °C` returns `275`.
  5. In `Temp_UpdateAlarm(int16_t temp_c_x10, uint8_t *out_alarm_state)`, compare `temp_c_x10 > (limit_c * 10)`:
     - `1` when strictly above limit (`301 > 300`).
     - `0` when at or below limit (`300 <= 300`).
     - Return `1` **only** when the state changes (`0 → 1` or `1 → 0`), and always write the current state to `*out_alarm_state` (if non-`NULL`).

### Member 4 — `src/comm_uart1.c` (`inc/comm_uart1.h`)
- **Functions to implement:** `Comm_Init()`, `Comm_PollCommand(AppCommand_t *out_cmd)`, `Comm_SendAckLamp()`, `Comm_SendAckPlug()`, `Comm_SendAckLimit()`, `Comm_SendTemp()`, `Comm_SendDoor()`, `Comm_SendAlarm()`, `Comm_SendStatus()`.
- **What to do:**
  1. Enable Port B (`SYSCTL_RCGCGPIO_R1`) and UART1 (`SYSCTL_RCGCUART_R1`), waiting for `PRGPIO` and `PRUART`.
  2. Configure `PB0` (`U1Rx`) and `PB1` (`U1Tx`): `AFSEL |= 0x03`, `PCTL` mux `1` on `PB0`/`PB1`, `DEN |= 0x03`, `AMSEL &= ~0x03`.
  3. Disable UART1 (`CTL &= ~UART_CTL_UARTEN`), write `UART1_IBRD_R = UART1_IBRD_VAL` (`104`) and `UART1_FBRD_R = UART1_FBRD_VAL` (`11`), set 8N1 (`LCRH = 0x60` or `0x70` with FIFO), enable RX interrupt (`IM |= UART_IM_RXIM | UART_IM_RTIM`), enable NVIC IRQ for UART1 (IRQ #6 → `NVIC_EN0_R |= (1U << 6)`), and re-enable UART1 (`UARTEN | TXE | RXE`).
  4. Buffer incoming characters inside `UART1_Handler()` until `\n` (strip optional `\r` so both `\r\n` and `\n` work!). Protect against buffer overflow using `UART1_RX_BUF_SIZE` (64 bytes).
  5. In `Comm_PollCommand()`, parse exact valid commands (`LAMP:0`, `LAMP:1`, `PLUG:0`, `PLUG:1`, `LIMIT:<whole_number>`, `STATUS?`) and silently discard malformed lines.
  6. **Format `TEMP:<xx.x>\n` without floating-point `printf`** (works with IAR's default Small library):
     ```c
     int16_t abs_val = (temp_c_x10 < 0) ? (int16_t)(-temp_c_x10) : temp_c_x10;
     int16_t whole   = (int16_t)(abs_val / 10);
     int16_t frac    = (int16_t)(abs_val % 10);
     /* Use snprintf(buf, sizeof(buf), "TEMP:%d.%d\n", whole, frac); (with '-' if negative) */
     ```
  7. In `Comm_SendStatus(const SystemState_t *state)`, transmit the **5 separate lines** (`LAMP:`, `PLUG:`, `DOOR:`, `TEMP:`, `ALARM:`) — do **not** send `ACK:STATUS?`.

---

## 6. Critical Rules — What Every Member Must Take Care Of

### Rule 1: Shared GPIO Port A (`PA2`, `PA3`, `PA4`) — NEVER Use Plain `=`!
Member 1 (`PA2`, `PA3`) and Member 2 (`PA4`) **both use GPIO Port A**. Writing `GPIO_PORTA_DIR_R = 0x0C;` will break the other member's pin!

```c
/* WRONG — overwrites your teammate's Port A pins! */
GPIO_PORTA_DIR_R = PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK;
GPIO_PORTA_DATA_R = PIN_LAMP_RELAY_MASK;

/* RIGHT — modifies ONLY your own bits */
SYSCTL_RCGCGPIO_R |= SYSCTL_RCGCGPIO_R0;
while ((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R0) == 0U) {}

GPIO_PORTA_DIR_R  |=  (PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK);
GPIO_PORTA_DEN_R  |=  (PIN_LAMP_RELAY_MASK | PIN_PLUG_RELAY_MASK);
GPIO_PORTA_DATA_R |=   PIN_LAMP_RELAY_MASK;   /* Set PA2 high */
GPIO_PORTA_DATA_R &=  ~PIN_LAMP_RELAY_MASK;   /* Set PA2 low  */
```

### Rule 2: Do Not Modify Clock or SysTick Registers
Member 5 configures the **16 MHz** clock (`SYSCTL_RCC_R` / `SYSCTL_RCC2_R`) and **1 ms SysTick** (`NVIC_ST_*`) in `main.c`. Do not touch these registers in any driver. If you need timestamps, `#include "app_core.h"` and call `System_GetMillis()`.

### Rule 3: Keep All Drivers Non-Blocking
Never put long busy-wait loops (like `delay_ms(50)`) inside `Door_Update()`, `Temp_ReadCelsiusX10()`, or `Comm_PollCommand()`. Blocking delays stall command responses and drift timing.

### Rule 4: Do Not Edit `inc/*.h` Without Coordinating With Member 5
All headers inside `inc/` are the team's locked contract. If you discover a missing helper or need a signature change, tell Member 5 first so everyone stays in sync.

### Rule 5: Keep Hardware-Specific Code Out of `app_core.c`
Member 5's `app_core.c` has zero hardware register dependencies so the full command/state/alarm logic can be verified automatically on PC using GCC:
```powershell
gcc -Wall -Wextra -Werror -std=c99 -Iinc src/app_core.c tests/test_app_core.c -o tests/test_app_core.exe
.\tests\test_app_core.exe
```

---

## 7. Integration Order (Stage 1 → Stage 2 → Stage 3)

1. **Stage 1 (Isolated Driver Bring-Up):** Each member writes and tests their `.c` file on the TM4C123 LaunchPad while Member 5 builds `main.c` + `app_core.c` with `src/stubs/`.
2. **Stage 2 (Merge One Module at a Time):**
   - Swap in `src/comm_uart1.c` first → verify Bluetooth link at 9600 baud using *Serial Bluetooth Terminal* on a phone.
   - Swap in `src/relays.c` → verify `LAMP:1/0`, `PLUG:1/0`, and `ACK:` replies.
   - Swap in `src/door.c` → verify debounced `DOOR:OPEN` / `DOOR:CLOSED` messages.
   - Swap in `src/temp.c` → verify 1-second `TEMP:xx.x`, `LIMIT:<n>`, `ALARM:1/0`, and 5-line `STATUS?`.
3. **Stage 3 (Full Prototype & Report):** Verify 220 V relay safety/isolation, common 5 V/LaunchPad ground, record the 5-minute demo video, and merge flowcharts + troubleshooting logs into the Week 13 PDF report.
