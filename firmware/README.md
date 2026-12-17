# Phasenwerk³ Studio 2.7

Für den ESP32-S3 SuperMini mit 4 MB Flash. Der Editor steuert die Klangerzeugung über WLAN. Audio läuft ausschließlich über I²S. Ohne gespeichertes Audioprofil startet das Gerät mit dem Profil MAX98357A, 44,1 kHz und 0 dB. Bei späteren Neustarts werden die gespeicherten Audioeinstellungen geladen.

## Neu in 2.7

Die Oberfläche, der WLAN-Name, die lokale Adresse und die Downloads tragen den neuen Namen. Die Klangerzeugung, die MIDI-Belegung und die gespeicherten Datenformate entsprechen Studio 2.6. Die bisherigen internen Kennungen in `compat.h` bleiben für Updates und vorhandene Daten erhalten. Eine Kurzanleitung für das Update steht in UPDATE.txt.

![Phasenwerk³ im Desktop-Browser mit simulierten Gerätedaten](Desktop.png)

## Klangerzeugung

Die Engine orientiert sich an MSFA und Dexed. Sie nutzt logarithmische Operatorpegel, überarbeitete FM-Tiefe, Anschlagdynamik, Tastaturskalierung, Detune und separate Tabellen für die Tonhöhenhüllkurve. Die Rückkopplung in Algorithmus 4 und 6 umfasst mehrere Operatoren. Die Reihenfolge der Programme und die MIDI-Belegung bleiben erhalten.

Im Unterordner Demo liegen drei einzelne SysEx-Klänge und eine Hörprobe vom Rechner. Night Keys beginnt bei 0 s, Soft Brass bei 4 s und Glass Rain bei 8 s. Der Pegel der Hörprobe wurde nachträglich einheitlich angehoben.

## Klangarchiv auf dem ESP

1. **Speicher → Archiv öffnen** oder in der Klangbibliothek **Klangarchiv** antippen. Beim ersten Öffnen richtet das Gerät sein Archiv ein. Das kann kurz dauern.
2. **SysEx importieren** öffnet die Dateiauswahl für eine oder mehrere DX7-Dateien. Die Firmware prüft die Daten vor dem Speichern. Auch mehrere direkt hintereinander enthaltene DX7-Dumps in einer Datei sind möglich. Bereits vorhandene Archivnamen werden beim Import übersprungen.
3. Über die Suche einen Einzelklang oder eine Bank finden. Beim Öffnen einer Bank erscheinen die 32 Klangnamen. Einen Klang antippen, um die Bank in den Arbeitsspeicher zu laden und sofort den gewünschten Platz zu wählen. B1 bis B32 und die bisherigen MIDI-Programmnummern 16 bis 47 beziehen sich auf die aktive Bank.
4. Über **Klang sichern** oder **Bank sichern** unter Speicher einen eigenen Archivnamen vergeben. Der Archivname darf bis zu 56 UTF-8-Byte umfassen und ist unabhängig vom eingebetteten DX7-Klangnamen. Erneutes Speichern unter demselben Namen erfordert eine Bestätigung.
5. Änderungen am aktiven Bankklang erst mit **In Bank übernehmen** in die RAM-Bank schreiben. Danach **Bank sichern** wählen. Das Original im Archiv bleibt bis zum bestätigten Überschreiben erhalten. **In RAM laden** und MIDI-Import bleiben zum Vorhören verfügbar.
6. **Export** lädt die betreffende SysEx-Datei herunter. **Löschen** entfernt nach Bestätigung nur den gewählten Archiveintrag. Wichtige Dateien zusätzlich auf dem Rechner sichern.

![Archiv im mobilen Browser mit simulierten Beispieldaten](Archiv.png)

Es gibt keine feste Zahl an Archivplätzen. Eine Bank im DX7-Format enthält 32 Klänge (4104 Byte), ein Einzelklang umfasst 163 Byte. Die freie Kapazität hängt von der Datenpartition und dem Platzbedarf des Dateisystems ab. Auch der temporäre Schreibvorgang braucht freien Platz. Während größerer Importe und Flash-Schreibvorgänge können Tonaussetzer auftreten.

Die acht Plätze U1 bis U8 dienen weiter als Schnellzugriff. Bestehende Favoriten, die WLAN-Daten und beide Audioprofile liegen getrennt vom Archiv. Das Archiv nutzt LittleFS in einem festen, versionsübergreifenden Unterordner auf der Datenpartition mit dem Namen spiffs. Eine leere Partition wird beim ersten Zugriff eingerichtet. Falls die Partition fehlt oder nicht leer ist und sich nicht als LittleFS einbinden lässt, meldet der Editor das Problem und formatiert sie nicht. Die Archivfunktionen sind im lokalen Netz wie der Editor ohne Passwort erreichbar.

## Audio umschalten

1. Im Editor auf **Amp** oder **DAC** neben der Abtastrate tippen. Alternativ das Reglersymbol neben WLAN öffnen.
2. Unter **Audio** das angeschlossene Modul und 44,1 oder 48 kHz wählen. Für einen direkten Vergleich den Pegelabgleich bei beiden Profilen auf 0 dB lassen.
3. **Übernehmen** antippen. Beim Wechsel werden die laufenden Noten und Effektausklänge ausgeblendet und beendet. Gehaltene Tasten danach neu anschlagen. Der gewählte Klang, Änderungen im Editor, die RAM-Bank und das WLAN bleiben beim Umschalten erhalten.
4. Der aktive Modus steht rechts neben **Audio**. Nach der Speicherbestätigung bleiben das Profil, die gemeinsame Abtastrate und der Pegelabgleich pro Modul auch nach dem Ausschalten erhalten. Der Master bleibt ein separater Regler.

![Audio im Webeditor](Audio.png)

Der Pegelabgleich wirkt digital vor dem Ausgangslimiter. Zur Wahl stehen −12, −6, 0, +6 und +12 dB. Vor einer Anhebung den Master absenken. Höhere Verstärkung kann den Limiter früher ansprechen lassen. Die mechanischen Lötbrücken und den GAIN-Pin kann die Software nicht ändern.

Beide Module verwenden dieselben drei I²S-Signale mit 16 Bit pro Kanal. Beide Kanäle enthalten denselben Ton. Bei parallelem Anschluss empfangen beide Module das Signal. Das Profil wählt den Pegelabgleich und die Anzeige. Eine automatische Erkennung oder getrennte Stummschaltung der Module ist mit diesem Anschluss nicht möglich. Vor Änderungen an der Verdrahtung die Versorgung trennen.

Der PCM5102A benötigt einen Line-Eingang am Verstärker oder an Aktivboxen. Für den Betrieb ohne MCLK muss SCK auf Masse liegen, FMT auf Low und XSMT auf High. Die Versorgung und Brücken am jeweiligen Modul prüfen. [TI-Datenblatt](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf)

Für den optionalen Oktavtest auf dem Rechner **Phasenwerk3-Autotest-44-48.py** starten. Im Studio vorher 08 SINUS, Effekte aus, Pegelabgleich 0 dB und Master 26 wählen. Der Test erkennt die aktive Rate. Während der kurzen Messung die Einstellungen unverändert lassen. Die Abbildungen zeigen den Editor mit simulierten Gerätedaten.

## 1. Installation

Die Datei **Phasenwerk3-Studio-2.7.bin** ist eine App für das Studio-Partitionslayout. Bitte ungespeicherte Klänge und die aktuelle RAM-Bank vor dem Update exportieren. Die eigenen Flash-Plätze und das gespeicherte Heimnetz bleiben erhalten.

### Ab Studio 2.2 direkt im Heimnetz

1. Handy oder PC mit dem gleichen lokalen Netz wie den Synth verbinden. Den aktuell installierten Editor über seine bisherige Adresse oder die IP des Synths öffnen.
2. Das Reglersymbol neben WLAN antippen. Unter **Firmware über WLAN** die neue Studio-BIN wählen und **Update installieren** bestätigen. Im Heimnetz ist keine BOOT-Freigabe erforderlich. Die Zugangsdaten des Heimnetzes lassen sich weiterhin nur über das Setup-WLAN ändern.
3. Das Gerät am Strom lassen. Der Synth startet nach der Prüfung neu. Nach dem ersten Wechsel auf 2.7 den Editor direkt unter [phasenwerk3.local](http://phasenwerk3.local/) oder über die IP-Adresse öffnen. Im Systemdialog die Version prüfen.

**Zugriff im Heimnetz** · Der Upload benötigt keine zusätzliche Anmeldung. Andere Geräte im selben IPv4-Subnetz können Firmware installieren und damit auch auf Daten im Gerät zugreifen. Nur im vertrauenswürdigen privaten Netz einsetzen, ohne Portweiterleitung. Der Server vergleicht Netzadresse, lokalen Hostnamen bzw. Geräte-IP und Browser-Origin. Diese Prüfungen ersetzen keine Benutzeranmeldung. Im Setup-WLAN funktioniert das Update ebenfalls über die lokale Adresse.

### Einmalig von Studio 2.0 oder 2.1 auf 2.7

In beiden bisherigen Versionen prüft der ESP die BOOT-Freigabe und das Setup-WLAN selbst. Für diesen ersten Wechsel gilt daher noch der alte Weg. Du kannst direkt auf 2.7 aktualisieren.

Die Datei **Phasenwerk3-Studio-2.7.bin** enthält die App für das vorhandene Studio-Partitionslayout. Sie wird direkt über den Editor installiert. Die bisherigen Klangplätze und WLAN-Daten bleiben gespeichert. Die RAM-Bank und ungespeicherte Einstellungen gehen beim Neustart verloren.

1. Eigene Klänge sichern. Im laufenden Betrieb BOOT mindestens fünf Sekunden gedrückt halten und loslassen. Die Freigabe gilt 120 Sekunden. Innerhalb dieser Zeit ist auch beim Ändern der WLAN-Daten die Updatefunktion aktiv.
2. Mit dem Setup-WLAN der noch installierten Version verbinden. [192.168.4.1](http://192.168.4.1/) öffnen und das Reglersymbol neben WLAN antippen. Das gilt nur für den Wechsel aus der alten Version.
3. Unter **Firmware über WLAN** **Phasenwerk3-Studio-2.7.bin** auswählen und **Update starten** bestätigen. Ein kombiniertes Flash-Image ist ungeeignet. Das Gerät bis zum Neustart am Strom lassen.
4. Zum Heimnetz zurückwechseln und den [Editor im Heimnetz](http://phasenwerk3.local/) neu laden. Im Systemdialog sollte jetzt **2.7** stehen. Ohne gespeichertes Netz wieder direkt verbinden. Nach einem gescheiterten Versuch BOOT erneut zum Freigeben verwenden.

Die Firmware schreibt den inaktiven App-Slot. Sie prüft Gerätekennung, Dateilänge, ESP-Image und SHA-256 vor der Bootauswahl. Diese Prüfungen erkennen Übertragungsfehler. Eine digitale Signatur zur Herkunftsprüfung fehlt. Die neue App bestätigt den Start nach Initialisierung von Webserver und Audio. Ein automatischer Rücksprung hängt vom installierten Bootloader ab.

Die neuen Setup-Zugangsdaten stehen in Abschnitt 3. Im laufenden Betrieb startet ein kurzer Druck auf BOOT die Demo. Zum Stoppen BOOT etwa eine Sekunde halten und loslassen oder im Editor Panic antippen.

## 2. Anschlüsse und MIDI-Test

| ESP32-S3 | Anschluss |
|---|---|
| GPIO 4 | BCLK / BCK |
| GPIO 5 | LRC / LRCK / WS |
| GPIO 6 | DIN des Moduls, digitale Audiodaten |
| GPIO 7 | RX, 3,3-V-Logikausgang der galvanisch getrennten MIDI-Eingangsstufe |
| GPIO 0 | Eingebaute BOOT-Taste |

KeyStep MIDI OUT per fünfpoligem DIN-Kabel an den MIDI-Eingang. GPIO 7 erwartet UART mit 31.250 Baud, 8N1, im Ruhezustand High und ohne zusätzliche Invertierung. Die DIN-Leitungen und 5-V-Logik dürfen nicht direkt an GPIO 7. Bei offenem Kollektor muss die Empfängerschaltung einen zum Optokoppler passenden Pull-up nach 3,3 V besitzen. Vor Änderungen ausschalten. Beim MAX98357A bleibt der Lautsprecher zwischen SPK+ und SPK−.

- Am KeyStep Kanal 1 auswählen. Im Webeditor zeigt **MIDI** auch Nachrichten auf anderen Kanälen an. Beim Spielen erscheint z. B. „Kanal 1 · Note On · 60 / 105“. Die beiden Zahlen stehen für Note und Anschlag.
- Spielt die Demo, aber der MIDI-Monitor bleibt leer, zuerst OUT/IN, die Empfangsstufe, Ruhesignal und GPIO 7 prüfen. Erscheinen Daten, stimmen aber die Kanäle nicht überein, den Spielkanal im Editor ändern.
- Reagiert die Anzeige und es bleibt still, zunächst Werksklang 08 SINUS und Pegel 26 wählen. Expression zurücksetzen oder neu starten. Klangänderungen gehen beim Wechsel ohne Speichern verloren.
- Bei Aussetzern die Stimmenzahl unter Studio → Spielweise & Effekte verringern und Effekte zurücknehmen. Bei Neustarts während WLAN-Betrieb oder lauten Tönen die Versorgung prüfen. USB-Seriell mit 115200 zeigt beim Start den Status des Zugangspunkts, von MIDI und I²S.

## 3. Webeditor

### Lautsprecher steuern

Mit **I²S** schaltest du den Lautsprecher zwischen An und Stumm um. Der Regler daneben steuert den Pegel. Beim Start ist I²S eingeschaltet. Die Umschaltung blendet den Ton innerhalb von 4 bis 4,36 ms aus oder ein. Bei Stumm sendet I²S Nullen, der Verstärker bleibt mit Strom versorgt. Gehaltene Töne werden beim Einschalten wieder hörbar.

Die Wiedergabe im Browser wurde entfernt. Für Oszilloskop und Spektrum fragt die sichtbare Studio-Ansicht einzelne Messfenster mit 512 Werten vor der Stummschaltung ab. Auch bei stummem Lautsprecher kannst du dadurch das Signal prüfen. Bei geschlossenem Editor entfallen diese Messungen.

### Verbindung mit dem privaten WLAN

Wenn das Gerät bereits im Heimnetz war, direkt [phasenwerk3.local](http://phasenwerk3.local/) oder die IP aufrufen. Bei geöffneter alter Seite einmal neu laden.

1. Auf dem Handy mit **Phasenwerk3-Setup** verbinden. Kennwort **Phasenwerk3-Start**. Trotz fehlendem Internet verbunden bleiben. Dieses Kennwort gehört nur zum Setup-WLAN des Synths. Es ist ein öffentliches Standardkennwort. Das Setup-WLAN nur in einer vertrauenswürdigen Umgebung nutzen. Für eigene Builds lässt sich der Wert in Phasenwerk3/network.h ändern.
2. [http://192.168.4.1/](http://192.168.4.1/) öffnen und oben auf **WLAN** tippen. Exakten Netzwerknamen und Passwort eines vertrauten 2,4-GHz-WLANs mit WPA2-Personal eingeben. SSID 1–32 Byte, Passwort 8–63 Byte. Mit **Verbinden** bestätigen. Für den direkten Betrieb ohne Heimnetz den Schritt überspringen.
3. Bei erfolgreicher Verbindung zeigt der Dialog die zugewiesene IP an. Die Adresse merken. Das Setup-WLAN kann beim Kanalwechsel kurz unterbrechen. Falls nötig, erneut verbinden und WLAN öffnen. Nach 180 Sekunden endet das Setup-WLAN bei bestehender Heimverbindung.
4. Zum Heim-WLAN wechseln und [http://phasenwerk3.local/](http://phasenwerk3.local/) öffnen. Falls der Name nicht funktioniert, die angezeigte IP mit http:// verwenden. Die Adresse ist auch in der Geräteliste des Routers oder in der USB-Ausgabe mit 115200 Baud zu finden. Handy und Synth müssen einander im LAN erreichen können.

**Wiederherstellung** · Nach einem Neustart verbindet sich der ESP automatisch. Bei erfolglosem Verbindungsaufbau steht nach etwa 22 Sekunden das Setup-WLAN bereit. Bei Ausfall des Heimnetzes bleibt der Synth direkt spielbar. Gespeicherte Daten werden erst nach erfolgreicher neuer Verbindung ersetzt. BOOT im laufenden Betrieb fünf Sekunden halten und loslassen öffnet das Setup-WLAN erneut. Dort kannst du unter WLAN das Netz ändern oder mit „Netz vergessen“ löschen. Die acht Klangplätze bleiben dabei erhalten.

**Privatsphäre** · Der Editor im Heimnetz verwendet HTTP ohne eigene Anmeldung. Andere Geräte mit Zugriff auf das lokale Netz können den Synth steuern und Klangplätze überschreiben. Im selben Subnetz sind auch Firmware-Updates möglich. Nur in einem vertrauenswürdigen Netz betreiben. Keine Portfreigabe einrichten. Die Einrichtung erfolgt über den lokalen, mit WPA2 geschützten Zugangspunkt. Das Heimnetzpasswort wird im NVS des ESP ohne zusätzliche Flash-Verschlüsselung gespeichert, nicht an den Browser zurückgeliefert und nicht im seriellen Protokoll ausgegeben.

![WLAN-Dialog im Browsertest](Netzwerk.png)

### Klang und Bedienung

Zum Klangwechsel auf den mintgrünen Namen tippen. Suche und Kategorien filtern die Auswahl. Die Pfeile schalten direkt weiter. Ein Stern kennzeichnet bearbeitete Klänge. Die Tasten unten bleiben beim Bearbeiten auf hohen Displays spielbar.

### 41 fest eingebaute Klänge

Unter **Neu** findest du alle 32 zusätzlichen Klänge. Sie liegen im Programm und bleiben beim Ausschalten erhalten. Sie belegen keinen der acht eigenen Plätze. Die bisherige Reihenfolge 01 bis 08 mit 04b AIR SOFT bleibt erhalten. Die neuen Werksklänge haben die Nummern 09 bis 40. MIDI Program Change nutzt die Rohwerte in der Tabelle. Bei einer externen Anzeige von 1 bis 128 zur jeweiligen MIDI-Nummer eins addieren.

**Für die bisherige Firmware** · Unter Speicher eine vorhandene RAM-Bank zuerst exportieren. Über **In RAM laden** die Datei **Phasenwerk3-32.syx** laden. Die Klänge stehen dann als B01 bis B32 bereit, mit MIDI-Programmnummern 16 bis 47. Zum dauerhaften Sichern einzelne Klänge auf U1 bis U8 speichern. Wer Studio 2.2 nutzt, braucht die Bank nicht erneut zu importieren.


| Kategorie | MIDI ab 2.2 | Werksklänge |
|---|---|---|
| Piano | 50–53 | FELT KEYS, TINE 78, REED EP, ICE PIANO |
| Bass | 54–57 | DEEP SUB, RUBBER, FRET POP, ACID BASS |
| Flächen | 58–61 | MIST, BLUE HOUR, SILK, AURORA |
| Lead | 62–65 | NIGHT BUS, SQUARE 8, WHISTLE, ORBIT |
| Zupf | 66–69 | NYLON, KOTO, CLAV SNAP, HARP |
| Glocken | 70–73 | CELESTA, TEMPLE, GLASS RAIN, MARIMBA |
| Orgel | 74–77 | DRAWBAR, CHAPEL, ROTARY, REED BOX |
| Bläser | 78–81 | FLUGEL, BRASS HIT, BAMBOO, COR ANGL |

**04 AIR PAD** hat deutlichere Obertöne. **04b AIR SOFT** nutzt weniger Verstimmung, schwächere Obertöne und kein Feedback. Beide findest du unter Flächen. Air-Soft.syx ist die dazugehörige Einzelstimme.

![Mobilansicht im Softwaretest](Editor.png)

- **Signal** zeigt die Wellenform oder ein Spektrum mit 512-Punkt-FFT. Die Wellenform skaliert automatisch. Der Spitzenpegel in dBFS bezieht sich auf das aktuelle Fenster.
- **Operatorpegel** mit dem Finger nach oben oder unten ziehen. Mit Umschalt beim Ziehen feiner einstellen oder per Tab und Pfeiltasten bedienen. Orange markiert die Träger, Blau die Modulatoren. Unter Bearbeiten die Details auswählen.
- **Studio** bietet Algorithmus, Feedback, Transposition, Stimmenzahl, Farbregler und die Mono-Effekte Chorus, Delay und Hall. Der Synth startet mit vier Stimmen. Eine bis 16 sind einstellbar. Bei ausgeschöpfter Polyphonie werden vorzugsweise ausklingende, dann ältere Stimmen ersetzt.
- **Operatoren** bietet für OP1 bis OP6 jeweils 21 Felder. Beim ersten Versuch mit S3 GLAS den Ausgangspegel von OP2 langsam verändern. OP2 moduliert OP1. Höhere Werte für R1 bis R4 bedeuten kürzere Hüllkurvenphasen. Die vier Punkte lassen sich ziehen. Nach links wird die Phase schneller, nach oben steigt der Zielpegel. Die Zeitachse ist schematisch.
- **Modulation** umfasst LFO und Pitch-Hüllkurve. AM-Tiefe wirkt in Verbindung mit der AM-Empfindlichkeit am Operator.
- **MIDI** zeigt die letzte Kanalnachricht, Clock-Zähler, Bend, Modulation und Expression. Learn aktivieren und einen CC am Spielkanal senden. Eine bereits vergebene CC-Nummer tauscht ihre Zuordnung. Einstellungen und CC-Learn gelten bis zum Neustart.
- **Speicher** enthält das Klangarchiv und acht Schnellzugriffsplätze. Benennen, Ziel wählen und Speichern drücken. Nur die 155 DX7-Voice-Bytes und der SysEx-Kanal werden pro Platz gespeichert. Effekte, Pegel, MIDI-Einstellungen und Polyphonie sind globale Live-Einstellungen. Beim Start wird immer S3 GLAS geladen.
- Auf dem Handy direkt auf die Tasten tippen oder mehrere gleichzeitig spielen. Halten rastet einzelne Browsernoten ein. Am Rechner spielt A W S E D F T G Z H U J K eine chromatische Oktave. Escape löst Panic aus. Bei fehlenden Rückmeldungen des aktiven Browsers lässt der ESP dessen Noten nach rund 1,2 Sekunden los.

![Hüllkurve im Softwaretest](Operator.png)

### Stimmen testen

Auf **DSP** oder das Reglersymbol neben WLAN tippen und **Messung starten** wählen. Die Messung unterbricht das Spiel und erzeugt intern Akkorde mit dem aktuellen Klang, den Effekten und 4, 8, 12 und 16 Stimmen. Währenddessen ist I²S stumm. Nach 30 Aufwärmblöcken werden pro Stufe je nach Rate bis zu 460 oder 500 Blöcke ausgewertet. Das Zeitbudget je Block beträgt bei 44,1 kHz rund 2,18 ms und bei 48 kHz 2 ms. Bei sechs Überschreitungen oder über 90 % mittlerer Last stoppt der Test. Eine neue Note bricht ihn ab.

Die eingestellte Stimmenzahl wird wiederhergestellt. Unter Studio → Spielweise & Effekte eine Stufe mit Reserve wählen und mit dem eigenen Spiel prüfen. Unter der Tabelle steht die höchste ohne Zeitüberschreitung absolvierte Stufe mit ausreichender mittlerer Reserve. Viele neue Anschläge in einem Block und andere Algorithmen können mehr Leistung brauchen. Die 16 Stimmen sind eine einstellbare Obergrenze. Die stabile Anzahl hängt vom echten Board ab.

## 4. MIDI-Belegung

### Fernsteuerung auf Kanal 2

Spielkanal 1 bleibt die Voreinstellung. Am MIDI-Controller auf Kanal 2 wechseln oder eine zweite Zone verwenden. Die Steuertasten reagieren einmal pro Note On mit Anschlagstärke größer null. Note Off und Note On mit Anschlag null lösen keine Aktion aus. Gehaltene Spielnoten bleiben beim Ändern der Lautstärke hörbar. Ein Wechsel zu einem anderen Klang beendet die Stimmen und verwirft ungespeicherte Änderungen wie ein MIDI-Programmwechsel.

- **F2 (41)** senkt den Pegel um 5, mindestens auf 0.
- **C5 (72)** erhöht den Pegel um 5, maximal auf 100.
- Die weißen Tasten ab G2 folgen der Reihenfolge im Editor, einschließlich AIR SOFT nach AIR PAD. Nach H4 folgt D5, weil C5 für den Pegel belegt ist. Eigene Speicherplätze und RAM-Bänke verschieben die Zuordnung nicht.
- Belegte Tasten auf Kanal 2 spielen keinen eigenen Ton, auch wenn Kanal 2 als Spielkanal ausgewählt ist. Dann sind die übrigen Tasten normal spielbar. Die Klaviatur im Browser bleibt frei spielbar.
- Die Oktavenzählung entspricht C4 = MIDI 60. Bei abweichenden Beschriftungen im MIDI-Monitor die Nummer prüfen. H entspricht dem englischen B.

| Taste | MIDI-Note | Werksklang |
|---|---:|---|
| G2 | 43 | 01 · S3 GLAS |
| A2 | 45 | 02 · NEON EP |
| H2 | 47 | 03 · SUB BASS |
| C3 | 48 | 04 · AIR PAD |
| D3 | 50 | 04b · AIR SOFT |
| E3 | 52 | 05 · COPPER |
| F3 | 53 | 06 · KALIMBA |
| G3 | 55 | 07 · ORGAN |
| A3 | 57 | 08 · SINUS |
| H3 | 59 | 09 · FELT KEYS |
| C4 | 60 | 10 · TINE 78 |
| D4 | 62 | 11 · REED EP |
| E4 | 64 | 12 · ICE PIANO |
| F4 | 65 | 13 · DEEP SUB |
| G4 | 67 | 14 · RUBBER |
| A4 | 69 | 15 · FRET POP |
| H4 | 71 | 16 · ACID BASS |
| D5 | 74 | 17 · MIST |
| E5 | 76 | 18 · BLUE HOUR |
| F5 | 77 | 19 · SILK |
| G5 | 79 | 20 · AURORA |
| A5 | 81 | 21 · NIGHT BUS |
| H5 | 83 | 22 · SQUARE 8 |
| C6 | 84 | 23 · WHISTLE |
| D6 | 86 | 24 · ORBIT |
| E6 | 88 | 25 · NYLON |
| F6 | 89 | 26 · KOTO |
| G6 | 91 | 27 · CLAV SNAP |
| A6 | 93 | 28 · HARP |
| H6 | 95 | 29 · CELESTA |
| C7 | 96 | 30 · TEMPLE |
| D7 | 98 | 31 · GLASS RAIN |
| E7 | 100 | 32 · MARIMBA |
| F7 | 101 | 33 · DRAWBAR |
| G7 | 103 | 34 · CHAPEL |
| A7 | 105 | 35 · ROTARY |
| H7 | 107 | 36 · REED BOX |
| C8 | 108 | 37 · FLUGEL |
| D8 | 110 | 38 · BRASS HIT |
| E8 | 112 | 39 · BAMBOO |
| F8 | 113 | 40 · COR ANGL |

### Weitere MIDI-Befehle

| Nachricht | Funktion |
|---|---|
| Note On, Off, Velocity | Spielkanal 1 ab Werk, einstellbar auf 1–16. Anschlag 0 beendet die Note. |
| Pitch Bend | ±2 Halbtöne |
| CC 1, 7, 11, 64, 74 | Modulation, Pegel, Expression, Sustain, Klangfarbe. Im Editor änderbar. |
| CC 71 | Feedback, solange der CC keinem anderen Ziel zugeordnet ist |
| CC 120 / 121 / 123 | Sofort stumm / Spielcontroller zurücksetzen / alle Töne ausklingen lassen |
| Program Change, Rohwerte | 0–7 Werk, 8–15 eigene Plätze, 16–47 importierte Bank, 49 AIR SOFT, 50–81 neue Klänge |
| MIDI Clock | Zähler im Monitor, kein Tempo-Sync |
| Active Sensing | Nach einem empfangenen FE werden DIN-Stimmen bei mehr als 400 ms Funkstille freigegeben. |
| SysEx | Empfang von Einzelklang oder 32er-Bank, unabhängig vom Spielkanal. Export über den Browser. |

**Phasenwerk³ NRPN v0.1** ist die projektspezifische Belegung auf Kanal 2. Ist Kanal 2 selbst Spielkanal, ist NRPN abgeschaltet. CC 99 und CC 98 wählen MSB und LSB. CC 6 sendet den Rohwert unskaliert, auf den Parameterbereich begrenzt. CC 38 wird für diese 7-Bit-Felder ignoriert. RPN-Auswahl über CC 100 oder 101 hebt die Auswahl auf.

MSB 1 mit LSB 0–125 folgt OP1 bis OP6 mit je 21 Feldern in der Reihenfolge der Einzelklang-Tabelle in FORMAT.md. Für OP3 Output Level auf 72 die Bytes B1 63 01 B1 62 3A B1 06 48 senden (hex). MSB 2 mit LSB 0–18 folgt den VCED-Feldern 126–144. Algorithmus 5 entspricht Rohwert 4.

## 5. SysEx und Prüfumfang

Beispielbank.syx enthält 32 eigene Varianten. Eine importierte Bank liegt im RAM. Nach dem Bearbeiten eines Bankklangs zuerst **In Bank übernehmen**, dann **Bank sichern** oder **Bank exportieren**. Alternativ einen einzelnen Klang exportieren oder auf einen der acht eigenen Plätze sichern. Der Import ist streng. Ungültige Prüfsummen, Reservebits, Werte oder Dateilängen führen zur Ablehnung. Details in FORMAT.md.

Die Klangerzeugung ist eine Annäherung mit sechs Sinusoperatoren, 32 Routings, Feedback, Hüllkurven, Key Scaling, LFO und einfacher Mono-Effektsektion. Die Zeit- und Pegelkennlinien, Detune und Modulation sind nicht auf ein Yamaha-Original kalibriert. Studio verwendet nichtlineare Pegel- und Hüllkurvenkennlinien, blendet Oszillatoren kurz vor der halben Abtastrate aus und blendet verdrängte Stimmen über einen Block aus. Bei extremen Einstellungen sind weiterhin hörbare Aliasanteile möglich. Der DSP-Wert zeigt die längste Rechenzeit der letzten 75 Audioblöcke relativ zum Zeitbudget von 2,18 bzw. 2 ms pro Block, inklusive Unterbrechungen. Der Fehlerzähler erfasst Zeitüberschreitungen, Queue-Überläufe und I²S-Schreibfehler, modulo 256. Er ersetzt keine Messung der tatsächlichen Audioqualität.

Die Softwaretests am Rechner umfassen die MIDI- und SysEx-Verarbeitung, die Klangerzeugung, simulierte Mehrstimmigkeit und die Übereinstimmung der 32 Routings mit den Daten des Webeditors. Am echten ESP32-S3 sind die neue Firmware, WLAN, MIDI-Schaltung, Flash-Speicherung, Latenz und stabile Stimmenzahl noch zu prüfen.

### Ausgangssignal

Bis zu 3500 von 32768 digitalen Pegelstufen bleibt die Kennlinie linear. Darüber fängt eine weiche Begrenzung Spitzen ab. Die Grenze liegt bei 9000. Die lineare Verstärkung ist vor der Begrenzung um 20 % reduziert. Die Effektpuffer haben rund 6 dB mehr Reserve.

Digitaler Test am Rechner mit SINUS, A4 (440 Hz), Velocity 127 und ausgeschalteten Effekten. Nach einer Sekunde Einschwingen wurde eine Sekunde ausgewertet. Die Prozentwerte geben den Effektivwert der Harmonischen 2 bis 10 relativ zum Grundton an.

| Pegel im Editor | 44,1 kHz am Rechner |
|---|---|
| 26 | 0,0081 % |
| 60 | 0,0033 % |
| 100 | 0,0028 % |

Die Messung erfasst ausschließlich die digitalen Samples vor der I²S-Ausgabe.

## 6. Selbst bauen

Phasenwerk3/Phasenwerk3.ino in der Arduino IDE mit **Arduino-ESP32 2.0.17** öffnen. ESP32S3 Dev Module, 240 MHz, Flash DIO 80 MHz, 4 MB, Default-Partitionen, PSRAM aus, Hardware CDC and JTAG, USB CDC On Boot aktiviert. Direkt aus der IDE hochladen. Ein einzelner App-Export setzt einen vorhandenen Bootloader und die passende Partitionstabelle voraus. Die eingebettete Oberfläche ist in web.h enthalten. Nach Änderungen an index.html, art/icon.jpg oder den eingebetteten Tabellen im Ordner Studio27 mit Python 3 erneut einbetten und dann den Sketch neu kompilieren.

```sh
python3 embed.py
g++ -std=c++11 -O2 -I Phasenwerk3 tests/dx7.cpp Phasenwerk3/sysex.cpp -o check-dx7
./check-dx7 *.syx Demo/*.syx
g++ -std=c++11 -O2 -I Phasenwerk3 tests/archive.cpp Phasenwerk3/sysex.cpp -o check-archive
./check-archive Phasenwerk3-32.syx Air-Soft.syx "$(mktemp -d ./archiv.XXXXXX)"
g++ -std=c++11 -O2 -I Phasenwerk3 tests/profiles.cpp -o check-profiles
./check-profiles
g++ -std=c++11 -O2 -I Phasenwerk3 tests/remote.cpp Phasenwerk3/sysex.cpp -o check-remote
./check-remote
g++ -std=c++11 -O2 -I Phasenwerk3 tests/tone.cpp Phasenwerk3/sysex.cpp -o tone
./tone > tone.raw
python3 tests/tone.py tone.raw  # NumPy
g++ -std=c++11 -O2 -I Phasenwerk3 tests/test.cpp Phasenwerk3/sysex.cpp -o check
./check
g++ -std=c++11 -O2 -I Phasenwerk3 tests/wifi.cpp -o check-wifi
./check-wifi
g++ -std=c++11 -O2 -I Phasenwerk3 tests/studio.cpp -o check-studio
./check-studio ../Phasenwerk3-Studio-2.7.bin
g++ -std=c++11 -O2 -I Phasenwerk3 tests/access.cpp -o check-access
./check-access
g++ -std=c++11 -O2 -I Phasenwerk3 tests/collection.cpp Phasenwerk3/sysex.cpp -o check-sounds
mkdir -p test-output
(cd test-output && ../check-sounds > demo.raw)
```

Die App wurde mit Arduino-ESP32 2.0.17 für ESP32-S3 kompiliert. Größe, Gerätekennung, eingebettete Oberfläche und Prüfsummen sind geprüft. Die Speicherlogik wurde auf dem Rechner mit 80 Banken und 80 Einzelklängen geprüft. Die Tests für 2.7 umfassen alle 68 mitgelieferten SysEx-Stimmen mit beiden Abtastraten sowie die OTA-Formatprüfung von 2.6. Ein WLAN-Upload und ein Laufzeittest auf dem Board wurden nicht durchgeführt. Der Test auf echter Hardware mit LittleFS steht aus. Lizenzhinweise und Routing-Quellen stehen in NOTICE.txt.

SHA-256 der Update-Datei `6d96fc3b654fdf6a171d2a99b6dbba54e98fdfbe3d723f782af92f8c21c94cd2`
