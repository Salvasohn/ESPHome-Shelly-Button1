# SHBTN-2 hardware

From one opened unit, silkscreen `WifiButton_v0.2.0`, `B4223`. Part identification is visual; only the header was measured. The enclosure opens without apparent damage.

| Part | Observed | Meaning |
| --- | --- | --- |
| STM32 | 28-pin QFN `L031G6` | STM32L031G6: 32 KB flash, 8 KB RAM, no USB |
| ESP8266 | QFN with 26 MHz crystal | ESP8266EX |
| U8 | SOIC-8 | SPI flash, 2 MiB (manufacturer 0x0B, device 0x4015) |
| U6 | SOIC-8, reads like `TC4056A` | likely Li-ion charger |
| D8, D10 and one more | LED packages | probably the three STM32 LED outputs |
| Front button | component side | main button |
| `SW3` | other side, under the battery | probably the second input (STM32 PB3) |
| `J7`, `J8`, `J10` | USB side | unknown |

![Component side](photos/shbtn2-pcb-component-side.jpg)

![USB side](photos/shbtn2-pcb-usb-side.jpg)

## Programming header

Unpopulated 6-pad header, numbered from the left on the component-side photo.

| Pad | Function | Evidence |
| --- | --- | --- |
| 1 | UART0 TX | boot log |
| 2 | UART0 RX | esptool |
| 3 | 3.3 V | measured |
| 4 | holding it to GND keeps the ESP silent | probably reset/enable |
| 5 | GPIO0 | low at power-up gives download mode |
| 6 | GND | measured |

The ROM prints at 74880 baud, the stock bootloader and application at 115200. There is no automatic reset: use `--before no-reset --after no-reset-stub`. The Micro-USB port only charges; no USB device enumerates.

## ESP8266 pins

| GPIO | Use | Evidence |
| --- | --- | --- |
| 12, 13, 14, 15 | SPI to the STM32 (MISO, MOSI, SCLK, CS) | verified by communication |
| 16 | STM32 reset in the stock firmware (low 50 ms) | static; wiring not measured |
| 4 | STM32 boot select during a stock STM32 update | static; wiring not measured |

## STM32 pins (static analysis of its firmware)

| Port | Role |
| --- | --- |
| PC15 | main button |
| PB3 | second input |
| PB6 | external power |
| PA1 | output high while the ESP is in use; probably switches its supply |
| PA8, PA9, PA10 | LED outputs of CMD2 |
| PA4-PA7 | SPI1 |
| PA3 | on during an ADC reading |

The STM32 protocol is described in [stm32-protocol.md](stm32-protocol.md).

## Stock flash layout

rBoot 1.2.1-cesanta1; boot configuration at `0x7000`; applications at `0x8000` and `0x108000`; filesystems at `0xBB000` and `0x1BB000`. This ESPHome port does not keep the layout: it replaces the bootloader and uses the plain ESPHome layout.

## Sources consulted

Recorded 2026-12-24, before the unit was opened.

| Reference | Revision/anchor | Acquisition and limits |
| --- | --- | --- |
| [STMicroelectronics STM32L0 HAL driver](https://github.com/STMicroelectronics/stm32l0xx-hal-driver/tree/b6be1fcf863fe05224b0b858ee091f3376d80d0c) | v1.10.2, 2020-01-29, commit `b6be1fcf863fe05224b0b858ee091f3376d80d0c` | No copy included. Exact historical GPIO mode constants: input 0, output push-pull 1, AF push-pull 2, analog 3, rising interrupt 0x10110000, falling interrupt 0x10210000; speed 3, no pull 0. Comparison only, not compiled-version identity. BSD-3-Clause. |
| [ST AN4286](https://www.st.com/resource/en/application_note/an4286-how-to-use-spi-protocol-in-bootloader-on-stm32-mcus-stmicroelectronics.pdf#page=6) | Rev 16, p.6 SPI synchronization | Viewed indexed page; SPI master sends 0x5A then ACK sequence. No PDF bytes verified. Copyright ST; no copy included. |
| [ST AN2606](https://www.st.com/resource/en/application_note/cd00167594-stm32-microcontroller-system-memory%20%20-boot-mode-stmicroelectronics.pdf#page=44) | p.44 embedded bootloader comparison | Viewed indexed page; selected L0 device families support an SPI bootloader; exact model and activation/option-byte configuration unknown. No PDF bytes verified. |
| [ST RM0376](https://www.st.com/resource/en/reference_manual/dm00108281.pdf#page=161) | STM32L0x2 Stop mode entry, p.161 | Indexed documentation comparison: PDDS=0 and SLEEPDEEP, wake events. No PDF bytes verified; exact part unconfirmed. |
| [Espressif boot-mode selection](https://docs.espressif.com/projects/esptool/en/latest/esp8266/advanced-topics/boot-mode-selection.html), [serial connection](https://docs.espressif.com/projects/esptool/en/latest/esp8266/esptool/serial-connection.html) | Chip-level 3.3 V UART and boot straps | Technical guidance. No board pad mapping. |
| [Shelly product knowledge base](https://kb.shelly.cloud/knowledge-base/shelly-button-1) | Power/features | Viewed 2026-12-24; documented Micro-USB power and different response behavior on battery vs USB. No USB data or UART documented. |
| [Shelly Gen1 Button1 API](https://shelly-api-docs.shelly.cloud/gen1/#shelly-button1) | Overview, settings, status | USB-powered continuous Wi-Fi, battery wake/sleep, charger and act_reasons fields. Product-family reference, not schematic. |
| [FCC candidate 2BDC6-SHELLYBUT1](https://fccid.io/2bdc6shellybut1) | Grant 2024-03-15; model SHELLYBUT1 | Public exhibit index viewed; no verified mapping to SHBTN-2 logical rev prod-2020-10, batch 1. Schematic/block diagram metadata only; do not seek confidential files. |
| [FCC internal photos exhibit](https://fccid.io/2BDC6-SHELLYBUT1/Internal-Photos/Internal-Photos-7175484) | Document 7175484, 2 pages, 1,678,784 bytes, mirror-reported SHA-256 `72bbbd60b956da48e93aaa47127e0f316a8ff286c357633be0d5e250b1f88ba8` | Exhibit metadata only. Official attachment and attempted mirror PDF could not be retrieved with the available web tool. Hash reported by mirror, not independently verified; no component marking, net or pad has been read from the photographs. |
| [FCC label exhibit](https://fccid.io/2BDC6-SHELLYBUT1/Label/Label-Label-Location-7175485) and [manual exhibit](https://fccid.io/2BDC6-SHELLYBUT1/User-Manual/User-Manual-7175526) | Docs 7175485 and 7175526 | Metadata only, useful for future model cross-check; not evidence of PCB compatibility. |
