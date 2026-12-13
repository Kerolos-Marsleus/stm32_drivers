## TODO

// software pwm twiks

- [ ] Add hled_cfg.c/.h to every app that uses HLED (led_blink, led_button, switch_led_bar, ...)
- [ ] Decide what apps without HLED do (hled.c is compiled by +<HAL/>)
- [ ] .ini: one `app = <name>` per env, build filter + -I from ${this.app}
- [ ] Move cxx_flags out of build_flags (C++-only flags warn on C files)
- [ ] Fix APP_LEDS parentheses + replace magic 8U
- [ ] STK_enuGetElapsed() so apps don't need STK_MAX
- [ ] Remove `levels >= 0` and `levels <= 10` (always true)
- [ ] `10` → APP_LEVEL_MAX
- [ ] `Elapsed_20ms` → APP_DEBOUNCE_TICKS
- [ ] Break-it: buttons with GPIO_PUPD_NONE
- [ ] Interrupt mode: rewrite STK_enuDelayMs to use STK_u32TimeMs (no LOAD changes); wrap StartFromMax/GetTicks in #if POLLING
- [ ] Learn the build: platformio.ini, envs, -I, build_src_filter, compile vs link
- [ ] HLCD: robust re-init after MCU-only reset (0x3 ×3, HD44780 fig. 23/24, >4.1 ms after the first)
- RCC: add RCC_enuBusClkFreqGet(bus) (decode HPRE + PPRE1/2 in RCC_CFGR, §6.3.3); UART must use the bus clock, not a #define

UART RX: DMA + IDLE detection
UART: replace UART_pinCfg_t with GPIO_pinId_t

- HSPI: TX DMA stream errors are not reported. On TEIF the TX stream stops,
  RX never completes, and busy stays 1. Fix: register HSPI_vTxDmaDone on the
  TX stream (ignore DMA_OK; on error stop RX, clear busy, cbf(HSPI_DMA_ERROR)).

-ADC use only one conversion at a time by sqr3 conversion one -> i want it to use up to the 16 converstions
- clean unused masks in drivers