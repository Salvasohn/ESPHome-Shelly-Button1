# Shelly Button1 to ESPHome

ESPHome firmware for the battery powered **Shelly Button1, model SHBTN-2 (Gen1)**, and the notes needed to port or extend it yourself. Independent community project, not affiliated with Shelly.

> **The device has to be opened.** The first installation goes over a UART header. Installing from the stock firmware over the air is not supported. Make a full flash backup first; you do this at your own risk.

## What works

Observed on one unit (hardware `WifiButton_v0.2.0`):

| Feature | State |
| --- | --- |
| Button events in Home Assistant | works on battery; `single`, `double`, `triple`, `long` |
| Power off between presses | works; the unit stays off until the next press |
| Time from press to connection | about 5 s |
| USB power | reported as "Power supply"; the unit stays on while powered |
| Updates | ESPHome OTA |
| Battery | percent, with the conversion of the stock firmware |
| LEDs | white on press (STM32); red, green and blue as Home Assistant switches |

Double, triple and long presses come from the analysed protocol and are not confirmed. Open points: [protocol notes](hardware/stm32-protocol.md#open).

## How it works

An STM32L031 owns the button, the LEDs and the power supply of the ESP8266. A press powers the ESP. The firmware reads the event over SPI, connects to Wi-Fi, delivers it to Home Assistant and asks the STM32 to cut power. The STM32 firmware is not changed. Details: [hardware](hardware/README.md), [protocol](hardware/stm32-protocol.md).

## Installation

You need a 3.3 V USB UART adapter, [esptool](https://github.com/espressif/esptool) and ESPHome 2026.12 or newer.

### 1. Wire the header

See the [pad table and photos](hardware/README.md#programming-header). Connect GND, TX and RX; power the button over its USB port. **Never apply 5 V to the header.** For download mode, hold GPIO0 (pad 5) to GND through a resistor while applying power.

### 2. Back up the flash

Read all 2 MiB twice and compare. The dumps contain your Wi-Fi and cloud credentials: keep them private.

```bash
python -m esptool --chip esp8266 --port COM4 --before no-reset --after no-reset-stub read-flash 0 0x200000 backup-a.bin
```

If a long read stops midway, read in 128 KiB parts and repeat the failed ones. Writing the backup to offset 0 is the way back to stock; this has not been exercised in this project.

### 3. Build

Copy [`esphome/shelly_button1.yaml`](esphome/shelly_button1.yaml) into ESPHome. It is the only file needed: the component is fetched from this repository. Set `static_ip`, `gateway` and `subnet` at the top to your network, and add the entries of [`secrets.example.yaml`](esphome/secrets.example.yaml) to your `secrets.yaml`.

### 4. Flash

In download mode, write the factory image that ESPHome built:

```bash
python -m esptool --chip esp8266 --port COM4 --before no-reset --after no-reset-stub write-flash 0x0 shelly-button-1-factory.bin
```

Release GPIO0 and power cycle. Later updates go over the air; keep USB connected while updating.

Wi-Fi can also be set over UART with [`esphome/tools/improv_wifi.py`](esphome/tools/improv_wifi.py). After 20 s without a network the device opens the access point `Shelly-Button1-Setup`.

## Configuration

| Option of `shbtn2_button` | Default | Meaning |
| --- | --- | --- |
| `multipress` | 600ms | window for double and triple presses |
| `longpress` | 800ms | threshold for a long press |
| `idle_off` | 10s | power off after delivery |
| `max_awake` | 60s | power off if Home Assistant never connects |
| `ack_timeout` | 10s | LED turns red if the press is not delivered by then |
| `status_wait` | 3s | time for Home Assistant to set the LEDs; 0s shows green on delivery |
| `stay_awake` | false | never power off; for tracing, drains the battery |

Independent of these, the unit powers off after 150 s on battery, or 300 s without stored Wi-Fi. It never powers off while USB is connected.

## LEDs

White blinks while a press is delivered, red means it was not delivered. After delivery, the switches "LED red", "LED green" and "LED blue" set the LEDs; if none is switched within `status_wait`, they go off. The switches work only while the device is awake.

## Porting notes

- Never drive **GPIO16**; the stock firmware uses it to reset the STM32.
- Without a keep-awake command (CMD4) the STM32 cuts power after about three minutes, also during an update.
- Switch Wi-Fi off before asking for power-off; otherwise the unit restarted in a loop.
- The STM32 measures its ADC value at start and then about once per hour of awake time, so the battery level may change rarely on battery.
- Press timings are zero after the STM32 boots until CMD3 is sent.

## Development

Host tests need only a C++17 compiler:

```bash
for f in esphome/tests/*.cpp; do g++ -std=c++17 -Wall -Wextra -Werror -Iesphome/components/shbtn2_button "$f" -o /tmp/t && /tmp/t || echo FAIL "$f"; done
```

## License

Code and documentation: [MIT](LICENSE). Third-party material: [NOTICE](NOTICE.md). Changes: [CHANGELOG](CHANGELOG.md).
