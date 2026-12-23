# t7-ccu

[![Build](https://github.com/buchse9/t7-ccu/actions/workflows/build.yml/badge.svg)](https://github.com/buchse9/t7-ccu/actions/workflows/build.yml)
[![Lizenz: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange.svg)](https://platformio.org)

[English](README.md) · **Deutsch**

**Die Daten einer Yamaha Ténéré 700 auslesen – ohne die Y-Connect-App.**
Ein M5Stack StickS3 meldet sich per Bluetooth bei der CCU des Motorrads an, dekodiert alle verfügbaren
Motordaten und die Lenkertasten und zeigt sie auf seinem Display und auf einer Webseite.

![Webseite mit simulierter Fahrt](docs/images/demo-de.gif)

*Demo-Modus der Webseite (`?demo`) – simulierte Fahrt, keine echten Daten.*

## Was ist die CCU?

Die *Communication Control Unit* ist das Bluetooth-Modul, das Yamaha in die Ténéré 700 (ab 2025, DM20) für die
Y-Connect-App einbaut. Im Motorrad hängt sie neben der Motor-ECU und dem TFT-Display, nach außen spricht sie
Bluetooth Low Energy. Dieses Projekt spricht dasselbe Protokoll wie die App.

![Aufbau: Ténéré 700 → Bluetooth → StickS3 → WLAN → Handy/PC](docs/images/architecture-de.svg)

## Funktionen

- **Kein Handy, keine Cloud, kein Eingriff in die Elektrik:** der Stick spricht mit der CCU wie die App
- **Alle Motordaten** mit ~10 Hz: Drehzahl, Tempo, Gang, Temperaturen, Gas, Last, Zündung, Einspritzung,
  Drücke (→ Höhe), Lambda, Gemischkorrektur, Batterie, Kilometerstand, Fehlercodes, ECU-Infos
- **Lenkertasten** hoch/runter/links/rechts/OK (mit dem TFT im Musikbildschirm)
- **Display** mit Verbindungsstatus, Verkehrsanzeigen und drei Seiten
- **Webseite** auf Deutsch und Englisch, mit **JSON-API** (z. B. für Home Assistant)
- **Einrichtung im Browser:** WLAN, Kopplung mit dem Motorrad, Einstellungen – keine Passwörter im Code
- **OTA-Updates** per WLAN
- der CCU-Kern ist eine **PlatformIO-Bibliothek** für eigene Projekte

Das Display des Sticks – System, Motorrad, Lenkertasten (Bilder vom Gerät über `/api/screen`, Motorraddaten simuliert):

![Display-Seiten](docs/images/display-de.png)

Einstellungen und Kopplung im Browser:

![Einstellungen](docs/images/settings-de.png)

## Hardware

- [M5Stack StickS3](https://docs.m5stack.com/en/core/StickS3) (ESP32-S3, 8 MB Flash, 8 MB PSRAM, Display, Akku)
- Yamaha Ténéré 700 ab 2025 (DM20) mit TFT und CCU
- Strom: USB-C (12 V → 5 V-Steckdose am Motorrad oder ein USB-Netzteil in der Garage)

## Schnellstart

```bash
git clone https://github.com/buchse9/t7-ccu.git && cd t7-ccu
python3 -m venv .venv && .venv/bin/pip install platformio
.venv/bin/pio run -e stick -t upload      # Stick im Download-Modus: Power 2 s halten, bis die LED blinkt
```

1. Ins WLAN **`t7-ccu-setup`** (Passwort steht auf dem Display), **http://192.168.4.1** öffnen, dein WLAN eintragen.
2. **http://t7-ccu.local** öffnen, *Einstellungen* → *Motorrad koppeln*: Zündung an → *Suchen* → `YCCU_…`
   wählen → Passkey eintragen → *Koppeln*.
3. Für die Lenkertasten am TFT den Musikbildschirm wählen.

Mehr: [Erste Schritte](docs/de/erste-schritte.md) · [Bedienung](docs/de/bedienung.md) · [Protokoll](docs/de/protokoll.md)

## Die CCU-Bibliothek in eigenen Projekten

```ini
; platformio.ini
lib_deps = https://github.com/buchse9/t7-ccu.git
```

```cpp
#include <BLEDevice.h>
#include "t7ccu.h"

void setup() {
  BLEDevice::init("mein-geraet");
  ccuBegin(CcuConfig("aa:bb:cc:dd:ee:ff", "<14-stellige ID>", "<Passkey>"));
  ccuPairWindow(120);  // nur beim ersten Mal, Zündung an
}

void loop() {
  ccuLoop();
  if (veh.fresh()) Serial.printf("%u U/min, %d °C\n", veh.rpm, veh.coolantC);
}
```

## Aufbau

```
lib/t7ccu/    CCU-Bibliothek: BLE-Verbindung, Anmeldung, Kopplung, ICE2-Dekoder (vehicle.h = alle Felder)
src/          Firmware für den StickS3: Display, Webseite + API, WLAN/OTA, Einstellungen
docs/         Erste Schritte, Bedienung und Protokoll – Englisch (en/) und Deutsch (de/)
```

## Hinweis

Privates Bastelprojekt, nicht von Yamaha. Das Protokoll wurde am eigenen Motorrad für die Interoperabilität
untersucht. Der Stick sendet nur die Nachrichten, die auch die Y-Connect-App sendet (Anmeldung, Herzschlag,
Medien- und Navi-Leerlaufdaten), und verändert keine Fahrzeugeinstellungen. Nutzung auf eigene Gefahr.

## Lizenz

[MIT](LICENSE)
