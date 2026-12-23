# Usage

## Display

Portrait. Three status rows at the top, each with a **traffic dot** on the right (green while data flows):

| row | green | yellow | grey |
|---|---|---|---|
| motorcycle (Bluetooth to the CCU) | logged in | connecting / pairing / not set up | searching (ignition off) |
| TFT | music screen – handlebar keys available | other TFT screen | no data |
| WiFi | connected (network name) | setup hotspot | disconnected |

The stripe below the header shows the overall state: blue = searching, yellow = connecting, green = logged in.

Pages (button A):

- **System** – battery, WiFi, signal, IP, device password, free RAM, firmware version
- **Motorcycle** – rpm, speed/gear, coolant, intake air, battery, throttle, odometer (grey = last value with
  the ignition off; a fault code replaces the throttle line)
- **Keys** – TFT screen and the five keys with a press counter; the pressed key lights up green

| button | short | long |
|---|---|---|
| A (front) | next page | previous page |
| B (side) | mark in the event log (to find a moment of the ride later) | – |
| power (side) | reset / on (hardware) | 2 s: download mode · double: off |

The display switches off after 60 s without a button press; **A or B** wakes it (that press does nothing
else). During setup and while pairing it stays on.

## Web page

**http://t7-ccu.local** (or the IP from the display). Everything updates every second.

- three connection tiles, like the display
- tiles **Ride, Engine, Handlebar keys, Throttle & air, Mixture, ECU, Switches, System**
- **Settings** (device password required): pair/forget the motorcycle, language, connection on/off,
  phone emulation, brightness, display timeout, rotation, time zone, WiFi, device password, restart, event log
- language **DE / EN** at the top right
- **`?demo`** shows a simulated ride without a device, e.g. to try the page

## JSON API

| request | auth | content |
|---|---|---|
| `GET /api/status` | – | all data (connections, vehicle, keys, system) |
| `GET /api/log` | – | last 40 events |
| `GET /api/scan` | ✓ | CCUs seen during the search |
| `POST /api/pair` | ✓ | `{}` opens the pairing window (search); `{"addr","name","passkey"}` saves the motorcycle |
| `POST /api/pair/stop`, `POST /api/forget` | ✓ | close the window / forget the motorcycle and its bond |
| `POST /api/settings` | ✓ | `lang`, `ccu_enabled`, `phone`, `brightness`, `display_off`, `rotation`, `tz` (POSIX time zone) |
| `POST /api/wifi`, `POST /api/password`, `POST /api/reboot` | ✓ | WiFi, device password, restart |
| `GET /api/screen?page=0..2&anon=1&demo=1` | ✓ | the display as BMP; `anon` = placeholders for WiFi, IP and password, `demo` = simulated motorcycle data |

Auth = header `X-Password: <device password>`.

> **Note:** `/api/status` and `/api/log` can be read by anyone on the same network without a password, including
> the VIN, CCU id and WiFi name. See [SECURITY.md](../../SECURITY.md).

Example for Home Assistant:

```yaml
rest:
  - resource: http://t7-ccu.local/api/status
    scan_interval: 10
    sensor:
      - name: T7 coolant
        value_template: "{{ value_json.veh.coolant }}"
        unit_of_measurement: "°C"
      - name: T7 odometer
        value_template: "{{ value_json.veh.km }}"
        unit_of_measurement: "km"
```

## USB serial console

115200 baud. Commands: `status`, `raw on` / `raw off` (every CCU frame as hex).

## Troubleshooting

| symptom | cause / fix |
|---|---|
| motorcycle row stays "searching" | ignition off, or Y-Connect has the CCU (switch Bluetooth off on the phone) |
| event log: `pairing request refused (pairing window closed)` | the stick is not paired with this CCU → *Pair motorcycle* |
| TFT row yellow, no keys | select the music screen on the TFT; phone emulation must be on |
| web page slow in the garage | weak WiFi; Bluetooth is not affected |
| LED blinks green, display dark after flashing | still in download mode → switch off completely once |
