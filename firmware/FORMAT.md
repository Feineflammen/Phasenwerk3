# DX7 Voice · Bytebelegung

Alle Positionen beginnen bei null. Die Angaben in den Rahmen sind hexadezimal, alle Tabellenwerte dezimal. Die Nutzdaten beginnen bei Dateioffset 6.

| Nachricht | Rahmen vor den Nutzdaten | Nutzdaten | Gesamtlänge |
|---|---|---:|---:|
| VCED, Einzelklang | `F0 43 0n 00 01 1B` | 155 | 163 |
| VMEM, Bank | `F0 43 0n 09 20 00` | 32 × 128 | 4104 |

Auf die Nutzdaten folgen die Prüfsumme und `F7`. Der Wert n ist die MIDI-Kanalnummer minus eins. Die Prüfsumme ist `(-Summe aller Nutzdatenbytes) & 127`. Alle Nutzdaten und die Prüfsumme müssen in sieben Bit passen.

## Operatoren

Die Reihenfolge auf dem Übertragungsweg ist OP6 bis OP1. Im Modell ist Index 0 der OP1. Für Operator k von 1 bis 6 beträgt die Startposition innerhalb eines Klangs `(6-k) * 21` im Einzelklang oder `(6-k) * 17` in der Bank. Die folgende Tabelle nennt relative Positionen. Bit 0 ist das niederwertigste Bit. Nicht verwendete Bits sind null.

| Feld | VCED | VMEM | Werte |
|---|---:|---|---|
| EG-Raten 1–4 | 0–3 | 0–3 | 0–99 |
| EG-Pegel 1–4 | 4–7 | 4–7 | 0–99 |
| Breakpoint, Tiefe links und rechts | 8–10 | 8–10 | 0–99 |
| Kurve links, rechts | 11, 12 | 11 Bits 0–1, 2–3 | 0–3 |
| Rate Scaling | 13 | 12 Bits 0–2 | 0–7 |
| Amplitudenempfindlichkeit | 14 | 13 Bits 0–1 | 0–3 |
| Anschlagempfindlichkeit | 15 | 13 Bits 2–4 | 0–7 |
| Ausgangspegel | 16 | 14 | 0–99 |
| Modus | 17 | 15 Bit 0 | 0 Ratio, 1 Fixed |
| Grobstimmung | 18 | 15 Bits 1–5 | 0–31 |
| Feinstimmung | 19 | 16 | 0–99 |
| Detune | 20 | 12 Bits 3–6 | 0–14, Mitte 7 |

## Globale Parameter

Die Positionen gelten ab dem Beginn des jeweiligen Klangs. Bei einer Bank kommt für Platz k noch `128 * (k-1)` hinzu.

| Feld | VCED | VMEM | Werte |
|---|---|---|---|
| Pitch-EG-Raten und -Pegel | 126–133 | 102–109 | 0–99 |
| Algorithmus | 134 | 110 Bits 0–4 | 0–31, Anzeige 1–32 |
| Feedback, Oszillator-Sync | 135, 136 | 111 Bits 0–2, 3 | 0–7, 0–1 |
| LFO Speed, Delay, PMD, AMD | 137–140 | 112–115 | 0–99 |
| LFO Sync, Wave, Pitch Sensitivity | 141–143 | 116 Bits 0, 1–3, 4–6 | 0–1, 0–5, 0–7 |
| Transpose | 144 | 117 | 0–48, Mitte 24 |
| Name | 145–154 | 118–127 | zehn unveränderte 7-Bit-Werte |

Die LFO-Wellenformen sind in aufsteigender Reihenfolge Dreieck, fallender Sägezahn, steigender Sägezahn, Rechteck, Sinus und Sample & Hold. Operator-Ein/Aus ist kein weiteres Nutzdatenbyte im Einzelklang. Die Anzeige ersetzt nicht druckbare Zeichen durch Punkte, der Export behält die Originalbytes.

## Referenzen

- [DX7 MIDI Data Format, Abschnitte A, B, D und F](https://github.com/francoiswnel/DX7Dump/blob/master/sysex-format.txt) für Nachrichten, Grenzen und Bitbelegung.
- [sevenate, Dissection of a DX7 patch](https://docs.rs/crate/sevenate/0.6.2/source/patch.md) für den Vergleich der beiden Darstellungen eines Klangs.
- [Yamaha DX7 Operating Manual, Algorithmen und Feedback](https://homepages.abdn.ac.uk/d.j.benson/pages/dx7/manuals/dx7-man.pdf#page=29) für das Routing der Klangvorschau.
