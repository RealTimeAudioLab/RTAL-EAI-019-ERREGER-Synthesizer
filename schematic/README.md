# RealTimeAudioLab Erreger — Hardware & Schematic

**Firmware: V1.0.0 FINAL · Platform schematic: V1.0.1 · Hardware modification: Rev. 1.0**

[English](#english) · [Deutsch](#deutsch)

> [!IMPORTANT]
> The supplied schematic is a shared RTAL development reference, not a fully electrically qualified production or universal build schematic. Read the hardware modification note and the electrical review items below before wiring or powering the hardware.
>
> Der beigefügte Schaltplan ist eine gemeinsame RTAL-Entwicklungsreferenz, keine vollständig elektrisch qualifizierte Serien- oder allgemeingültige Nachbauschaltung. Vor Verdrahtung und Inbetriebnahme die Hardware-Modifikation und die offenen Prüfpunkte beachten.

## Documents / Dokumente

| File / Datei | Content / Inhalt |
| --- | --- |
| [RTAL Schematic V1.0.1 (PDF)](RTAL_Schematic_V1.0.1.pdf) | 2 pages: system wiring, PCM5102A, optional PCM1808, serial MIDI and USB; alternative MIDI input circuits and MIDI output. / 2 Seiten: Systemverdrahtung, Audio, MIDI und USB. |
| [JC4827W543 Hardware Modification — EN (PDF)](RTAL_JC4827W543_HARDWARE_MODIFICATION_EN.pdf) | 6 pages: motivation, reset circuit, board illustrations, GPIO expansion, firmware sequence and acceptance checks. |
| [JC4827W543 Hardware-Modifikation — DE (PDF)](RTAL_JC4827W543_HARDWARE_MODIFICATION_DE.pdf) | 6 Seiten: Fehlerbild, Reset-Schaltung, Platinenansichten, GPIO-Erweiterung, Firmwaresequenz und Abnahme. |

## English

### 1. Platform and schematic scope

Erreger uses the modified JC4827W543 ESP32-S3 board with a 480 × 272 NV3041A QSPI display, GT911 capacitive touch, microSD storage and an external PCM5102A I²S stereo DAC. The platform drawing on page 1 shows the module connections, a 220 Ω display-reset link, external MIDI circuitry and native USB MIDI. The optional PCM1808 ADC is a shared-platform extension only; Erreger V1.0.0 does not implement audio input. Page 2 shows two alternative optocoupler-based MIDI input circuits (6N138 and PC900), and a 3.3 V MIDI output circuit. Do not connect both receivers to the same RX pin simultaneously.

### 2. Firmware pin assignment

| Signal | ESP32-S3 GPIO | Erreger V1.0.0 |
| --- | --- | --- |
| PCM5102A BCLK | 16 | I²S bit clock |
| PCM5102A LRCK / WS | 15 | I²S word select |
| PCM5102A DIN | 7 | Audio data from ESP32-S3 |
| MIDI IN / UART RX | 17 | 31,250 baud, 8N1; isolated receiver required |
| MIDI OUT / UART TX | 18 | 31,250 baud, 8N1; appropriate current-loop driver required |
| LCD RSTI | 5 | Via 220 Ω, open-drain |
| LCD CS / CLK / D0–D3 | 45 / 47 / 21, 48, 40, 39 | On-board QSPI |
| LCD backlight | 1 | On-board |
| GT911 SDA / SCL / INT / RESET | 8 / 4 / 3 / 38 | On-board |
| SD SCK / MISO / MOSI / CS | 12 / 13 / 11 / 10 | On-board SPI |
| GPIO41 / GPIO42 | 41 / 42 | Reserved, not used by Erreger FINAL |
| PCM1808 data input / I²S MCLK | — | Not configured (`I2S_GPIO_UNUSED`) |

Firmware reference: `firmware/RTAL_ERREGER_V1_0_0_FINAL/PINS_JC4827W543.h`, `Board.cpp` and `RTAL_ERREGER_V1_0_0_FINAL.ino`. Audio: 32 kHz, 256 frames, 32-bit I²S. Build reference: Arduino IDE 2.3.10, Arduino-ESP32 3.3.11. Native USB MIDI Device only; USB MIDI Host and USB audio are not provided by this firmware.

### 3. Why the JC board was modified

Several RTAL applications showed intermittent display startup failures: coloured stripes, turquoise/black areas or a square with a cross. Audio and MIDI could continue running. Software initialization changes and restarts alone did not reliably resolve the issue. The original passive R10/C35 reset network does not necessarily reset the display controller when the ESP32-S3 restarts. A firmware-controlled reset provides a defined starting condition. The precise internal NV3041A fault state was not measured, but the modification was confirmed working on the development module on 13 November 2026.

**Modification A — required for the Erreger reference hardware:** remove R25 to release GPIO5, connect GPIO5 through 220 Ω to the RSTI junction of R10/C35, and retain R10 (10 kΩ to 3.3 V) and C35 (1 µF to GND). Their nominal charging time constant is 10 ms. The firmware pulls GPIO5 LOW in open-drain mode for 50 ms, releases it for 150 ms, then initializes the display. The release is high impedance; R10 charges C35. Do not confuse this with the ESP32 or GT911 reset. These are RTAL reference timings, not guaranteed limits for every board.

**Modification B — optional expansion:** removal of R20–R23 frees GPIO41/42 for future communication with additional controllers. This is separate from modification A and is not required for Erreger's display reset. Erreger does not currently use these GPIOs. The board illustrations show locations and intended nets, not proof of actual solder joints.

### 4. Electrical review before construction

| Area | Review requirement |
| --- | --- |
| PCM5102A | Verify the specific breakout's power input, onboard regulator, mode straps and 3.3 V logic compatibility. The drawing shows a 5 V supply input; do not assume every PCM5102A module accepts 5 V. Use a suitable line-level destination. |
| PCM1808 | Optional drawing only; leave disconnected for Erreger. Its data input and MCLK are not configured, and the drawing still contains a TBD connection. |
| MIDI IN (6N138) | Page 2 shows pin 8 supplied at 3.3 V, a 470 Ω output pull-up and a 10 kΩ base resistor. Some 6N138 datasheets specify key characteristics at 4.5–5 V, so 3.3 V operation is not universally guaranteed. Check the exact manufacturer's data and verify receiver timing, current and logic levels on the bench. |
| MIDI IN (PC900) | Alternative receiver on page 2. Check exact PC900 variant, pinout against the device datasheet (the drawing's output labels must not be used as a pin-number reference), supply, 220 Ω pull-up, input polarity and signal timing. |
| DIN MIDI isolation | Verify connector pin numbering from the actual connector view, receiver isolation and shield treatment; do not tie the incoming MIDI signal return to local ground across the optocoupler barrier. |
| MIDI OUT | Page 2 shows 33 Ω on the 3.3 V feed and 10 Ω on the GPIO18 path. These nominal values match the 3.3 V variant of CA-033; they do not prove the direct GPIO driver is compliant. Verify output driver, current, short-circuit tolerance, resistor power ratings and connector pinout. |
| Power | Verify the actual module's USB/external 5 V power path. Do not simultaneously connect power sources until backfeed and current limits are addressed. Never apply 5 V to an ESP32-S3 signal GPIO. |
| Board revisions | Confirm component markings and intended RSTI net on the actual board. Disconnect USB, power and battery before soldering; use ESD precautions. Check for bridges, shorts and damaged pads before power-up. |

### 5. Acceptance checklist

- [ ] Board revision, module pinouts and power paths checked.
- [ ] R25 removed; reset link and resistor value checked; R10/C35 retained.
- [ ] R20–R23 removal only if needed for expansion.
- [ ] No unintended shorts; power-up with suitable current limitation.
- [ ] Repeated cold boots and warm ESP32 restarts produce a correct display; verify touch.
- [ ] Check I²S audio and DIN/USB MIDI separately; confirm receiver waveform at 31,250 baud and valid 3.3 V GPIO levels.
- [ ] Document component variants, measurements and actual firmware build before calling the full schematic electrically qualified.

## Deutsch

### 1. Plattform und Geltungsbereich

Erreger nutzt das modifizierte JC4827W543-Modul mit ESP32-S3, NV3041A-QSPI-Display (480 × 272 Pixel), GT911-Touch, microSD und externem PCM5102A-I²S-Stereo-DAC. Seite 1 des Schaltplans zeigt die Systemverdrahtung, die 220-Ω-Reset-Verbindung, die serielle MIDI-Anbindung und natives USB-MIDI. Der optionale PCM1808-ADC gehört zur gemeinsamen RTAL-Plattform; Erreger V1.0.0 unterstützt keinen Audioeingang. Seite 2 zeigt zwei alternative optisch getrennte MIDI-Eingänge (6N138 oder PC900) und einen 3,3-V-MIDI-Ausgang. Beide Eingangsvarianten nicht gleichzeitig an RX anschließen.

### 2. Anschlussbelegung der Firmware

| Signal | ESP32-S3 GPIO | Erreger V1.0.0 |
| --- | --- | --- |
| PCM5102A BCLK | 16 | I²S-Bittakt |
| PCM5102A LRCK / WS | 15 | I²S-Kanaltakt |
| PCM5102A DIN | 7 | Audiodaten vom ESP32-S3 |
| MIDI IN / UART RX | 17 | 31.250 Baud, 8N1; optisch getrennter Empfänger |
| MIDI OUT / UART TX | 18 | 31.250 Baud, 8N1; geeigneter Stromschleifentreiber |
| LCD RSTI | 5 | Über 220 Ω, Open Drain |
| LCD CS / CLK / D0–D3 | 45 / 47 / 21, 48, 40, 39 | QSPI auf der Platine |
| LCD-Hintergrundbeleuchtung | 1 | Auf der Platine |
| GT911 SDA / SCL / INT / RESET | 8 / 4 / 3 / 38 | Auf der Platine |
| SD SCK / MISO / MOSI / CS | 12 / 13 / 11 / 10 | SPI auf der Platine |
| GPIO41 / GPIO42 | 41 / 42 | Reserviert; von Erreger FINAL nicht verwendet |
| PCM1808-Dateneingang / I²S-MCLK | — | Nicht konfiguriert (`I2S_GPIO_UNUSED`) |

Quellreferenz: `firmware/RTAL_ERREGER_V1_0_0_FINAL/PINS_JC4827W543.h`, `Board.cpp` und `RTAL_ERREGER_V1_0_0_FINAL.ino`. Audio: 32 kHz, 256 Frames, 32-Bit-I²S. Build-Referenz: Arduino IDE 2.3.10, Arduino-ESP32 3.3.11. Natives USB-MIDI Device; kein USB-MIDI Host und kein USB-Audio in dieser Firmware.

### 3. Warum das JC-Modul modifiziert wurde

Bei mehreren RTAL-Anwendungen traten sporadische Display-Startfehler auf: Farbstreifen, türkise oder schwarze Flächen und ein Quadrat mit einem Kreuz. MIDI und Audio konnten dabei weiter funktionieren. Neustarts und Änderungen der Softwareinitialisierung allein brachten keine zuverlässige Abhilfe. Das ursprüngliche passive RC-Netzwerk R10/C35 setzt den Displaycontroller bei einem Neustart des ESP32-S3 nicht zwingend erneut zurück. Ein von der Firmware kontrollierter Reset schafft einen definierten Ausgangszustand. Der genaue interne Fehlerzustand des NV3041A wurde nicht messtechnisch nachgewiesen; die Funktion des Umbaus am Entwicklungsmodul wurde am 13.11.2026 bestätigt.

**Umbau A — erforderlich für die Erreger-Referenzhardware:** R25 entfernen, GPIO5 über 220 Ω mit RSTI am gemeinsamen Knoten R10/C35 verbinden. R10 (10 kΩ nach 3,3 V) und C35 (1 µF nach GND) bleiben bestückt. Die nominelle Ladezeitkonstante beträgt 10 ms. Die Firmware zieht GPIO5 als Open-Drain-Ausgang 50 ms auf LOW, gibt die Leitung anschließend für 150 ms frei und initialisiert erst danach das Display. Bei Freigabe ist der GPIO hochohmig; R10 lädt C35. Dieser Reset ist vom ESP32- und GT911-Reset zu unterscheiden. Die Zeiten sind RTAL-Referenzwerte, keine allgemeine Garantie für alle Platinenrevisionen.

**Umbau B — optionale Erweiterung:** R20–R23 wurden entfernt, um GPIO41/42 für zukünftige Mehrprozessorsysteme freizugeben. Dies ist unabhängig vom Display-Reset; Erreger nutzt die beiden GPIOs derzeit nicht. Die annotierten Platinenbilder zeigen Positionen und vorgesehene Netze, keinen Nachweis tatsächlich verlöteter Anschlüsse.

### 4. Offene elektrische Prüfpunkte vor dem Nachbau

| Bereich | Was zu prüfen ist |
| --- | --- |
| PCM5102A | Versorgungseingang, Spannungsregler, Konfigurationsbrücken und 3,3-V-Logik des konkreten Breakout-Moduls prüfen. Der Plan zeigt 5 V am Versorgungseingang; nicht jedes Modul verträgt dort 5 V. Line-Ausgang an geeigneten Eingang anschließen. |
| PCM1808 | Optionale Plattformdarstellung; für Erreger nicht anschließen. Dateneingang und MCLK sind nicht konfiguriert, und der Plan enthält einen offenen TBD-Anschluss. |
| MIDI IN (6N138) | Seite 2 zeigt 3,3 V an Pin 8, 470 Ω Pull-up und 10 kΩ Basiswiderstand. Bei manchen Varianten sind wesentliche Daten bei 4,5–5 V spezifiziert. Ein Betrieb mit 3,3 V ist nicht pauschal abgesichert. Exaktes Herstellerdatenblatt, Strom, Pegel und Signalflanken prüfen. |
| MIDI IN (PC900) | Alternative auf Seite 2. Konkrete Variante, Pinbelegung anhand des Datenblatts (die Ausgangsbezeichnungen im Bild sind keine Pinnummernreferenz), Versorgung, 220-Ω-Pull-up, Polarität und Signalzeiten prüfen. |
| DIN-MIDI-Isolation | Steckeransicht, Pinnummerierung, galvanische Trennung und Schirmführung prüfen; eingehenden MIDI-Signalrückleiter nicht über die Optokoppler-Trennstrecke mit lokaler Masse verbinden. |
| MIDI OUT | 33 Ω an der 3,3-V-Zuführung und 10 Ω am GPIO18-Pfad entsprechen den nominellen Werten der 3,3-V-Variante von CA-033. Daraus folgt keine Freigabe des direkten GPIO-Treibers. Treiber, Strom, Kurzschlussfestigkeit, Widerstandsbelastbarkeit und DIN-Pinbelegung prüfen. |
| Versorgung | Strompfad USB/externe 5 V anhand der Platinenrevision klären. Keine gleichzeitige Einspeisung ohne geprüften Rückspeiseschutz und Stromgrenzen. Keine 5 V auf Signal-GPIOs des ESP32-S3. |
| Platinenrevision | Bauteilaufdruck und RSTI-Netz vor dem Umbau verifizieren. USB, externe Versorgung und Akku trennen; ESD-Schutz, Kontrolle auf Lötbrücken, Kurzschlüsse und Pad-Schäden. |

### 5. Empfohlene Abnahme

- [ ] Platinenrevision, Modul-Pinbelegung und Versorgungswege überprüft.
- [ ] R25 entfernt, Reset-Verbindung und Widerstand geprüft, R10/C35 erhalten.
- [ ] R20–R23 nur bei benötigter Erweiterung entfernt.
- [ ] Keine unbeabsichtigten Kurzschlüsse; Inbetriebnahme mit geeigneter Strombegrenzung.
- [ ] Wiederholte Kalt- und Warmstarts mit korrektem Display; Touch prüfen.
- [ ] I²S-Audio, DIN- und USB-MIDI separat prüfen; MIDI-RX-Signal bei 31.250 Baud und gültige 3,3-V-Pegel kontrollieren.
- [ ] Bauteilvarianten, Messergebnisse und Firmware-Build dokumentieren, bevor der vollständige Schaltplan als elektrisch qualifiziert bezeichnet wird.

## Reference sources / Referenzen

- The three local PDFs above / die drei oben verlinkten lokalen PDFs.
- Erreger V1.0.0 FINAL source, pin definitions and board initialization / Firmware-Quellcode.
- [MIDI Association — 5 Pin DIN Electrical Specs (CA-033)](https://midi.org/5-pin-din-electrical-specs).
- [Toshiba 6N138/6N139 datasheet](https://toshiba.semicon-storage.com/info/6N138_datasheet_en_20190610.pdf?did=16805&prodName=6N138) — example only; check actual part manufacturer / Beispiel, konkreten Hersteller prüfen.

## Status, credits and rights / Status, Herkunft und Rechte

The three PDF files retain their original revision and contents. This README adds Erreger-specific scope and open electrical review items; it does not change the schematic, qualify new hardware or claim MIDI compliance. The firmware remains V1.0.0 FINAL. The shared JC hardware modification is documented independently of the synthesizer. Rights to board/module illustrations and any third-party schematic excerpts must be confirmed before public redistribution; attribution is not a substitute for permission. No new asset license is granted by this README.

Die drei PDFs behalten ihre ursprüngliche Revision und ihren Inhalt. Diese README ergänzt den Erreger-spezifischen Geltungsbereich und offene elektrische Prüfpunkte. Sie ändert den Schaltplan nicht, ersetzt keine Messungen und behauptet keine MIDI-Konformitätsfreigabe. Die Firmware bleibt V1.0.0 FINAL. Die gemeinsame JC-Modifikation ist projektübergreifend dokumentiert. Weitergaberechte an Modulbildern und gegebenenfalls übernommenen Schaltungsausschnitten sind vor öffentlicher Verbreitung zu klären; Quellenangaben ersetzen keine Erlaubnis. Diese README vergibt keine neue Asset-Lizenz.

**RealTimeAudioLab · 2026 · Embedded Audio Engineering**
