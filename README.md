# stm32_drivers

Bare-metal drivers for the **STM32F401 (Black Pill)** and **STM32F411RE (Nucleo-64)**,
written from the reference manual, with no vendor HAL. Built with PlatformIO (CMSIS framework).

## Layers

| Layer | Answers | Folder | Talks to |
|---|---|---|---|
| **APP**  | *What* should happen? (LED on while the button is pressed) | `src/APP/<app>/`  | HAL, BSP, MCAL |
| **HAL**  | *How* do I use this device? (an LED)                        | `src/HAL/<DRIVER>/` | MCAL |
| **BSP**  | *Where* is it on this board? (PA5, active-high)             | `src/BSP/board.h` | (facts only) |
| **MCAL** | *How* do I drive the chip? (GPIO, RCC registers)            | `src/MCAL/<DRIVER>/` | registers |

Rule: a layer only uses layers **below** it.

## Driver file pattern

| File | Contains | Who edits it |
|---|---|---|
| `x.h`     | public types and function prototypes | driver author |
| `x.c`     | the implementation                   | driver author |
| `x_cfg.h` | the list of things (e.g. LED names), in the app folder | project user |
| `x_cfg.c` | their details (port, pin, levels), in the app folder    | project user |
| `x_priv.h`| register map, masks (MCAL only)      | driver author |

## Drivers

**MCAL** (registers)

| Driver | What it does |
|---|---|
| RCC | clock sources, bus prescalers, peripheral clocks, runtime bus frequency |
| GPIO | pin mode, speed, pull, alternate function, read/write/toggle |
| NVIC | enable, pending and priority of interrupts |
| STK | SysTick time base |
| UART, SPI, I2C | asynchronous, interrupt-driven, callback when done |
| DMA | stream setup, start/stop, callback per stream |
| ADC | single-channel conversion |

**HAL** (devices)

| Driver | What it does |
|---|---|
| HCOMM | one object-oriented API for UART, SPI and I2C, by interrupt or DMA |
| HSERIAL, HSPI, HADC | UART, SPI and ADC by interrupt or DMA, chosen in the config |
| HLED, HSWITCH, HKEYPAD, HLCD | LEDs, debounced buttons, matrix keypad, 16x2 LCD |

**SERVICES:** SCHED, a periodic runnable scheduler on top of SysTick.

## HCOMM: one API for UART, SPI and I2C

The app fills a config, creates an object, and uses the same calls for every protocol:

```c
static HCOMM_inst_t uart;

HCOMM_enuCreateInst(&cfg, &uart);   /* picks the backend from cfg.protocol */
HCOMM_enuSetCbf(&uart, onDone);     /* onDone(event, status, inst), called from the ISR */
HCOMM_enuSend(&uart, buf, len);     /* or: uart.send(&uart, buf, len) */
HCOMM_enuSendDma(&uart, buf, len);  /* same, by DMA: needs cfg.dmaEn = 1U */

HCOMM_enuWriteRead(&sensor, &reg, 1U, data, 6U);  /* I2C: write reg, repeated START, read 6 bytes */
```

`CreateInst` stores function pointers in the object, so a call goes straight to the right
protocol with no `switch`. It is a C++ virtual method written in C.

| | send | recv | transfer | sendDma, recvDma | transferDma | writeRead |
|---|---|---|---|---|---|---|
| UART | yes, can run together with recv | yes | not supported | yes | not supported | not supported |
| SPI  | yes | yes (clocks out 0xFF) | yes | yes | yes | not supported |
| I2C  | yes | yes | not supported | not yet | not supported | yes |

With `dmaEn = 1U`, the same object can use both the interrupt and the DMA methods.
The app fills `txDma` and `rxDma` in the config, and enables the DMA clock.

`transfer` sends and receives at the same time. `writeRead` writes first, then reads, and calls
the callback once with `HCOMM_EVENT_TRANSFER_DONE`.

**Limits**

- I2C has no DMA yet.
- SPI moves 8-bit frames only; `SPI_FRAME_16BIT` is not rejected, so do not use it.
- UART `sendDma` reports `TX_DONE` 1-2 bytes before the last bit leaves the pin.
- One object per hardware channel.
- Start an object's transfers from one place only (main or its callback).
- The app drives SPI chip select.

**Demo:** `pio run -e hcomm_test -t upload`, then open a 9600-baud monitor on PA2/PA3.
It prints `SPI OK` (loopback wire PB5 to PB4) and `I2C OK` (PCF8574 at 0x27 on PB8/PB9),
then echoes what you type.

## Building

Each environment is `<app>_<board>`:

```bash
pio run -e led_button_blackpill -t upload
pio run -e led_button_nucleo    -t upload
pio test -e native              # unit tests on the PC
```

The board is selected at build time: each env's base adds `-D BOARD_BLACKPILL_F401`
or `-D BOARD_NUCLEO_F411`, and `src/BSP/board.h` turns that into pins.

## Boards

| | Black Pill (F401CC) | Nucleo (F411RE) |
|---|---|---|
| User LED | PC13, active-low  | PA5 (LD2), active-high |
| User button | PA0 (KEY), needs internal pull-up | PC13 (B1), pull-up on the board |
| Debugger | external ST-Link (SWDIO, SWCLK, GND, 3.3 V) | on-board ST-LINK/V2-1 |

## How to add an LED

1. `src/APP/<app>/hled_cfg.h`: add a name above `HLED_COUNT`, e.g. `HLED_BRAKE`.
2. `src/APP/<app>/hled_cfg.c`: add its row (port, pin, output type, speed, active level).

`HLED_enuInit()` configures it automatically; the app calls `HLED_enuTurnOn(HLED_BRAKE)`.

## How to add an app

1. Create `src/APP/<app>/main.c`.
2. Add an env in `platformio.ini`:
   `build_src_filter = ${common.mcal_base} +<MCAL/UART/> +<APP/<app>/>` (list only the drivers it uses)
3. Put the `x_cfg.h` / `x_cfg.c` files of those drivers in the app folder.