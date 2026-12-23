# Bedienung

## Display

Hochkant. Oben drei Statuszeilen, rechts jeweils ein **Verkehrspunkt** (grün, solange Daten fließen):

| Zeile | grün | gelb | grau |
|---|---|---|---|
| Motorrad (Bluetooth zur CCU) | angemeldet | verbindet / Kopplung / kein Motorrad (nicht eingerichtet) | sucht (Zündung aus) |
| TFT | Musikbildschirm – Lenkertasten verfügbar | andere TFT-Ansicht | keine Daten |
| WLAN | verbunden (Netzname) | Setup-Hotspot | getrennt |

Der Streifen unter der Kopfzeile zeigt den Gesamtzustand: blau = sucht, gelb = verbindet, grün = angemeldet.

Seiten (Taste A):

- **System** – Akku, WLAN, Signal, IP, Gerätepasswort, freier RAM, Firmware-Version
- **Motorrad** – Drehzahl, Tempo/Gang, Kühlwasser, Ansaugluft, Batterie, Gas, Kilometerstand (grau = letzter
  Wert bei Zündung aus; ein Fehlercode ersetzt die Gas-Zeile)
- **Lenkertasten** – TFT-Ansicht und die fünf Tasten mit Zähler; die gedrückte Taste leuchtet grün

| Taste | kurz | lang |
|---|---|---|
| A (vorne) | nächste Seite | vorige Seite |
| B (Seite) | Markierung im Ereignis-Log (um eine Stelle der Fahrt später wiederzufinden) | – |
| Power (Seite) | Reset / an (Hardware) | 2 s: Download-Modus · doppelt: aus |

Das Display geht nach 60 s ohne Tastendruck aus; **A oder B** schaltet es wieder ein (dieser Druck löst sonst
nichts aus). Während der Einrichtung und beim Koppeln bleibt es an.

## Webseite

**http://t7-ccu.local** (oder die IP vom Display). Alles aktualisiert sich jede Sekunde.

- drei Verbindungskacheln wie auf dem Display
- Kacheln **Fahrt, Motor, Lenkertasten, Gas & Luft, Gemisch, Steuergerät, Schalter, System**
- **Einstellungen** (mit Gerätepasswort): Motorrad koppeln/vergessen, Sprache, Verbindung an/aus,
  Handy-Emulation, Helligkeit, Display-Abschaltung, Drehung, Zeitzone, WLAN, Gerätepasswort, Neustart, Ereignis-Log
- Sprache **DE / EN** oben rechts
- **`?demo`** zeigt eine simulierte Fahrt ohne Gerät, z. B. zum Ausprobieren

## JSON-API

| Aufruf | Passwort | Inhalt |
|---|---|---|
| `GET /api/status` | – | alle Daten (Verbindungen, Fahrzeug, Tasten, System) |
| `GET /api/log` | – | letzte 40 Ereignisse |
| `GET /api/scan` | ✓ | bei der Suche gefundene CCUs |
| `POST /api/pair` | ✓ | `{}` öffnet das Kopplungsfenster (Suche); `{"addr","name","passkey"}` speichert das Motorrad |
| `POST /api/pair/stop`, `POST /api/forget` | ✓ | Fenster schließen / Motorrad samt Kopplung vergessen |
| `POST /api/settings` | ✓ | `lang`, `ccu_enabled`, `phone`, `brightness`, `display_off`, `rotation`, `tz` (POSIX-Zeitzone) |
| `POST /api/wifi`, `POST /api/password`, `POST /api/reboot` | ✓ | WLAN, Gerätepasswort, Neustart |
| `GET /api/screen?page=0..2&anon=1&demo=1` | ✓ | Display als BMP; `anon` = Platzhalter für WLAN, IP und Passwort, `demo` = simulierte Motorraddaten |

Passwort = Header `X-Password: <Gerätepasswort>`.

> **Hinweis:** `/api/status` und `/api/log` kann jeder im selben Netz ohne Passwort lesen, auch
> Fahrgestellnummer, CCU-ID und WLAN-Name. Siehe [SECURITY.md](../../SECURITY.md).

Beispiel für Home Assistant:

```yaml
rest:
  - resource: http://t7-ccu.local/api/status
    scan_interval: 10
    sensor:
      - name: T7 Kühlwasser
        value_template: "{{ value_json.veh.coolant }}"
        unit_of_measurement: "°C"
      - name: T7 Kilometerstand
        value_template: "{{ value_json.veh.km }}"
        unit_of_measurement: "km"
```

## USB-Konsole

115200 Baud. Befehle: `status`, `raw on` / `raw off` (jeder CCU-Rahmen als Hex).

## Fehlersuche

| Anzeichen | Ursache / Abhilfe |
|---|---|
| Motorrad-Zeile bleibt bei „sucht“ | Zündung aus, oder Y-Connect hat die CCU (Bluetooth am Handy aus) |
| Ereignis-Log: `pairing request refused (pairing window closed)` | der Stick ist mit dieser CCU nicht gekoppelt → *Motorrad koppeln* |
| TFT-Zeile gelb, keine Tasten | am TFT den Musikbildschirm wählen; die Handy-Emulation muss an sein |
| Webseite in der Garage zäh | schwaches WLAN; Bluetooth ist davon nicht betroffen |
| LED blinkt grün, Display dunkel nach dem Flashen | noch im Download-Modus → einmal ganz ausschalten |
