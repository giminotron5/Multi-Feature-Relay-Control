# Multi Feature Relay Control

[![PlatformIO](https://img.shields.io/badge/PlatformIO-Arduino-orange.svg)](https://platformio.org/)
[![Board](https://img.shields.io/badge/Board-Arduino%20Uno-00979D.svg)](https://www.arduino.cc/)
[![ESP-01](https://img.shields.io/badge/WiFi-ESP--01-E7352C.svg)](https://www.espressif.com/)

**Multi Feature Relay Control** is an Arduino Uno project for controlling up to nine relays using:

- A responsive Wi-Fi web interface
- An infrared (IR) remote
- A 7-segment status display
- An optional active buzzer

The firmware supports independent feature flags, so you can build a Wi-Fi relay controller, an IR relay controller, or a reduced hardware configuration that uses only the components you need.

## Features

- Control **1 to 9 relays**
- Control relays individually or switch all relays on/off
- ESP-01 Wi-Fi **SoftAP** with a unique SSID
- Mobile-friendly web interface
- Low-memory HTTP implementation for the ATmega328P
- IR remote control with repeat-frame filtering
- 7-segment display showing the latest activated relay
- Optional buzzer feedback for relay state changes
- Active-low relay output by default
- Configurable common-cathode/common-anode 7-segment display
- Desktop mock interface for testing the web UI without hardware

## Hardware

### Main Components

| Component | Purpose |
|---|---|
| Arduino Uno / ATmega328P | Main controller |
| ESP-01 | Wi-Fi access point and web server |
| Relay module | Switch external loads |
| IR receiver | Receive remote-control commands |
| 7-segment display | Show relay status |
| Active buzzer | Optional button/relay feedback |

> This project may control mains-powered devices. An Arduino, relay module, and ESP-01 operate at low voltage. Only qualified personnel should work with mains wiring. Disconnect power before changing wiring.

### Default Pin Map

| Function | Arduino Pin |
|---|---|
| IR receiver signal | D2 |
| Active buzzer | D3 |
| 7-segment A | D4 |
| 7-segment B | D5 |
| 7-segment C | D6 |
| 7-segment D | D7 |
| 7-segment E | D8 |
| 7-segment F | D9 |
| 7-segment G | D10 |
| Relay 1 | D11 |
| Relay 2 | D12 |
| Relay 3 | D13 |
| Relay 4 | A0 |
| Relay 5 | A1 |
| Relay 6 | A2 |
| Relay 7 | A3 |
| Relay 8 | A4 |
| Relay 9 | A5 |

The ESP-01 communicates with the Uno through hardware serial:

| ESP-01 | Arduino Uno |
|---|---|
| TX | D0 / RX |
| RX | D1 / TX |
| VCC | 3.3 V supply |
| GND | GND |

Use a reliable 3.3 V ESP-01 power supply rated for its Wi-Fi transmit current. Do not connect ESP-01 VCC directly to the Uno's 5 V output.

## 7-Segment Display Behavior

The 7-segment display indicates the current relay state:

- `0` — all relays are OFF
- `1` to `9` — most recently activated relay
- `F` — all configured relays are ON

The display type defaults to **common cathode**. Change `SEG_TYPE` in `src/main.cpp` if the hardware uses a common-anode display.

## Wi-Fi Web Interface

The ESP-01 creates a WPA2 SoftAP. The default access point name is generated from the module MAC address:

```text
RelayControl-XXXXXX
```

For example:

```text
RelayControl-A1B2C3
```

The default password is:

```text
12345678
```

After connecting to the access point, open:

```text
http://192.168.4.1
```

The web interface provides:

- Individual ON/OFF controls
- `ALL ON` and `ALL OFF` controls
- Automatic relay-state polling every second

### ESP-01 Configuration

The Wi-Fi settings can be changed in `src/main.cpp`:

```cpp
#define WIFI_AP_SSID_PREFIX "RelayControl"
#define WIFI_AP_PASSWORD    "12345678"
#define WIFI_AP_CHANNEL     1
```

The Wi-Fi password must contain 8 to 63 characters.

## IR Remote Control

The firmware uses the `IRremote` library and ignores repeated IR frames caused by holding a remote button.

The default NEC command values are:

| IR Command | Action |
|---|---|
| `0x0D` | Toggle all relays |
| `0x0C` | Toggle Relay 1 |
| `0x18` | Toggle Relay 2 |
| `0x5E` | Toggle Relay 3 |
| `0x0B` | Toggle Relay 4 |
| `0x1C` | Toggle Relay 5 |
| `0x5A` | Toggle Relay 6 |
| `0x42` | Toggle Relay 7 |
| `0x52` | Toggle Relay 8 |
| `0x4A` | Toggle Relay 9 |

Update `IR_CMD_*` values in `src/main.cpp` if your remote uses different command codes.

An IR diagnostic sketch is available at:

```text
product/IR_Diagnostic/IR_Diagnostic.ino
```

## HTTP API

The ESP-01 web server provides a small HTTP API.

### Get relay state

```http
GET /api/state
```

Response:

```json
[0,1,0,0]
```

Each array item represents one relay: `1` is ON and `0` is OFF.

### Set one relay

```http
GET /relay?ch=3&state=1
```

- `ch` is the relay number from `1` to `RELAY_COUNT`
- `state=1` turns a relay ON
- `state=0` turns a relay OFF

### Set all relays

```http
GET /all?state=1
```

- `state=1` turns all relays ON
- `state=0` turns all relays OFF

## Configuration

All primary options are near the top of `src/main.cpp`.

```cpp
#define ENABLE_IR      1
#define ENABLE_WIFI    1
#define ENABLE_BUZZER  1
#define RELAY_COUNT    9
```

| Option | Values | Description |
|---|---|---|
| `ENABLE_IR` | `0` or `1` | Enables or disables the IR receiver |
| `ENABLE_WIFI` | `0` or `1` | Enables or disables the ESP-01 web server |
| `ENABLE_BUZZER` | `0` or `1` | Enables or disables buzzer feedback |
| `RELAY_COUNT` | `1` to `9` | Sets the number of configured relays |

Additional relay settings:

```cpp
#define RELAY_ACTIVE_LOW    true
#define RELAY_DEFAULT_STATE false
```

With `RELAY_ACTIVE_LOW` enabled, a relay turns ON when its Arduino output is LOW. This is appropriate for most active-low relay modules.

## Build and Upload

### PlatformIO

1. Install [Visual Studio Code](https://code.visualstudio.com/) and the PlatformIO IDE extension.
2. Open this project folder.
3. Connect an Arduino Uno with a USB cable.
4. Build and upload:

```bash
pio run --target upload
```

The PlatformIO configuration is in `platformio.ini`:

- Platform: `atmelavr`
- Board: `uno`
- Framework: `arduino`

The build installs these libraries:

- `IRremote` 4.7.1 or newer compatible release
- `WiFiEspAT` 2.0.0 or newer compatible release

### Arduino IDE

The ready-to-open sketch is located at:

```text
product/Multi_Feature_Relay_Control/Multi_Feature_Relay_Control.ino
```

Install the same required libraries, select **Arduino Uno** under **Boards**, select the correct COM port, and upload the sketch.

> The sketch in `product/Multi_Feature_Relay_Control` has `ENABLE_WIFI` set to `0`. Enable Wi-Fi in the source if you need the ESP-01 web server.

## Desktop Web UI Preview

The web interface can be previewed without Arduino or ESP-01 hardware.

Open:

```text
src/web_ui/index.html
```

The preview uses a local mock ESP implementation. It supports relay buttons, individual relay state, and `ALL ON` / `ALL OFF` controls.

To change the mock relay count, edit `n` in `src/web_ui/script.js`:

```javascript
const n = 4;
```

## Project Structure

```text
Multi Feature Relay Control/
├── src/
│   ├── main.cpp
│   └── web_ui/
│       ├── index.html
│       ├── script.js
│       └── style.css
├── product/
│   ├── Multi_Feature_Relay_Control/
│   │   └── Multi_Feature_Relay_Control.ino
│   └── IR_Diagnostic/
│       └── IR_Diagnostic.ino
├── platformio.ini
└── README.md
```

## Troubleshooting

### ESP-01 does not appear

- Verify all ground connections.
- Verify that ESP-01 VCC is supplied with a stable 3.3 V source.
- Verify ESP-01 TX/RX wiring.
- Confirm the ESP-01 has AT firmware compatible with `WiFiEspAT`.
- Confirm `ESP_BAUD_RATE` matches the ESP-01 serial firmware.

### Relays activate unexpectedly

- Verify whether the relay module is active-low or active-high.
- Adjust `RELAY_ACTIVE_LOW`.
- Do not leave relay outputs floating during startup.

### IR remote does not control relays

- Check the IR receiver signal, VCC, and ground connections.
- Record the received command code with the IR diagnostic sketch.
- Replace the `IR_CMD_*` values in `src/main.cpp`.
- Keep the IR receiver away from strong interference.

### 7-segment display shows the wrong number

- Verify `SEG_TYPE` matches the display hardware.
- Check segment A through G wiring against D4 through D10.
- Verify the pin and relay configuration after changing `RELAY_COUNT`.

## Keywords

Arduino Uno relay controller, ESP-01 Wi-Fi relay, web-controlled relay, 1 to 9 channel relay, IR remote relay controller, 7-segment relay status display, Arduino SoftAP relay control, relay control HTTP API, PlatformIO Arduino project.

## Contributing

Contributions, bug reports, improvements, and new hardware examples are welcome. Please open an issue or submit a pull request with a clear description of the change.
