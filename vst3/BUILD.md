# Phasenwerk³ selbst bauen

Der Quellordner enthält die verwendeten 22 Header aus Steinbergs pluginterfaces, die eigene VST3-Implementierung, die portable Engine und die native Windows-Grafik. JUCE, VSTGUI, WebView und das komplette Steinberg-SDK werden für den Build nicht benötigt.

## Windows x64

Verwendet wurde LLVM-MinGW 20250613 mit UCRT als Cross-Compiler. Für Windows verwende das entsprechende x86_64-Windows-Paket von https://github.com/mstorsjo/llvm-mingw/releases/tag/20250613 und füge dessen bin-Ordner zum PATH hinzu. Starte dann `build.cmd` im entpackten Projekt. Das Skript erzeugt den Ordner `Phasenwerk3.vst3` neben der CMD-Datei. Ein vorhandener Build wird überschrieben. Das Windows-Skript selbst wurde hier nicht ausgeführt.

## Cross-Build unter Linux

Mit LLVM-MinGW UCRT im PATH im Projektordner ausführen.

```sh
cd Source
mkdir -p ../Phasenwerk3.vst3/Contents/x86_64-win
x86_64-w64-mingw32-windres -i icon.rc -o icon.o
x86_64-w64-mingw32-g++ -static -shared -O3 -std=c++17 -Wno-c++11-narrowing -Wno-pragma-pack -I. -DNOMINMAX -DUNICODE -D_UNICODE plugin.cpp editor.cpp engine/sysex.cpp icon.o -lgdiplus -lcomdlg32 -lole32 -lgdi32 -luser32 -luuid -Wl,--no-insert-timestamp -s -o ../Phasenwerk3.vst3/Contents/x86_64-win/Phasenwerk3.vst3
```

## Kerntests unter Linux

Im Projektordner ausführen. Die Tests erzeugen MIDI-Ereignisse und prüfen auch die Wiederherstellung des Plugin-Zustands.

```sh
g++ -std=c++17 -ISource -O1 -fsanitize=undefined -fno-sanitize-recover=all Tests/check.cpp Source/engine/sysex.cpp -o check
./check
```

Für den externen Steinberg-Validator wird separat ein Modul ohne Windows-Fenster gebaut. Der Validator ist ein Entwicklungswerkzeug und wird nicht mitgeliefert.

```sh
mkdir -p test/Phasenwerk3.vst3/Contents/x86_64-linux
g++ -std=c++17 -O2 -fPIC -shared -fvisibility=hidden -ISource Source/plugin.cpp Source/engine/sysex.cpp -o test/Phasenwerk3.vst3/Contents/x86_64-linux/Phasenwerk3.so
validator "$PWD/test/Phasenwerk3.vst3"
```

## Dateiaufteilung

- `Source/plugin.cpp` enthält Factory, Controller, Prozessorteil und Zustand.
- `Source/model.h` definiert die Parameter-IDs und die Verwaltung der Presets. Die Reihenfolge der IDs und die Klassen-ID in `Source/api.h` müssen für bestehende DAW-Projekte stabil bleiben.
- `Source/panel.h` beschreibt das Layout und die Mausbereiche. `Source/editor.cpp` enthält das Win32-Fenster, GDI+, die Dateidialoge und die Bedienung.
- `Source/engine` enthält die Synthese und den SysEx-Codec. `bonus.h` enthält die drei zusätzlichen Sounds als eingebettete Bytes. Die .syx-Quelldateien liegen in `Source/resources`. Änderungen an diesen Dateien müssen auch in `bonus.h` übernommen werden.
- `Source/icon.rc` bindet das Originalbild als Ressource in das Modul ein.
