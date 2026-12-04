<!-- Documentation Rev. 4 | 2026-11-28 | V1.0.0 FINAL unchanged -->
# RealTimeAudioLab Erreger
## V1.0.0 FINAL — SD Card Sound Library

**128 included RTAL USER presets · 3 supported banks · 9 optional external waves**  
**Deutsch / English**

## Deutsch

### 1. Inhalt der Soundbibliothek

Dieses Repository enthält [RTAL_USER_128.ZIP](RTAL_USER_128.ZIP) mit 128 RTAL-USER-Rezepten. Die ursprüngliche vollständige private Installation mit 256 Originalklängen und neun externen Wavetables wird weiterhin unterstützt, aber die Originaldateien werden hier nicht verteilt. [Asset-Rechte](ASSET_RIGHTS.md). [Offizieller Originaldownload und Format-Hinweise](ORIGINAL_DOWNLOAD.md). Die USER-Bank ist vollständig belegt und kann individuell verändert werden.

| Bank | Ordner | Anzahl | Inhalt |
|---|---|---:|---|
| FACTORY A | `A/` | 128 Slots | Nicht enthalten |
| FACTORY B | `B/` | 128 Slots | Nicht enthalten |
| USER | `U/` | 128 | RealTimeAudioLab Sound Library |
| **Enthalten** | | **128** | USER |
| WAVES | `WAVES/` | 9 Slots | Nicht enthalten |

### 2. Verzeichnisstruktur

```text
SD-Karte (Hauptverzeichnis; vollständige unterstützte Struktur)
└── RTAL_ERREGER/
    ├── A/       (optional, nicht enthalten)
    │   ├── P000.rtd
    │   ├── ...
    │   └── P127.rtd
    ├── B/       (optional, nicht enthalten)
    │   ├── P000.rtd
    │   ├── ...
    │   └── P127.rtd
    ├── U/
    │   ├── P000.rtd
    │   ├── ...
    │   └── P127.rtd
    ├── WAVES/   (optional, nicht enthalten)
    │   ├── W02.bin
    │   ├── ...
    │   └── W10.bin
    └── MIDI.bin       (optional, vom Gerät erzeugt)
```

`MIDI.bin` ist nicht Bestandteil des SD-Kartenpakets. Eine vorhandene Datei enthält deine gespeicherten MIDI-Einstellungen und sollte erhalten bleiben. Sicherungsdateien wie `MIDI.bak` und `Pxxx.rtd.bak` können durch die Firmware angelegt werden.

### 3. Installation

**Vollständige lokale Bibliothek:** [SD Card Builder V1.0.0 FINAL](../tools/SD_CARD_BUILDER/README.md) nutzen. Beide ZIPs unentpackt auswählen, PC-Ausgabeordner und optional SD-Wurzel wählen, BUILD SD CARD drücken. [Originaldownload](ORIGINAL_DOWNLOAD.md). Nur USER installieren: folgende Schritte.

1. Erreger ausschalten und die SD-Karte entnehmen.
2. Den gesamten bisherigen SD-Karteninhalt auf dem Computer sichern.
3. `RTAL_USER_128.ZIP` entpacken. Den Ordner `RTAL_ERREGER` mit dem gleichnamigen Ordner im Hauptverzeichnis der SD-Karte zusammenführen; vorhandene A/B, WAVES und persönliche Daten nicht löschen.
4. Bei vorhandenen USER-Klängen bewusst entscheiden, welche Dateien ersetzt werden dürfen. Alle 128 USER-Speicherplätze sind im vollständigen Paket belegt. Persönliche Presets und `MIDI.bin` nicht versehentlich überschreiben oder löschen.
5. SD-Karte sicher auswerfen, in Erreger einsetzen und einschalten.
6. Unter PRESETS die gewünschte Bank und den Speicherplatz auswählen und LOAD drücken. Alternativ BROWSE öffnen und einen Klang direkt antippen.

Die CSV-Dateien und diese README dienen der Dokumentation und werden für die Klangerzeugung nicht benötigt. Die neun externen WAVES-Dateien sind nicht enthalten. Ohne sie nutzt die Engine für diese IDs ihre internen generierten Wellen; der Klang kann abweichen. Nicht vorhandene A/B-Slots bleiben leer.

### 4. RealTimeAudioLab USER Sound Library

| Dateien | GUI-Slots | Anzahl | Kategorie | Beispiel |
|---|---:|---:|---|---|
| P000–P009 | 001–010 | 10 | Analog Style | Warm Saw |
| P010–P019 | 011–020 | 10 | Bass | Sub Pulse |
| P020–P029 | 021–030 | 10 | FM Keys | FM Tines |
| P030–P039 | 031–040 | 10 | Lead | Mono Saw |
| P040–P049 | 041–050 | 10 | Wavetable | Table 11 |
| P050–P059 | 051–060 | 10 | Pads | Slow Glass |
| P060–P069 | 061–070 | 10 | Plucks | Wire Pluck |
| P070–P079 | 071–080 | 10 | Organ & Brass | Drawbar |
| P080–P089 | 081–090 | 10 | Arpeggio | Up Pulse |
| P090–P099 | 091–100 | 10 | Bells & Percussion | FM Bell |
| P100–P109 | 101–110 | 10 | Texture & FX | Vortex |
| P110–P117 | 111–118 | 8 | Shimmer Textures | Dawn Halo |
| P118–P127 | 119–128 | 10 | Shimmer Demos | Halo Pad |
| **Gesamt** | **001–128** | **128** | | |

Die RTAL-Klänge wurden für Erregers Synthese- und Effektarchitektur erstellt. Die letzten 18 Speicherplätze sind Shimmer-orientierte Klänge. Für die Beurteilung langsam aufbauender Pads und Hallfahnen empfiehlt es sich, Akkorde mehrere Sekunden zu halten und anschließend vollständig ausklingen zu lassen.

### 5. Shimmer Demo Collection (P118–P127)

| Datei | GUI-Slot | MIDI PC | Name |
|---|---:|---:|---|
| P118.rtd | 119 | 118 | Halo Pad |
| P119.rtd | 120 | 119 | Glass Keys |
| P120.rtd | 121 | 120 | Fifth Sky |
| P121.rtd | 122 | 121 | Deep Aura |
| P122.rtd | 123 | 122 | Star Bells |
| P123.rtd | 124 | 123 | Orbit Arp |
| P124.rtd | 125 | 124 | Moon Choir |
| P125.rtd | 126 | 125 | Ice Drone |
| P126.rtd | 127 | 126 | Soft Lead |
| P127.rtd | 128 | 127 | Nebula FM |

Shimmer benötigt einen aktiven Reverb-Modus, ausreichend SEND und einen AMOUNT-Wert größer als null. Bei DECAY 127 wird die Shimmer-Pitch-Feedback-Schleife umgangen. Für einen ersten Hörtest empfehlen sich −9 dB HEADROOM und eine zur Abhöranlage passende MASTER-VOLUME-Einstellung.

### 6. Preset-Auswahl über MIDI

CC32 bleibt ausschließlich für die Bank-Auswahl reserviert. Sende zuerst CC32 auf dem eingestellten MIDI-Empfangskanal, anschließend Program Change (PC).

| CC32-Wert | Bank | Program Change |
|---:|---|---|
| 0 | FACTORY A | 0–127 |
| 1 | FACTORY B | 0–127 |
| 2 | USER | 0–127 |

**Achtung:** Die GUI nummeriert Speicherplätze von 001 bis 128, MIDI-PC und Dateinamen von 0 bis 127. Beispiel: CC32 = 2, PC = 118 lädt USER 119 (`U/P118.rtd`, Halo Pad). Manche MIDI-Controller zeigen Program Change ebenfalls einsbasiert an.

### 7. Eigene Presets speichern und sichern

FACTORY A und B sind über die Firmware schreibgeschützt. Zum Ablegen einer eigenen Variante den gewünschten Klang laden, bearbeiten, gegebenenfalls mit RENAME umbenennen, zur USER-Bank wechseln, einen Zielplatz wählen und SAVE betätigen. RENAME ändert den aktuellen Klangnamen (maximal zehn Zeichen); erst SAVE schreibt den Klang auf die SD-Karte. Beim Überschreiben eines vorhandenen USER-Platzes fordert Erreger eine zweite SAVE-Betätigung innerhalb von drei Sekunden an.

Bei einem gültigen vorherigen USER-Preset legt die Firmware beim Speichern eine `.bak`-Datei an. Fehlt die Hauptdatei oder ist sie ungültig, versucht sie diese Sicherung zu laden. Das ersetzt keine externe Datensicherung. Beim Einschalten wird der zuletzt erfolgreich geladene Speicherplatz wieder aufgerufen; ungespeicherte Klangänderungen werden dabei nicht wiederhergestellt. Ist das gespeicherte Startpreset nicht verfügbar, startet Erreger mit INIT.

### 8. Dateiformate und Kompatibilität

| Format | Größe | Verwendung |
|---|---:|---|
| Original-Patch | 256 Bytes | FACTORY A/B |
| ERR1 | 267 Bytes | Ältere RTAL-USER-Presets (lesbar) |
| ERR2 | 275 Bytes | Aktuelle RTAL-USER-Presets inkl. Shimmer und CRC32 |

V1.0.0 FINAL kann alle drei Formate lesen. Ältere Firmware ohne ERR2-Unterstützung kann aktuelle USER-Presets nicht laden. `.rtd`-Dateien sind binäre Klangdaten und keine Audiodateien; nicht mit einem Texteditor bearbeiten. Zum Verschieben eines Presets auf einen anderen USER-Platz kann die Datei unter einem freien gültigen Dateinamen `P000.rtd` bis `P127.rtd` kopiert werden.

### 9. Begleitdateien

| Datei | Inhalt |
|---|---|
| [USER_128_INDEX.csv](USER_128_INDEX.csv) | Index aller 128 RTAL-USER-Klänge |
| `RTAL_SOUND_LIBRARY.csv` | Liste und ausgewählte Parameter der 118 neuen RTAL-Klänge |
| `SHIMMER_PRESETS.csv` | Namen und Shimmer-Parameter der zehn Demo-Klänge |
| `LEVEL_AUDIT.csv` | Host-Pegelmessungen der 118 neuen RTAL-Klänge |
| `ORIGINAL_CREDITS.txt` | Originale Herkunfts- und Lizenzhinweise |

### 10. Fehlerbehebung

| Anzeige / Problem | Maßnahme |
|---|---|
| NO SD | SD-Karte und Sitz prüfen, Gerät neu starten. |
| EMPTY / INVALID oder LOAD FAILED | Bank, Dateinamen, Ordnerstruktur und Sicherung prüfen. |
| FACTORY READ ONLY | Zum Speichern USER wählen. |
| TAP SAVE AGAIN | Nur bei gewünschtem Überschreiben innerhalb von drei Sekunden erneut SAVE drücken. |
| Klang weicht von der Erwartung ab | WAVES-Ordner, globale Lautstärke, HEADROOM und Preset-Kompatibilität prüfen. |
| Falscher MIDI-Speicherplatz | CC32 und nullbasierte PC-Nummer prüfen. |

### 11. Credits und Weitergabe

RealTimeAudioLab Erreger basiert auf der InfeKt-FM1-Engine v1.19.8 von J0KERPACK. Die ursprünglichen Factory-Banken A/B stammen laut Original-Credits von Manuel Schleis (Vengeance Sound), Alan Marcero und Sete; die neun zusätzlichen Wavetables von Sete. Die USER Sound Library ist eine eigenständige RTAL-Erweiterung.

Die Originalklänge werden ausschließlich beim [Originalprojekt](https://j0kerpack.github.io/InfeKt-FM1/) bezogen, soweit der lokale Erwerb, die Konvertierung und Nutzung zulässig sind. Dieses Repository enthält kein vollständiges SD-Paket mit Originalklängen. Die Genehmigung zur Verteilung innerhalb des ursprünglichen InfeKt-FM1-Projekts ist nicht automatisch eine Genehmigung zur Weiterverteilung in anderen Projekten. Vor öffentlicher Weitergabe der Original-Presets oder Wavetables die entsprechenden Rechte gesondert klären. Die GPL-3.0-only-Lizenz des Firmware-Quellcodes wird nicht pauschal auf die Original-Sounddaten übertragen. `ORIGINAL_CREDITS.txt` unverändert erhalten.

Originalprojekt: https://github.com/j0kerpack/InfeKt-FM1

---

## English

### 1. Sound library contents

This repository contains [RTAL_USER_128.ZIP](RTAL_USER_128.ZIP) with 128 RTAL USER recipes. The previous full private installation with 256 original sounds and nine external waves remains supported but the original assets are not distributed here. [Asset rights](ASSET_RIGHTS.md). [Official upstream download and format notes](ORIGINAL_DOWNLOAD.md). The USER bank is fully populated and can be edited.

| Bank | Folder | Count | Contents |
|---|---|---:|---|
| FACTORY A | `A/` | 128 slots | Not included |
| FACTORY B | `B/` | 128 slots | Not included |
| USER | `U/` | 128 | RealTimeAudioLab Sound Library |
| **Included** | | **128** | USER |
| WAVES | `WAVES/` | 9 slots | Not included |

### 2. Installation and folder structure

**Full local library:** use the [SD Card Builder V1.0.0 FINAL](../tools/SD_CARD_BUILDER/README.md) with both intact ZIPs, PC output folder and optional SD root. Click BUILD SD CARD. [Official upstream source](ORIGINAL_DOWNLOAD.md). For USER-only installation follow the steps below.

The tree above shows the full supported structure. The supplied ZIP contains U only; retain existing A/B and WAVES if lawfully obtained.

1. Switch off Erreger and remove the SD card.
2. Back up the entire card to your computer.
3. Extract `RTAL_USER_128.ZIP` and merge its `RTAL_ERREGER` folder into the card root; do not replace the existing folder wholesale.
4. Do not unintentionally overwrite personal presets. The complete package occupies all 128 USER slots. Keep existing `MIDI.bin` and backup files if needed; the package does not supply a MIDI configuration.
5. Safely eject the SD card, insert it into Erreger and switch on.
6. Open PRESETS, select the bank and slot, then press LOAD. Alternatively, open BROWSE and tap a sound to load it directly.

The README and CSV files are reference material, not runtime requirements. The external waves are not supplied. Built-in generated waves remain available for those IDs; sound may differ from the full local installation. Missing A/B slots remain empty.

### 3. USER sound categories

| Files | GUI slots | Count | Category |
|---|---:|---:|---|
| P000–P009 | 001–010 | 10 | Analog Style |
| P010–P019 | 011–020 | 10 | Bass |
| P020–P029 | 021–030 | 10 | FM Keys |
| P030–P039 | 031–040 | 10 | Lead |
| P040–P049 | 041–050 | 10 | Wavetable |
| P050–P059 | 051–060 | 10 | Pads |
| P060–P069 | 061–070 | 10 | Plucks |
| P070–P079 | 071–080 | 10 | Organ & Brass |
| P080–P089 | 081–090 | 10 | Arpeggio |
| P090–P099 | 091–100 | 10 | Bells & Percussion |
| P100–P109 | 101–110 | 10 | Texture & FX |
| P110–P117 | 111–118 | 8 | Shimmer Textures |
| P118–P127 | 119–128 | 10 | Shimmer Demos |
| **Total** | **001–128** | **128** | |

The ten Shimmer demos and their exact slot assignments are listed in section 5 of the German part. Hold chords for several seconds to explore slow pads and developing reverb tails. Shimmer requires an active reverb mode, sufficient SEND and nonzero AMOUNT; DECAY 127 bypasses shimmer pitch feedback. Start with −9 dB HEADROOM and a MASTER VOLUME suited to your monitoring equipment.

### 4. MIDI preset selection

Send Bank Select CC32 on the configured receive channel, followed by Program Change.

| CC32 value | Bank | Program Change |
|---:|---|---|
| 0 | FACTORY A | 0–127 |
| 1 | FACTORY B | 0–127 |
| 2 | USER | 0–127 |

GUI slots are numbered 001–128, whereas file indices and MIDI PC values are zero-based. Example: CC32 = 2 followed by PC = 118 loads USER slot 119 (`U/P118.rtd`, Halo Pad). Some controllers display program numbers starting at one.

### 5. Editing, saving and backups

Factory banks are read-only in the firmware. Load and edit a sound, optionally change its name with RENAME (maximum ten characters), select a destination in USER and press SAVE. RENAME alone does not write a file. Overwriting an existing USER slot requires pressing SAVE again within three seconds.

When replacing a valid USER preset, the firmware creates a `.bak` file. If the primary file is missing or invalid, it attempts to load the backup. Keep external backups as well. On startup, Erreger recalls the last successfully loaded slot, not unsaved sound edits. If the recalled preset is unavailable, the instrument starts with INIT.

### 6. File formats and compatibility

| Format | Size | Purpose |
|---|---:|---|
| Original patch | 256 bytes | FACTORY A/B |
| ERR1 | 267 bytes | Earlier RTAL USER presets (readable) |
| ERR2 | 275 bytes | Current RTAL USER presets with shimmer and CRC32 |

V1.0.0 FINAL reads all three formats. Earlier firmware without ERR2 support cannot load the current USER presets. `.rtd` files are binary sound parameters, not audio recordings or text files. To move a preset to a different USER slot, copy it to an unused valid filename between `P000.rtd` and `P127.rtd`.

### 7. Reference files and troubleshooting

- [USER_128_INDEX.csv](USER_128_INDEX.csv): complete index of the 128 included RTAL USER sounds.
- `RTAL_SOUND_LIBRARY.csv`: 118 new RTAL sounds and selected parameters.
- `SHIMMER_PRESETS.csv`: ten demo sounds and shimmer settings.
- `LEVEL_AUDIT.csv`: host level measurements for the 118 new RTAL sounds.
- `ORIGINAL_CREDITS.txt`: original credits and licence notices.

For NO SD, check card insertion and restart. For EMPTY / INVALID or LOAD FAILED, verify the folder, filename and backup. FACTORY READ ONLY means that you must select USER to save. TAP SAVE AGAIN is an overwrite confirmation. If sounds differ from expectations, check the WAVES folder, global gain settings and firmware compatibility.

### 8. Credits and redistribution

RealTimeAudioLab Erreger is based on the InfeKt-FM1 v1.19.8 engine by J0KERPACK. According to the original credits, the factory banks were created by Manuel Schleis (Vengeance Sound), Alan Marcero and Sete; the nine additional wavetables were created by Sete. The RTAL USER Sound Library is a separate RealTimeAudioLab extension.

Obtain optional original assets from the [official upstream project](https://j0kerpack.github.io/InfeKt-FM1/) only, subject to permitted acquisition, conversion and use. This repository does not distribute a complete SD package containing original sounds. Permission to distribute these sounds with InfeKt-FM1 does not automatically grant permission for redistribution in other projects. Obtain separate permission before publicly redistributing the original presets or wavetables. The GPL-3.0-only firmware source licence is not asserted to cover the original sound data. Preserve `ORIGINAL_CREDITS.txt` unchanged.

Original project: https://github.com/j0kerpack/InfeKt-FM1

---

**RealTimeAudioLab 2026 · Erreger · V1.0.0 FINAL**


## Hardware-Modifikation | JC4827W543

Die Erreger-Firmware setzt die modifizierte JC4827W543-Platine voraus. Der kontrollierte Reset betrifft den NV3041A-Displaycontroller, nicht den ESP32-S3 und nicht den GT911. Die nachfolgende Änderung wurde am gemeinsam verwendeten JC-Modul vom Anwender am 13.11.2026 beschrieben und bestätigt. Die Reset-Funktion ist im FINAL-Quellstand aktiviert.

```text
GPIO5 -- 220 ohm -- RSTI (R10/C35)
```

| Bauteil | Änderung |
|---|---|
| R25 | Entfernen, um GPIO5 freizugeben. |
| Reset-Leitung | GPIO5 über 220 Ω in Reihe an RSTI; Lötpunkt am gemeinsamen Knoten von R10 und C35. |
| RC-Netzwerk | Vorhandenen 10-kΩ-Pull-up nach 3,3 V und 1-µF-Kondensator nach GND beibehalten (Firmware-Hardwarehinweis). |
| R20, R21, R22, R23 | Entfernt zur Freigabe weiterer GPIOs. GPIO41/42 sind für spätere Erweiterungen vorgesehen; Erreger FINAL verwendet sie nicht. Die Entfernung ist nicht für den Display-Reset allein erforderlich. |
| Reset-Sequenz | GPIO5 als Open-Drain-Ausgang: 50 ms LOW; anschließend HIGH = hochohmige Freigabe, 150 ms warten; erst danach Initialisierung des NV3041A. |

Sicherheit und Kontrolle: Alle Versorgungen und USB trennen, ESD-Schutz verwenden. Vor dem Löten Bestückungsaufdruck und Leiterplattenrevision mit der tatsächlich verwendeten Platine abgleichen; keine Bauteile allein anhand eines ähnlich aussehenden Moduls entfernen. Vor dem Einschalten Durchgang der neuen Leitung, keine Kurzschlüsse gegen 3,3 V/GND und entfernten R25 prüfen. Diese Beschreibung ist ein Netzplan, keine positionsgenaue Lötfotografie. Bei anderen Revisionen muss der RSTI-Knoten separat verifiziert werden.

Quellen: Anwenderbestätigung vom 13.11.2026 zur gemeinsamen JC-Platine; FINAL PINS_JC4827W543.h (Reset-GPIO, Zeiten, RC-Netzwerk) und Board.cpp (Open-Drain-Reset vor sGfx->begin). Keine neue Hardwareprüfung dieser Dokumentationsrevision.


## Hardware modification | JC4827W543

Erreger firmware assumes the modified JC4827W543 board. The controlled reset targets the NV3041A display controller, not the ESP32-S3 or GT911. The following modification of the shared JC board was described and confirmed by the user on 13 Nov 2026. The reset function is enabled in FINAL source.

```text
GPIO5 -- 220 ohm -- RSTI (R10/C35)
```

| Part | Modification |
|---|---|
| R25 | Remove to free GPIO5. |
| Reset wire | Connect GPIO5 via a 220 Ω series resistor to RSTI, at the common junction of R10 and C35. |
| RC network | Retain the existing 10 kΩ pull-up to 3.3 V and 1 µF capacitor to GND (firmware hardware note). |
| R20, R21, R22, R23 | Removed to free additional GPIOs. GPIO41/42 are reserved for possible future extensions; Erreger FINAL does not use them. Their removal is not required for display reset alone. |
| Reset sequence | GPIO5 open-drain: LOW for 50 ms; HIGH releases the line, wait 150 ms; only then initialize NV3041A. |

Safety and checks: Disconnect all power and USB, use ESD precautions. Verify component markings and board revision against the actual board before soldering; do not remove parts based on a similar-looking module. Before power-up, check continuity, shorts to 3.3 V/GND and removal of R25. This is a net-level description, not a positional soldering photograph. Verify the RSTI node independently on other board revisions.

Sources: user confirmation of the shared JC board on 13 Nov 2026; FINAL PINS_JC4827W543.h (GPIO, timings, RC network) and Board.cpp (open-drain reset before sGfx->begin). No new hardware test for this documentation revision.

### Bildreferenz zur JC4827W543-Hardwaremodifikation

Die folgenden vier vom Anwender bereitgestellten Referenzabbildungen stammen aus dem RealTimeAudioLab-Repository der gemeinsam verwendeten JC-Hardwareplattform. Die Detailbilder sind annotierte Platinenansichten, keine fotografische Bestätigung jeder ausgeführten Lötstelle. Für Erreger gilt: R25 entfernen, GPIO5 über 220 Ω mit RSTI (R10/C35) verbinden; R10 und C35 bleiben bestückt. Die Entfernung R20–R23 dient der GPIO-Erweiterung und ist für Erreger nicht erforderlich. Vor dem Umbau die konkrete Platinenrevision und die Netze prüfen.

![Vorderseite – JC4827W543 mit 480 × 272 Display](../images/hardware/JC4827W543_Front.jpg)

*Vorderseite – JC4827W543 mit 480 × 272 Display; Hersteller-Demo, keine Erreger-GUI.*

![Rückseite – Orientierung auf der Platine](../images/hardware/JC4827W543_Rear.jpg)

*Rückseite – Orientierung auf der Platine.*

![Display-Reset – markierte Verbindung GPIO5 über 220 Ω zum RSTI-Knoten R10/C35](../images/hardware/JC4827W543_GPIO5_RSTI_Mod.jpg)

*Display-Reset – markierte Verbindung GPIO5 über 220 Ω zum RSTI-Knoten R10/C35.*

![Gesamtübersicht der Modifikation – markierte Positionen R20–R23, R25 und Reset-Verbindung](../images/hardware/JC4827W543_GPIO_Expansion_Mod.jpg)

*Gesamtübersicht der Modifikation – markierte Positionen R20–R23, R25 und Reset-Verbindung.*

Bildquelle: [RealTimeAudioLab – gemeinsame JC4827W543-Hardwareplattform / shared hardware platform](https://github.com/RealTimeAudioLab/RTAL-EAI-016-MioSaurus-Synthesizer/tree/main/images/hardware).


### JC4827W543 hardware modification image reference

The four user-supplied reference images below are from the RealTimeAudioLab repository for the shared JC hardware platform. The detail images are annotated PCB views, not photographic proof of each completed solder joint. For Erreger, remove R25 and connect GPIO5 through 220 Ω to RSTI (R10/C35); retain R10 and C35. Removal of R20–R23 is for GPIO expansion and is not required by Erreger. Verify the actual PCB revision and nets before modification.

![Front view – JC4827W543 with 480 × 272 display](../images/hardware/JC4827W543_Front.jpg)

*Front view – JC4827W543 with 480 × 272 display; module demo, not the Erreger GUI.*

![Rear view – PCB orientation](../images/hardware/JC4827W543_Rear.jpg)

*Rear view – PCB orientation.*

![Display reset – annotated GPIO5 connection through 220 Ω to the RSTI node at R10/C35](../images/hardware/JC4827W543_GPIO5_RSTI_Mod.jpg)

*Display reset – annotated GPIO5 connection through 220 Ω to the RSTI node at R10/C35.*

![Modification overview – annotated locations of R20–R23, R25 and the reset connection](../images/hardware/JC4827W543_GPIO_Expansion_Mod.jpg)

*Modification overview – annotated locations of R20–R23, R25 and the reset connection.*

Image source: [RealTimeAudioLab – gemeinsame JC4827W543-Hardwareplattform / shared hardware platform](https://github.com/RealTimeAudioLab/RTAL-EAI-016-MioSaurus-Synthesizer/tree/main/images/hardware).



## GUI: Preset-Auswahl / Preset selection

[Vollständige GUI-Referenz / Complete illustrated GUI reference](../images/README.md) (36 photos).

Beispielwerte / Example values, not factory defaults.

### PRESETS
![PRESETS](../images/gui/33_presets.jpg)

### MAIN
![MAIN](../images/gui/01_main.jpg)


[Teaser-Galerie / Teaser gallery](../images/TEASER_GALLERY.md) — visual identity and historical preview.
