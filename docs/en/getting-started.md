# Getting started

## 1. What you need

- M5Stack **StickS3** and a USB-C data cable
- a computer with Python 3 (for PlatformIO)
- a Yamaha **Ténéré 700** from 2025 on (type DM20, with TFT and CCU)
- the CCU **passkey** for the first pairing (6 digits, see below)

## 2. Build and flash

```bash
git clone https://github.com/buchse9/t7-ccu.git && cd t7-ccu
python3 -m venv .venv && .venv/bin/pip install platformio
.venv/bin/pio run -e stick -t upload
```

The stick has to be in **download mode** for the first flash:

1. plug it in via USB-C,
2. hold the **power button** (side) for about 2 s until the green LED **blinks**, release.

After flashing, the power chip keeps the download mode: switch the stick off completely once
(unplug USB, double-click power), then plug it in again or press power once.

## 3. Set up WiFi

On first start the stick opens the hotspot **`t7-ccu-setup`**. The display shows its password (this is the
**device password**, you will need it again).

1. Join `t7-ccu-setup` with your phone or computer.
2. Open **http://192.168.4.1** (a captive portal usually opens by itself).
3. *Settings* → enter the device password → *WiFi* → your network → *Save and restart*.

The stick now joins your WiFi. Its address is on the display (page *System*) and usually also
**http://t7-ccu.local**. To get the hotspot back later: hold button A for 3 s while switching on.

## 4. Pair the motorcycle

1. Ignition **on** (the CCU only advertises then), motorcycle near the stick.
2. Web page → *Settings* → device password → *Pair motorcycle* → **Search**.
3. Your motorcycle appears as `YCCU_…`. Select it, enter the **passkey**, click **Pair**.
4. The pairing window stays open for 120 s; the display shows a countdown. After *Paired ✓* the
   stick logs in and the data starts flowing.

From now on the stick connects by itself whenever the ignition is on.

**The passkey:** the CCU expects it in the login message on the first pairing. It is the 6-digit code of
your CCU used by the Y-Connect app. If you paired with Y-Connect before, it shows up in the app's log
(`adb logcat`, line "Connecting to … key: …"). After the first successful pairing it is no longer needed.

> Only one app can be connected to the CCU. If Y-Connect is running on a phone with Bluetooth on, it takes
> the CCU. Switch off *Connection to the motorcycle* in the settings while you use Y-Connect.

## 5. Handlebar keys

Select the **music screen** on the TFT. Only there does the TFT report the keys. The stick unlocks this screen
by sending media data like the app ("phone emulation", on by default).

## 6. Updates over WiFi

```bash
T7CCU_PASSWORD=<device password> .venv/bin/pio run -e stick-ota -t upload
```

If `t7-ccu.local` does not resolve: add `--upload-port <ip>`.
