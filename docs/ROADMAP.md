# Roadmap

What the drivers do not support yet, in the order it should be done.
Small per-app tasks stay in `TODO.md`.

**Status (22 Dec 2026): 27 of 46 important features done (59%).**
Tick a box when it is tested on the board, then update this line.

## 1. Fix first: wrong or silent behaviour in existing drivers

- [ ] **RCC: flash wait states.** `RCC_enuSysClkSelect` never sets `FLASH_ACR.LATENCY`. Above 30 MHz
      the CPU reads flash too fast and crashes, so 84 MHz is not usable. Set the latency before
      switching up and after switching down (RM0368, embedded flash chapter).
- [ ] **I2C: repeated START.** The `stop` argument is saved but never used: STOP is always sent.
      Many sensors need write-register, repeated START, read.
- [ ] **UART: error reporting.** The ISR ignores ORE, FE and NF, and the callback always gets
      `UART_OK`.
- [ ] **SPI: 16-bit frames.** `SPI_FRAME_16BIT` is accepted, but the ISR handles only 8 bits.
      Support it, or reject it in `SPI_enuCheckCfg`.
- [ ] **I2C: timeout and bus recovery.** If a slave holds the bus, a transfer never ends and
      `busy` stays 1.

## 2. Missing drivers

- [ ] **EXTI:** pin interrupts (buttons, sensor data-ready lines).
- [ ] **TIM: time base** (periodic interrupt, microsecond delay).
- [ ] **TIM: PWM** (motors, servos, LED dimming).
- [ ] **TIM: input capture** (RPM, ultrasonic sensor, pulse width).
- [ ] **IWDG:** watchdog reset when the program hangs.
- [ ] **PWR:** Sleep and Stop modes.

## 3. Extend existing drivers

- [ ] **HCOMM: DMA mode** for UART and SPI (in progress, `feature/hcomm-dma`).
- [ ] **UART: receive an unknown length** (DMA + IDLE line interrupt).
- [ ] **DMA: circular mode with half-transfer callback.** The circular bit can be set, but only
      transfer-complete is reported.
- [ ] **ADC: scan several channels** in one sequence (today one conversion at a time).
- [ ] **ADC: continuous or timer-triggered** conversion.
- [ ] **SPI: chip select.** `nssPin` is in `SPI_cfg_t` but nothing drives it.
- [ ] **NVIC: priority grouping** (`SCB_AIRCR.PRIGROUP`).

## 4. Quality

- [ ] **Unit tests + CI.** Only RCC has tests (2). Add GPIO, UART baud rate and HCOMM with fake
      drivers, and run them with GitHub Actions on every push.

## Known limits, accepted for now

| Limit | If needed later |
|---|---|
| HCOMM moves 8-bit data only | take the DMA size from `SPI_FRAME_16BIT`, do not add a new setting |
| HCOMM: one object per hardware channel | separate the bus from the device (several I2C addresses on one bus) |
| HCOMM: start transfers from one place only | protect the busy check with a critical section |
| HCOMM: UART DMA `TX_DONE` comes 1-2 bytes early | wait for the USART `TC` flag |
| I2C has no DMA | `I2C_enuSetDma` and `I2C_enuGetDataRegAddr` are declared but not written |
| HSPI does not report TX stream errors | see `TODO.md` |

## Nice to have

SPI slave, I2C slave, UART 9-bit data, RTC, internal flash write, USB.

## Done

RCC: clock sources and PLL, prescalers, peripheral clocks, bus frequency, reset cause ·
GPIO: pin setup, read/write/toggle · NVIC: enable, pending, priority · STK: 1 ms time base ·
UART: async send, async receive, DMA requests, runtime config ·
SPI: async master, error reporting, DMA requests ·
I2C: master send/receive at 100/400 kHz, error reporting, device check ·
DMA: peripheral-memory, memory-memory, callbacks with errors ·
ADC: single conversion by interrupt, single conversion by DMA ·
HCOMM: one API for UART, SPI and I2C · HAL: LED, switch, keypad, LCD · SCHED.
