# Wort-Thermometer v2

Zeigt die **Außentemperatur in Worten** (−39 … +39 °C): 12 × 7 Buchstaben im 20-mm-Raster, Gehäuse ca.
249 × 149 × 28 mm. Ein **Außensender** (Nano + DS18B20) funkt die Temperatur per **433 MHz**. LEDs sind
[WS2812B-Snap-Panels](https://github.com/veitforabetterworld/ws2812b-snap-panel), aufgebaut wie die
[Wortuhr](https://github.com/veitforabetterworld/wordclock).

![Wort-Thermometer: ES HAT MINUS ACHTZEHN GRAD](bilder/wortthermometer.png)

*„ES HAT MINUS ACHTZEHN GRAD“. Farbe nach Temperatur: blau = kalt, weiß ≈ 15 °C, rot = warm.*

```sh
git clone --recurse-submodules https://github.com/veitforabetterworld/word-thermometer.git
```

## Teile

| Anzahl | Anzeige |
|---|---|
| 4 | Snap-Panel SMD (ab v2.1, 98,8 mm), bestellen siehe [Snap-Panel-README](https://github.com/veitforabetterworld/ws2812b-snap-panel) |
| 1 | Arduino Nano, ohne Stiftleisten |
| 1 | 433-MHz-Empfänger **RXB6** (besser als XY-MK-5V) + 17,3 cm Draht als Antenne |
| 1 | USB-C-Buchsenplatine (mit 5,1-kΩ-CC-Widerständen) + USB-C-Netzteil 5 V |
| je 1 | LDR, 10 kΩ, 330 Ω |
| 168 | M2-Kunststoffschrauben 2,2 × 6,5 mm (2 je Zelle) |

| Anzahl | Außensender |
|---|---|
| 1 | Arduino Nano + USB-Netzteil 5 V |
| 1 | DS18B20 wasserdicht (mit Kabel) + 4,7 kΩ |
| 1 | 433-MHz-Sender FS1000A + 17,3 cm Draht als Antenne |
| 4 | M3-Senkkopfschrauben + Einschmelzmuttern (oder Kunststoffschrauben 3 × 12) |

Filament: schwarz (Front, z. B. ASA), transparent (PC), PETG/PLA (Deckel), PETG/ASA (Außengehäuse), optional TPU 95A (Dichtung).

## 1. Drucken

STLs erzeugen (OpenSCAD ≥ 2025, Python):

```sh
python tools/kicad/pft.py stl     # front, front_klar, deckel, sender_unterteil, sender_deckel, sender_dichtung
```

Vorher nachmessen: Empfänger (`RX_PCB`, `RX_PARTS` in `gehaeuse/wordthermometer.scad`) und Sender (`FS1000A`
in `gehaeuse/aussensender.scad`).

- **Front** (Bett ≥ 250 mm, AMS): `front.stl` (schwarz) und `front_klar.stl` (transparent) zusammen laden,
  „als ein Objekt mit mehreren Teilen laden?“ → **Ja**, Filamente zuweisen. Sichtseite unten, Schichthöhe 0,2 mm.
- **Deckel:** Außenseite unten.
- **Außengehäuse:** Unterteil, Deckel, optional Dichtung aus TPU.

## 2. LED-Panels aufteilen und löten

84 LEDs = 2 ganze Panels + Teile aus zwei weiteren:

```
           Spalte 1-5      Spalte 6-10     11-12
Reihe 1-5  [Panel A]       [Panel B]       [2×5 aus Panel C]
Reihe 6-7  [2×5 aus D]     [2×5 aus D]     [2×2 aus C]
```

- Für Reihe 6–7 jeweils Panel-Reihe 2+3 oder 4+5 abbrechen (links-laufend über rechts-laufend), nicht drehen.
- **Zickzack:** Innerhalb eines Stücks am Reihenende die **Lötbrücke** mit dem Pfeil zur nächsten Reihe zuzinnen
  (oben oder unten, nur am Reihenende). Zwischen getrennten Stücken `DO` → `DI` mit kurzem Draht.
- Panels der alten Version (100 mm) an den Stoßkanten zwischen zwei Stücken je 0,6 mm abschleifen.

**Anzeige**

| Nano | |
|---|---|
| D6 → 330 Ω → `DI` Reihe 1, Spalte 1 | LED-Daten |
| D11 ← Empfänger `DATA` (VCC 5V, GND), Antenne 17,3 cm | 433 MHz |
| A0 ← LDR gegen GND, 10 kΩ nach 5V | Helligkeit |
| 5V / GND ← USB-C `VBUS` / `GND`, ebenso `5V` / `GND` jedes Panel-Stücks | Strom |

**Außensender**

| Nano | |
|---|---|
| D3 ↔ DS18B20 DQ (gelb), 4,7 kΩ nach 5V; rot 5V, schwarz GND | Temperatur |
| D12 → FS1000A `DATA` (VCC 5V, GND), Antenne 17,3 cm an `ANT` | 433 MHz |

## 3. Zusammenbau

**Anzeige**
1. Die Panels von hinten an die Schraubdome der Front schrauben (2 Schrauben je Zelle).
2. Nano, Empfänger und USB-C-Buchse in die Clips im Deckel drücken, Antennendraht im Deckel nach oben führen.
3. Deckel einklipsen. Aufhängen an einem Nagel in der Mitte oder an zweien links/rechts (Kopf ≤ 9 mm).

**Außensender**
1. Nano senkrecht einsetzen, USB-Buchse unten. Den USB-Stecker innen einstecken, das Kabel durch das Loch darunter
   nach außen führen (der Stecker passt nicht durch das 5,5-mm-Loch).
2. Deckel mit 4 × M3 verschrauben, optional mit TPU-Dichtung. Gehäuse an die Wand schrauben.
3. Den Fühler unten frei im Schatten hängen lassen, nicht im Gehäuse.

## 4. Firmware flashen

1. Arduino IDE, Board **Arduino Nano** (bei Klonen ggf. Prozessor „ATmega328P (Old Bootloader)“).
2. Bibliotheken: **Adafruit NeoPixel**, **VirtualWire**, **OneWire**, **DallasTemperature**, **FunkTelegramm**.
3. `firmware/WordThermometer/WordThermometer.ino` auf den Nano der Anzeige, `firmware/Aussensender/Aussensender.ino`
   auf den Nano im Außengehäuse. `SENSOR_ID` muss in beiden gleich sein (Standard `0x54`).
4. Der Sender schickt etwa jede Minute einen Wert. Der serielle Monitor der Anzeige (9600 Baud) zeigt Messungen
   und Empfangsstatistik, damit lässt sich der Standort der Antennen prüfen.

| Anzeige | Bedeutung |
|---|---|
| ES HAT … GRAD (farbig) | aktueller Wert |
| gedimmt, GRAD rot | letzter Wert älter als 15 min |
| ES HAT rot | seit über 60 min kein Wert (Sender aus / außer Reichweite) |
| ES HAT GRAD orange | Sender meldet Sensorfehler |
| ES HAT schwach blau | nach dem Einschalten, wartet auf den ersten Wert |
