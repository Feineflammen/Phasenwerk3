# Phasenwerk³ · VST3 1.0.0

FM-Instrument für Windows 10 und 11 x64. Es läuft direkt in der DAW, ohne ESP32 oder Netzwerk. Die Klangerzeugung basiert auf Phasenwerk³ Studio 2.7. Die Grafik nutzt Win32 und GDI+. Das Plugin ist unsigniert.

## Installation

1. Schließe die DAW und entpacke das Windows-ZIP.
2. Kopiere den **ganzen Ordner** `Phasenwerk3.vst3` nach `C:\Program Files\Common Files\VST3\`. Windows kann dafür Administratorrechte verlangen.
3. Starte die DAW und lass sie die VST3-Plugins neu einlesen. Lade **Phasenwerk³** von **Phasenwerk** auf eine Instrumentenspur. Schalte bei Bedarf das Monitoring ein.
4. Spiele auf deinem MIDI-Keyboard oder klicke auf die Tasten unten im Plugin. Der erste Klang ist **S3 GLAS**.

Die innere Datei liegt anschließend unter `C:\Program Files\Common Files\VST3\Phasenwerk3.vst3\Contents\x86_64-win\Phasenwerk3.vst3`. Der gleichnamige äußere Ordner gehört zum VST3-Paket. Zum Deinstallieren entfernst du diesen Ordner bei geschlossener DAW.

## Spielen und gestalten

- Klicke auf den Klangnamen, um die 44 Presets nach Gruppen zu durchsuchen. Die Pfeile schalten einzeln weiter.
- **Klang** zeigt die sechs Ausgangspegel. Grün markiert hörbare Träger, Violett die Modulatoren. Die Zuordnung folgt dem gewählten Algorithmus. Die orangefarbenen Regler steuern Master und Effekte.
- **Operatoren** bietet pro Operator alle 21 Parameter. Wähle OP 1 bis OP 6. R1 bis R4 regeln die Geschwindigkeit, L1 bis L4 die Zielpegel. Die Kurve zeigt schematisch die vier Abschnitte.
- **Modulation** enthält LFO, Synchronisation, Tonhöhenhüllkurve und Transposition.
- Ziehe Drehregler vertikal, mit gedrückter Umschalttaste feiner. Das Mausrad ändert einen Schritt. Ein Doppelklick setzt einen Regler auf den Wert des gewählten Presets oder den globalen Startwert zurück.
- Mit den Oktavtasten verschiebst du die Bildschirmtastatur. Ziehe die Maus über die Tasten, um gebunden zu spielen. **Panic** stoppt alle Stimmen und die Effektfahne.

## Eigene Klänge

**Laden** liest eine DX7-SysEx-Datei mit einem Klang (163 Byte) oder einer 32er-Bank (4104 Byte). Die Klänge stehen im Menü unter SYSEX. Eine weitere Datei ersetzt die bisher importierte Bank dieser Instanz.

Ein Stern am Namen zeigt Änderungen an den DX7-Parametern an. **Sichere Änderungen vor dem Klangwechsel.** Der Wechsel lädt die Ausgangswerte des nächsten Klangs. **Sichern** exportiert den bearbeiteten Einzelklang als .syx unter dem bisherigen internen Klangnamen. Effekte, Master und globale Spielparameter sind separat im DAW-Projekt gespeichert. Auch die importierte Bank und der aktuelle Bearbeitungsstand werden im Projekt abgelegt.

## MIDI und Audio

- Sechs Operatoren, 32 Algorithmen, ein bis 16 Stimmen, ein gemeinsamer Klang für alle MIDI-Kanäle. Gleich hohe Noten derselben Quelle starten die Stimme neu.
- Anschlagstärke, Pitchbend (±2 Halbtöne), CC1 Modulation, CC7 Master, CC11 Expression, CC64 Haltepedal und CC74 Klangfarbe. Controller benötigen das MIDI-Mapping des Hosts. 156 Parameter sind für die Host-Automation verfügbar.
- Die DAW bestimmt die Abtastrate von 32 bis 192 kHz. Das Plugin akzeptiert 32- und 64-Bit-Float-Puffer. Der Stereoausgang führt links und rechts dasselbe Signal. Die interne Synthese behält die Pegelbegrenzung und 16-Bit-Ausgangsquantisierung des Geräts bei. Der DAW-Ausgang nutzt einen festen Faktor 2,5 zur Pegelanpassung.
- Die Engine verarbeitet MIDI-Noten an ihrer Sampleposition. Die Modulation arbeitet intern in Schritten von 96 Samples. Es wird keine zusätzliche Plugin-Latenz gemeldet.

## Prüfstand

Der plattformübergreifende Kern bestand unter Linux alle 47 Tests des Steinberg-Validators. Abtastraten außerhalb des unterstützten Bereichs wurden dabei abgelehnt. Separate Tests prüften alle 44 Sounds, unterschiedliche Puffergrößen, Projektdaten und SysEx. Die Windows-Datei wurde für x64 kompiliert und auf Dateiformat, exportierte Funktionen und DLL-Abhängigkeiten geprüft. Das Plugin wurde außerdem in einer Windows-DAW getestet, einschließlich Bedienung der Oberfläche. Die Bilder sind Vorschauen aus dem Layoutcode. Die Windows-Schrift kann leicht abweichen.

Hinweise zu übernommenen Komponenten stehen unter `Licenses`.
