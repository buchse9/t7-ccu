# t7-ccu

[![Build](https://github.com/buchse9/t7-ccu/actions/workflows/build.yml/badge.svg)](https://github.com/buchse9/t7-ccu/actions/workflows/build.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange.svg)](https://platformio.org)

**English** · [Deutsch](README.de.md)

**Read the data of a Yamaha Ténéré 700 – without the Y-Connect app.**
An M5Stack StickS3 logs in to the motorcycle's CCU over Bluetooth, decodes all available engine data and
the handlebar keys, and shows them on its display and on a web page.

![Web page with a simulated ride](docs/images/demo-en.gif)

*Demo mode of the web page (`?demo`) – simulated ride, no real data.*

## What is the CCU?

The *Communication Control Unit* is the Bluetooth module Yamaha builds into the Ténéré 700 (2025 on, DM20)
for the Y-Connect app. Inside the bike it sits next to the engine ECU and the TFT dashboard. To the outside it
speaks Bluetooth Low Energy. This project speaks the same protocol as the app.

![Overview: Ténéré 700 → Bluetooth → StickS3 → WiFi → phone/PC](docs/images/architecture-en.svg)

## Features

- **No phone, no cloud, no wiring:** the stick talks to the CCU like the app does
- **All engine data** at ~10 Hz: rpm, speed, gear, temperatures, throttle, load, ignition, injection,
  pressures (→ altitude), lambda, fuel trims, battery, odometer, fault codes, ECU info
- **Handlebar keys** up/down/left/right/OK (with the TFT on the music screen)
- **Display** with connection status, traffic indicators and three pages
- **Web page** in German and English, with a **JSON API** (e.g. for Home Assistant)
- **Setup in the browser:** WiFi, pairing with the motorcycle, settings – no passwords in the code
- **OTA updates** over WiFi
- the CCU core is a **PlatformIO library** you can use in your own projects

The stick's display – system, motorcycle, handlebar keys (captured from the device via `/api/screen`, motorcycle data simulated):

![Display pages](docs/images/display-en.png)

Settings and pairing in the browser:

![Settings](docs/images/settings-en.png)

## Hardware

- [M5Stack StickS3](https://docs.m5stack.com/en/core/StickS3) (ESP32-S3, 8 MB flash, 8 MB PSRAM, display, battery)
- Yamaha Ténéré 700 from 2025 on (DM20) with TFT and CCU
- power: USB-C (12 V → 5 V socket on the bike, or a USB charger in the garage)

## Quick start

```bash
git clone https://github.com/buchse9/t7-ccu.git && cd t7-ccu
python3 -m venv .venv && .venv/bin/pip install platformio
.venv/bin/pio run -e stick -t upload      # stick in download mode: hold power 2 s until the LED blinks
```

1. Join the WiFi **`t7-ccu-setup`** (password on the display), open **http://192.168.4.1**, enter your WiFi.
2. Open **http://t7-ccu.local**, *Settings* → *Pair motorcycle*: ignition on → *Search* → select `YCCU_…`
   → enter the passkey → *Pair*.
3. Select the music screen on the TFT for the handlebar keys.

Details: [Getting started](docs/en/getting-started.md) · [Usage](docs/en/usage.md) · [Protocol](docs/en/protocol.md)

## Use the CCU library in your own project

```ini
; platformio.ini
lib_deps = https://github.com/buchse9/t7-ccu.git
```

```cpp
#include <BLEDevice.h>
#include "t7ccu.h"

void setup() {
  BLEDevice::init("my-device");
  ccuBegin(CcuConfig("aa:bb:cc:dd:ee:ff", "<14-char id>", "<passkey>"));
  ccuPairWindow(120);  // first time only, ignition on
}

void loop() {
  ccuLoop();
  if (veh.fresh()) Serial.printf("%u rpm, %d °C\n", veh.rpm, veh.coolantC);
}
```

## Project layout

```
lib/t7ccu/    CCU library: BLE connection, login, pairing, ICE2 decoder (vehicle.h = all fields)
src/          firmware for the StickS3: display, web page + API, WiFi/OTA, settings
docs/         getting started, usage and protocol – English (en/) and German (de/)
```

## Disclaimer

Private hobby project, not affiliated with Yamaha. The protocol was analysed on the author's own motorcycle
for interoperability. The stick only sends the messages the Y-Connect app sends (login, heartbeat, media and
navigation idle data) and does not change any vehicle settings. Use at your own risk.

## License

[MIT](LICENSE)
