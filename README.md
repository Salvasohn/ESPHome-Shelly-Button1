# Shelly Button1 to ESPHome

<p align="center">
  <a href="https://www.shelly.com/de/products/shelly-button1-white"><img src="hardware/photos/shelly-button1-product.png" alt="Shelly Button1, white" width="320"></a><br>
  <sub>Shelly Button1 (SHBTN-2). Product image © Shelly, <a href="https://www.shelly.com/de/products/shelly-button1-white">manufacturer's page</a>.</sub>
</p>

ESPHome firmware for the battery powered **Shelly Button1, model SHBTN-2 (Gen1)**. The button talks to Home Assistant directly, without the Shelly firmware or cloud: single, double, triple and long presses arrive as events, battery level and USB power as sensors, and the red, green and blue LEDs can be switched from your automations to give feedback.

Independent community project, not affiliated with Shelly.

> **The device has to be opened** and flashed once over a UART header; installing over the air from the stock firmware is not supported. Make a full flash backup first. You do this at your own risk and probably lose your warranty.

## Features and status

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

## Setting up a new Shelly Button1

### What you need

- Shelly Button1 **SHBTN-2** (tested on PCB `WifiButton_v0.2.0`)
- USB to UART adapter with **3.3 V** logic levels
- Micro-USB cable and power supply
- thin wires and a soldering iron, or spring-loaded test pins
- a computer with [esptool](https://github.com/espressif/esptool) (`pip install esptool`)
- Home Assistant with ESPHome 2026.12 or newer
- a 2.4 GHz Wi-Fi network

In the commands below, replace `COM4` with your adapter's port (for example `/dev/ttyUSB0` on Linux).

### Step 1: Open the button and connect the adapter

Open the enclosure and locate the unpopulated 6-pad header. Pads are numbered from the left on this photo:

![Component side with the 6-pad header](hardware/photos/shbtn2-pcb-component-side.jpg)

| Button pad | Connect to |
| --- | --- |
| 1 (UART TX) | adapter **RX** |
| 2 (UART RX) | adapter **TX** |
| 5 (GPIO0) | GND through a resistor, only to enter download mode |
| 6 (GND) | adapter **GND** |
| 3 (3.3 V), 4 | leave unconnected |

Power the button through its **USB port**, not from the adapter. **Never apply 5 V to the header.**

### Step 2: Back up the stock firmware

Enter download mode: connect pad 5 to GND, then plug in USB (if it was already plugged in, unplug it first). Read the whole flash (2 MiB) twice:

```bash
python -m esptool --chip esp8266 --port COM4 --before no-reset --after no-reset-stub read-flash 0 0x200000 backup-a.bin
```

```bash
python -m esptool --chip esp8266 --port COM4 --before no-reset --after no-reset-stub read-flash 0 0x200000 backup-b.bin
```

Compare the two files; they must be identical (Windows: `fc /b backup-a.bin backup-b.bin`, Linux/macOS: `cmp backup-a.bin backup-b.bin`). If a long read stops midway, read in 128 KiB parts and repeat the failed ones.

Keep the backup private: it contains your Wi-Fi and cloud credentials. Writing it back to offset 0 is the way back to stock; this has not been exercised in this project.

### Step 3: Prepare ESPHome

1. In the ESPHome dashboard create a new device and replace its configuration with [`esphome/shelly_button1.yaml`](esphome/shelly_button1.yaml). This is the only file you need; the component is downloaded from this repository.
2. At the top, set `static_ip`, `gateway` and `subnet` to your network. Choose a free address and reserve it in your router.
3. Add these entries to your `secrets.yaml`:

```yaml
wifi_ssid: "YOUR_2_4_GHZ_WIFI"
wifi_password: "YOUR_WIFI_PASSWORD"
api_encryption_key: "BASE64_32_BYTE_KEY"
ota_password: "CHOOSE_A_PASSWORD"
fallback_ap_password: "CHOOSE_A_PASSWORD"
```

A key for `api_encryption_key` is generated on the [ESPHome API page](https://esphome.io/components/api/), or with `openssl rand -base64 32`.

### Step 4: Build and flash

1. In the ESPHome dashboard choose **Install → Manual download → Factory format**.
2. Put the button into download mode again (pad 5 to GND, then plug in USB).
3. Write the downloaded file:

```bash
python -m esptool --chip esp8266 --port COM4 --before no-reset --after no-reset-stub write-flash 0x0 shelly-button-1-factory.bin
```

4. Unplug USB, remove the GPIO0 connection, and plug USB in again.

### Step 5: Add it to Home Assistant

Keep USB connected so the button stays awake. Under **Settings → Devices & services** Home Assistant offers the new ESPHome device; add it and enter your `api_encryption_key`.

If the button cannot reach your Wi-Fi, it opens the access point `Shelly-Button1-Setup` after 20 s. You can also set the Wi-Fi over UART with [`esphome/tools/improv_wifi.py`](esphome/tools/improv_wifi.py).

### Step 6: Test and close

1. Press the button and check that the **Button** entity reports the press.
2. Unplug USB and press again. The LED blinks white while the press is delivered; after a few seconds the button switches itself off.
3. Disconnect the adapter and close the enclosure.

Later updates go over the air from the ESPHome dashboard. Keep USB connected while updating.

## Using it in Home Assistant

| Entity | Content |
| --- | --- |
| `event` Button | `single`, `double`, `triple`, `long` |
| `sensor` Battery | percent |
| `binary_sensor` Power supply | USB power present |
| `switch` LED red / green / blue | feedback LEDs, usable while the button is awake |

Example: toggle a light and show the result on the button (green = on, red = off). Adjust the entity names to yours.

```yaml
alias: Shelly Button1 toggles a light
triggers:
  - trigger: state
    entity_id: event.shelly_button_1_button
    not_to: unavailable
conditions:
  - condition: state
    entity_id: event.shelly_button_1_button
    attribute: event_type
    state: single
actions:
  - action: light.toggle
    target:
      entity_id: light.your_light
  - delay: "00:00:01"
  - action: switch.turn_on
    target:
      entity_id: >
        switch.shelly_button_1_led_{{ 'green' if is_state('light.your_light', 'on') else 'red' }}
mode: restart
```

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

White blinks while a press is delivered, red means it was not delivered. After delivery, Home Assistant can set the LEDs with the three switches; if none is switched within `status_wait`, they go off.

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

## Support the project

If this project saved you some time, you can [sponsor it on GitHub](https://github.com/sponsors/Salvasohn). Sponsoring is voluntary and does not include support or a promise of new features.

## License

Code and documentation: [MIT](LICENSE). Third-party material: [NOTICE](NOTICE.md). Changes: [CHANGELOG](CHANGELOG.md).
