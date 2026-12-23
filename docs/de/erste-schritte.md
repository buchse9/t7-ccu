# Erste Schritte

## 1. Was du brauchst

- M5Stack **StickS3** und ein USB-C-Datenkabel
- einen Rechner mit Python 3 (für PlatformIO)
- eine Yamaha **Ténéré 700** ab 2025 (Typ DM20, mit TFT und CCU)
- den **Passkey** der CCU für die Erstkopplung (6 Ziffern, siehe unten)

## 2. Bauen und flashen

```bash
git clone https://github.com/buchse9/t7-ccu.git && cd t7-ccu
python3 -m venv .venv && .venv/bin/pip install platformio
.venv/bin/pio run -e stick -t upload
```

Für den ersten Flash muss der Stick im **Download-Modus** sein:

1. per USB-C anstecken,
2. die **Power-Taste** (Seite) etwa 2 s halten, bis die grüne LED **blinkt**, loslassen.

Nach dem Flashen hält der Power-Chip den Download-Modus fest: den Stick einmal ganz ausschalten
(USB ab, Power doppelt drücken), dann wieder anstecken bzw. Power einmal kurz drücken.

## 3. WLAN einrichten

Beim ersten Start öffnet der Stick den Hotspot **`t7-ccu-setup`**. Das Passwort steht auf dem Display
(das ist das **Gerätepasswort**, du brauchst es später wieder).

1. Mit Handy oder Rechner ins WLAN `t7-ccu-setup`.
2. **http://192.168.4.1** öffnen (meist öffnet sich die Seite von selbst).
3. *Einstellungen* → Gerätepasswort eintragen → *WLAN* → dein Netz → *Speichern und neu starten*.

Der Stick verbindet sich jetzt mit deinem WLAN. Seine Adresse steht auf dem Display (Seite *System*), meist
geht auch **http://t7-ccu.local**. Den Hotspot bekommst du später zurück, indem du beim Einschalten
Taste A 3 s hältst.

## 4. Motorrad koppeln

1. Zündung **an** (nur dann ist die CCU sichtbar), Motorrad in der Nähe des Sticks.
2. Webseite → *Einstellungen* → Gerätepasswort → *Motorrad koppeln* → **Suchen**.
3. Dein Motorrad erscheint als `YCCU_…`. Auswählen, **Passkey** eintragen, **Koppeln**.
4. Das Kopplungsfenster bleibt 120 s offen, das Display zählt herunter. Nach *Gekoppelt ✓* meldet sich der
   Stick an und die Daten laufen.

Ab jetzt verbindet sich der Stick bei jedem Zündung-an von selbst.

**Der Passkey:** Die CCU erwartet ihn bei der Erstkopplung in der Anmeldenachricht. Es ist der 6-stellige
Code deiner CCU, den die Y-Connect-App verwendet. Wenn du schon einmal mit Y-Connect gekoppelt hast, steht er
im Log der App (`adb logcat`, Zeile „Connecting to … key: …“). Nach der ersten erfolgreichen Kopplung wird
er nicht mehr gebraucht.

> Mit der CCU kann immer nur eine App verbunden sein. Läuft Y-Connect auf einem Handy mit Bluetooth, schnappt
> es sich die CCU. Schalte in den Einstellungen *Verbindung zum Motorrad* aus, solange du Y-Connect nutzt.

## 5. Lenkertasten

Am TFT den **Musikbildschirm** wählen. Nur dort gibt das TFT die Tasten heraus. Der Stick schaltet diesen
Bildschirm frei, indem er wie die App Mediendaten sendet („Handy-Emulation“, ab Werk an).

## 6. Updates per WLAN

```bash
T7CCU_PASSWORD=<Gerätepasswort> .venv/bin/pio run -e stick-ota -t upload
```

Falls `t7-ccu.local` nicht auflöst: `--upload-port <ip>` anhängen.
