<p align="center"><img src="docs/logo.jpg" alt="Phasenwerk³" width="320"></p>

# Phasenwerk³

Ein FM-Synthesizer mit sechs Operatoren und 32 Algorithmen, angelehnt an den DX7. Es gibt ihn in zwei Formen mit derselben Klangerzeugung:

| | **VST3-Plugin** | **ESP32-S3-Hardware** |
|---|---|---|
| Läuft auf | Windows 10/11 x64, in jeder VST3-DAW | ESP32-S3 SuperMini mit I²S-DAC oder -Verstärker |
| Bedienung | Oberfläche im Plugin | Webeditor im Browser über WLAN |
| MIDI | aus der DAW | DIN-MIDI-Eingang |
| Version | 1.0.0 | Studio 2.7 |
| Ordner | [`vst3/`](vst3/) | [`firmware/`](firmware/) |
| Download | [Release vst3-v1.0.0](../../releases/tag/vst3-v1.0.0) | [Release firmware-v2.7](../../releases/tag/firmware-v2.7) |

![Phasenwerk³ als VST3-Plugin](docs/vst3-oberflaeche.png)

- Sechs Operatoren, 32 Algorithmen, Feedback, LFO, Tonhöhenhüllkurve
- Bis zu 16 Stimmen, Chorus, Echo und Hall
- Liest DX7-SysEx: Einzelklänge (163 Byte) und 32er-Bänke (4104 Byte)
- 44 Werksklänge im Plugin, 41 auf dem Gerät, dazu eine Beispielbank

[Hörprobe](firmware/Demo/Phasenwerk3-DX7-Demo.wav)

## VST3-Plugin installieren

1. Unter [Releases](../../releases/tag/vst3-v1.0.0) `Phasenwerk3-VST3-Windows-x64.zip` laden und entpacken.
2. Den ganzen Ordner `Phasenwerk3.vst3` nach `C:\Program Files\Common Files\VST3` kopieren.
3. In der 64-Bit-DAW die Plugins neu einlesen und **Phasenwerk³** als Instrument laden.

Die ausführliche Anleitung steht in [vst3/README.md](vst3/README.md), der Bau in [vst3/BUILD.md](vst3/BUILD.md).

## ESP32-S3-Firmware

- **Update von Studio 2.2 oder neuer:** `Phasenwerk3-Studio-2.7.bin` aus dem [Release](../../releases/tag/firmware-v2.7) im Webeditor unter *Firmware über WLAN* installieren. Kurzanleitung in [firmware/UPDATE.txt](firmware/UPDATE.txt).
- **Leeres Board:** den Sketch [`firmware/Phasenwerk3/Phasenwerk3.ino`](firmware/Phasenwerk3/Phasenwerk3.ino) mit Arduino-ESP32 2.0.17 per USB aufspielen. Einstellungen unter „Selbst bauen“ in [firmware/README.md](firmware/README.md).

Verkabelung, Webeditor, MIDI-Belegung und Klangarchiv sind in [firmware/README.md](firmware/README.md) beschrieben, das SysEx-Format in [firmware/FORMAT.md](firmware/FORMAT.md).

> **Nur im eigenen Netz betreiben.** Das Kennwort des Setup-WLANs ist öffentlich, und Editor und Firmware-Update im Heimnetz haben keine Anmeldung. Keine Portweiterleitung zum Synth einrichten.

## Klangbänke

In [`presets/`](presets/) liegen acht zusätzliche Bänke mit je 32 Klängen im DX7-Format (4104 Byte). Im Plugin mit **Laden** öffnen, auf dem ESP32 im Webeditor unter *Speicher → Klangarchiv → SysEx importieren*.

| Bank | Klänge (Auswahl) |
|---|---|
| Claude FM Bank 1 | Soft EP, FM Bass, Big Brass, Strings, Drawbar, Bells, Marimba, Saw Lead … |
| Claude FM Percussion | Kicks, Snares, Rimshot, Clap, Hi-Hats … |
| Claude FM FX | Laser, Pew Pew, Siren, Alarm, UFO, Riser, Wind … |
| Würfel 1 BRUELL | Brüller, Knurr, Fauch, Growl, Wutanfall, Brummbär … |
| Würfel 2 SCHLEIM | Glibber, Blubb, Giftgrün, Säure, Tropfen, Schlonz … |
| Würfel 3 HOCHSPANNUNG | Tesla, Funkenflug, Kurzschluss, Brumm 50 Hz, Blitz, Starkstrom … |
| Würfel 4 GEBISS | Bissig, Klapperzahn, Milchzahn, Karies EP, Zahnarzt, Spieluhr … |
| Würfel 5 LILA NEBEL | Lila Nebel, Nebelbank, Geisterchor, Dunkelfeld, Dämmerung, Tiefsee … |

## Gehäuse

<img src="docs/hardware.webp" alt="Phasenwerk³ im Würfel-Gehäuse am MIDI-Keyboard" width="320" align="right">

In [`gehaeuse/`](gehaeuse/) liegt ein Würfel-Gehäuse zum 3D-Drucken:

- [`Box_Becher.stl`](gehaeuse/Box_Becher.stl): Unterteil, 109 × 109 × 66 mm
- [`Box_Front.stl`](gehaeuse/Box_Front.stl): Deckel mit Lautsprechergitter, 109 × 109 × 19 mm

> **Hinweis:** Das Gehäuse wurde mit KI erzeugt und passt nur so mittelmäßig. Eventuell muss man nacharbeiten oder es anpassen, bevor die Teile sauber sitzen.

<br clear="right">

## Stand der Tests

Beide Teile wurden am Rechner gebaut und geprüft: Klangerzeugung, MIDI, SysEx, Speicherlogik und beim Plugin die 47 Tests des Steinberg-Validators. Das Plugin wurde zusätzlich in einer Windows-DAW getestet, die Firmware Studio 2.7 auf echter ESP32-S3-Hardware.

## Aufbau

```
firmware/   Arduino-Sketch, Webeditor (index.html → embed.py → web.h), Tests, SysEx-Bänke
vst3/       Plugin-Quellcode, Win32-Oberfläche, Tests, Build-Skript
presets/    zusätzliche DX7-Klangbänke
gehaeuse/   STL-Dateien für das Gehäuse (KI-generiert, Passform nicht ideal)
docs/       Bilder für diese Seite
```

Der Klangkern (`dx7_tables.h`, `voice.h`, `routes.h`, `sysex.*`, `presets.h`, `collection.h`) ist in `firmware/Phasenwerk3/` und `vst3/Source/engine/` identisch. Nur `synth.h` ist für das Plugin angepasst.

## Lizenz und Entstehung

Phasenwerk³ ist freie Software unter der [GNU General Public License, Version 3](https://www.gnu.org/licenses/gpl-3.0.de.html). Jeder darf es kostenlos benutzen, weitergeben und verändern. Wer eine veränderte Fassung weitergibt, muss sie ebenfalls unter der GPLv3 und mit Quellcode weitergeben. Der vollständige Lizenztext steht in [LICENSE](LICENSE).

Teile der Klangerzeugung stammen aus Music Synthesizer for Android (Google) und den MSFA-Teilen von Dexed, beide unter der Apache License 2.0. Die Hinweise dazu stehen in [NOTICE.txt](NOTICE.txt). Es sind keine Yamaha-ROMs oder Werksbänke enthalten. Das Plugin nutzt Schnittstellen aus dem Steinberg VST 3 SDK (MIT-Lizenz). VST ist eine Marke der Steinberg Media Technologies GmbH; Phasenwerk³ ist kein Produkt von Steinberg. DX7 ist eine Marke der Yamaha Corporation.

Idee, Vorgaben und Tests kommen von Feine Flammen. Phasenwerk³ ist ein Hobbyprojekt ohne Gewähr.

[Impressum](https://feineflammen.de/impressum/) · [feineflammen.de](https://feineflammen.de)
