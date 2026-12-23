# CCU protocol (ICE2) of the Yamaha Ténéré 700 (DM20)

Description of the protocol as this project uses it for interoperability, tested with the ESP32 on a
2025 Ténéré 700. Byte offsets start at 0; byte 0 is the message id.

## Link

| | |
|---|---|
| Advertising | name `YCCU_<14-char id>` only, random static address, only while the ignition is on |
| Service | Nordic UART `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` |
| RX (app → CCU) | `6E400002-…`, write |
| TX (CCU → app) | `6E400003-…`, notify |
| Security | the CCU sends a security request right after connecting; **Just Works** bonding is enough (`enc=1 auth=0 bonded=1`). The bond is stored; later connections encrypt without asking. |
| MTU | 160 is enough (0x6C is 143 bytes); 247 is accepted |

There is no application-level encryption. Protection is only the BLE bond plus the login message 0xAA.
Without a login the CCU disconnects after ~22 s.

## Frame format

```
[start][count] { [id hi][id lo][len][data …] } × count  [counter][checksum]
checksum = 256 − (sum of all previous bytes & 0xFF)
```

`start` is the message id, each `{…}` block is a *local* (a field group).

## Login sequence

1. connect → the CCU requests a bond (Just Works) → encrypted
2. subscribe to TX (CCCD)
3. write **0xAA** (local 0x7F00, 53 bytes):

   | field | length | content |
   |---|---:|---|
   | CCU id | 14 ASCII | from the name `YCCU_<id>` |
   | passkey | 6 ASCII | 6-digit code; only relevant for the first pairing |
   | phone UUID | 32 ASCII | random, new for every login |
   | pairing flag | 1 | 1 = first pairing, 0 = reconnect (1 works always) |

4. the CCU answers `5a 01 7f 01 01 01 00 23` (login accepted)
5. then once **0x6A** (vehicle/ECU ids), 32 × **0x59** (statistics), then the stream **0x6B** (~10 Hz) and **0x6C** (~5 Hz)
6. the app keeps the link alive with the heartbeat **0xA6** every 1.1 s: `a6 01 05 8b 02 08 00 <counter> <cs>`

## Messages

| id | direction | length | rate | content |
|---|---|---:|---|---|
| 0xAA | app → CCU | 61 | once | login |
| 0xA6 | app → CCU | 9 | 1.1 s | heartbeat |
| 0x62 | app → CCU | | 1 s | media (clock, phone battery, artist/album/title) – unlocks the TFT music screen |
| 0x60 | app → CCU | | 60 s | navigation ("no route") – unlocks the navi screen |
| 0x61 | app → CCU | 172 | | phone/notifications (not used) |
| 0x5A | CCU → app | 8 | once | login accepted |
| 0x6A | CCU → app | 74 | once | VIN, ECU ids, counters |
| 0x59 | CCU → app | 77 | 32 × once | statistics (locals 0xFF60–0xFF7F, not decoded yet) |
| 0x6B | CCU → app | 59 | ~10 Hz | engine data, odometer, media key commands |
| 0x6C | CCU → app | 143 | ~5 Hz | 24 status locals, most of them 0xFE (not available on the T700) |

## 0x6B – local 0x0001 (ECU, 33 bytes, data starts at frame offset 5)

| offset | field | scaling |
|---:|---|---|
| 5–6 | engine speed | rpm (uint16 BE) |
| 7 | vehicle speed | km/h |
| 8 | injection time | × 0.5 ms |
| 9 | ignition timing | − 30 ° |
| 10 | idle speed control | × 0.5 % |
| 11 | battery voltage | × 18.75 / 256 V (0 with engine off) |
| 12 | throttle position sensor | × 5 / 256 V |
| 13 | throttle valve, relative | × 125 / 256 % |
| 14 | accelerator (grip) sensor | × 5 / 256 V |
| 15 | grip, relative | × 125 / 256 % |
| 16 / 17 | lambda sensor bank 1 / 2 | × 5 / 256 V |
| 18 | tilt / oil pressure sensor | × 5 / 256 V |
| 19 | coolant temperature | − 30 °C |
| 20 | intake air temperature | − 30 °C |
| 21 / 22 | manifold pressure 1 / 2 | × 127 / 256 kPa |
| 23 | barometric pressure | × 127 / 256 kPa |
| 24 | gear | − 128 (0 = neutral) |
| 25 | riding mode | − 128 |
| 26 | switch bits | bit 0 hydraulic, 1 throttle, 2 parking, 3 override, 4 brake, 5 shift switch (the T700 did not report the brake in tests) |
| 27 | lambda control | (x − 50) × 100 / 256 % |
| 28 | number of faults (FI) | |
| 29–30 | fault code (FI) | |
| 31 | fuel system status | |
| 32 | engine load | × 100 / 255 % |
| 33 | secondary air | |
| 34–37 | fuel trim short/long bank 1/2 | 128 = 0 %, (x − 128) × 100 / 128 % |

Followed by local **0x0048** = odometer of the ECU (uint32, × 0.1 km; may differ from the TFT) and the
media commands **0x011D** (volume), **0x0117** (track), **0x0119** (phone), 0xFF = none.

## 0x6C – handlebar keys (local 0x02A3)

The TFT reports the keys only while it shows the **music screen**, and that screen is only selectable while
the app sends 0x62 and 0x60 ("phone emulation").

| key | 0x6C L02A3 byte 0 | 0x6B media command |
|---|---|---|
| up | 0x80 | L011D = 05 (volume up) |
| down | 0x40 | L011D = 06 (volume down) |
| left | 0x20 | L0117 = 01 (next) |
| right | 0x10 | L0117 = 02 (previous) |
| OK | 0x08 | L0117 = 03 (play/pause) |

Bit 0x04 is the TFT's own display key. Byte 1: 0x08 normal, **0x18 = music screen active**.
The key bit comes at 5 Hz and can miss short presses; the media command at 10 Hz catches them.

## 0x6A – once after login

| local | content |
|---|---|
| F190 | VIN (17 ASCII) |
| F194 | ECU software number |
| F197 | model code (e.g. "D081") |
| F1A1 | ECU operating time in seconds (uint32) |
| F1A2 | ignition cycles (uint16) |
| F421 / F44D | km / time since the fault lamp |
| F701 / F702 | × 0.01, meaning unclear (observed 23.65 once, 0 otherwise) |

## Not in the protocol

Fuel level, trip meters, oil temperature, tyre pressure and the brake are not transmitted.

## Phone emulation (0x62 / 0x60)

0x62 contains: 058A date/time + phone battery, 058B notification flags, 059A/059B/059C artist/album/title
(30 bytes UTF-16BE each), 059D/059E state flags. 0x60 "no route": 0592 state 0, 0593–0598 empty.
