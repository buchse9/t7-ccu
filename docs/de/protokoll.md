# CCU-Protokoll (ICE2) der Yamaha Ténéré 700 (DM20)

Beschreibung des Protokolls, wie dieses Projekt es für die Interoperabilität verwendet, getestet mit dem ESP32
an einer Ténéré 700 von 2025. Byte-Offsets zählen ab 0, Byte 0 ist die Nachrichten-ID.

## Verbindung

| | |
|---|---|
| Werbung | nur der Name `YCCU_<14-stellige ID>`, zufällige statische Adresse, nur bei Zündung an |
| Dienst | Nordic UART `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` |
| RX (App → CCU) | `6E400002-…`, write |
| TX (CCU → App) | `6E400003-…`, notify |
| Sicherheit | die CCU fordert direkt nach dem Verbinden eine Kopplung an; **Just Works** reicht (`enc=1 auth=0 bonded=1`). Die Kopplung wird gespeichert, spätere Verbindungen verschlüsseln ohne Nachfrage. |
| MTU | 160 genügt (0x6C ist 143 Byte lang); 247 wird angenommen |

Es gibt keine Verschlüsselung auf App-Ebene. Schutz bieten nur die BLE-Kopplung und die Anmeldung 0xAA.
Ohne Anmeldung trennt die CCU nach ~22 s.

## Rahmenformat

```
[Start][Anzahl] { [ID hi][ID lo][Len][Daten …] } × Anzahl  [Zähler][Prüfsumme]
Prüfsumme = 256 − (Summe aller vorherigen Bytes & 0xFF)
```

`Start` ist die Nachrichten-ID, jeder `{…}`-Block ein *Local* (eine Feldgruppe).

## Anmeldung

1. verbinden → die CCU fordert eine Kopplung an (Just Works) → verschlüsselt
2. TX abonnieren (CCCD)
3. **0xAA** schreiben (Local 0x7F00, 53 Byte):

   | Feld | Länge | Inhalt |
   |---|---:|---|
   | CCU-ID | 14 ASCII | aus dem Namen `YCCU_<ID>` |
   | Passkey | 6 ASCII | 6-stelliger Code, nur für die Erstkopplung von Bedeutung |
   | Phone-UUID | 32 ASCII | zufällig, bei jeder Anmeldung neu |
   | Kopplungs-Flag | 1 | 1 = Erstkopplung, 0 = Wiederverbindung (1 funktioniert immer) |

4. die CCU antwortet `5a 01 7f 01 01 01 00 23` (Anmeldung angenommen)
5. danach einmal **0x6A** (Fahrzeug-/ECU-Kennungen), 32 × **0x59** (Statistik), dann der Datenstrom **0x6B** (~10 Hz) und **0x6C** (~5 Hz)
6. die App hält die Verbindung mit dem Herzschlag **0xA6** alle 1,1 s: `a6 01 05 8b 02 08 00 <Zähler> <Prüfsumme>`

## Nachrichten

| ID | Richtung | Länge | Takt | Inhalt |
|---|---|---:|---|---|
| 0xAA | App → CCU | 61 | einmal | Anmeldung |
| 0xA6 | App → CCU | 9 | 1,1 s | Herzschlag |
| 0x62 | App → CCU | | 1 s | Medien (Uhrzeit, Handy-Akku, Interpret/Album/Titel) – schaltet den Musikbildschirm am TFT frei |
| 0x60 | App → CCU | | 60 s | Navigation („keine Route“) – schaltet den Navi-Bildschirm frei |
| 0x61 | App → CCU | 172 | | Telefon/Benachrichtigungen (nicht genutzt) |
| 0x5A | CCU → App | 8 | einmal | Anmeldung angenommen |
| 0x6A | CCU → App | 74 | einmal | Fahrgestellnummer, ECU-Kennungen, Zähler |
| 0x59 | CCU → App | 77 | 32 × einmal | Statistik (Locals 0xFF60–0xFF7F, noch nicht entschlüsselt) |
| 0x6B | CCU → App | 59 | ~10 Hz | Motordaten, Kilometerstand, Medienbefehle der Tasten |
| 0x6C | CCU → App | 143 | ~5 Hz | 24 Status-Locals, die meisten 0xFE (bei der T700 nicht vorhanden) |

## 0x6B – Local 0x0001 (ECU, 33 Byte, Daten ab Rahmen-Offset 5)

| Offset | Feld | Skalierung |
|---:|---|---|
| 5–6 | Drehzahl | U/min (uint16 BE) |
| 7 | Geschwindigkeit | km/h |
| 8 | Einspritzzeit | × 0,5 ms |
| 9 | Zündzeitpunkt | − 30 ° |
| 10 | Leerlaufsteller | × 0,5 % |
| 11 | Batteriespannung | × 18,75 / 256 V (0 bei Motor aus) |
| 12 | Drosselklappensensor | × 5 / 256 V |
| 13 | Drosselklappe relativ | × 125 / 256 % |
| 14 | Gasgriffsensor | × 5 / 256 V |
| 15 | Gasgriff relativ | × 125 / 256 % |
| 16 / 17 | Lambdasonde Bank 1 / 2 | × 5 / 256 V |
| 18 | Kipp-/Öldrucksensor | × 5 / 256 V |
| 19 | Kühlmitteltemperatur | − 30 °C |
| 20 | Ansauglufttemperatur | − 30 °C |
| 21 / 22 | Saugrohrdruck 1 / 2 | × 127 / 256 kPa |
| 23 | Luftdruck | × 127 / 256 kPa |
| 24 | Gang | − 128 (0 = Leerlauf) |
| 25 | Fahrmodus | − 128 |
| 26 | Schalter-Bits | Bit 0 Hydraulik, 1 Gas, 2 Parken, 3 Override, 4 Bremse, 5 Schaltschalter (die T700 meldete die Bremse im Test nicht) |
| 27 | Lambda-Regelung | (x − 50) × 100 / 256 % |
| 28 | Anzahl Fehler (FI) | |
| 29–30 | Fehlercode (FI) | |
| 31 | Kraftstoffsystem-Status | |
| 32 | Motorlast | × 100 / 255 % |
| 33 | Sekundärluft | |
| 34–37 | Gemischkorrektur kurz/lang Bank 1/2 | 128 = 0 %, (x − 128) × 100 / 128 % |

Danach Local **0x0048** = Kilometerstand der ECU (uint32, × 0,1 km; kann vom TFT abweichen) und die
Medienbefehle **0x011D** (Lautstärke), **0x0117** (Titel), **0x0119** (Telefon), 0xFF = nichts.

## 0x6C – Lenkertasten (Local 0x02A3)

Das TFT meldet die Tasten nur im **Musikbildschirm**, und der ist nur wählbar, solange die App 0x62 und 0x60
sendet („Handy-Emulation“).

| Taste | 0x6C L02A3 Byte 0 | 0x6B Medienbefehl |
|---|---|---|
| hoch | 0x80 | L011D = 05 (lauter) |
| runter | 0x40 | L011D = 06 (leiser) |
| links | 0x20 | L0117 = 01 (nächster) |
| rechts | 0x10 | L0117 = 02 (vorheriger) |
| OK | 0x08 | L0117 = 03 (Play/Pause) |

Bit 0x04 ist die eigene Anzeige-Taste des TFT. Byte 1: 0x08 normal, **0x18 = Musikbildschirm aktiv**.
Das Tastenbit kommt mit 5 Hz und verpasst kurze Drücke; der Medienbefehl mit 10 Hz fängt sie auf.

## 0x6A – einmal nach der Anmeldung

| Local | Inhalt |
|---|---|
| F190 | Fahrgestellnummer (17 ASCII) |
| F194 | ECU-Softwarenummer |
| F197 | Modellcode (z. B. „D081“) |
| F1A1 | ECU-Betriebszeit in Sekunden (uint32) |
| F1A2 | Zündzyklen (uint16) |
| F421 / F44D | km / Zeit seit der Fehlerlampe |
| F701 / F702 | × 0,01, Bedeutung unklar (einmal 23,65 gesehen, sonst 0) |

## Nicht im Protokoll

Tankinhalt, Tageskilometer, Öltemperatur, Reifendruck und die Bremse werden nicht übertragen.

## Handy-Emulation (0x62 / 0x60)

0x62 enthält: 058A Datum/Uhrzeit + Handy-Akku, 058B Benachrichtigungs-Flags, 059A/059B/059C Interpret/Album/Titel
(je 30 Byte UTF-16BE), 059D/059E Zustands-Flags. 0x60 „keine Route“: 0592 Zustand 0, 0593–0598 leer.
