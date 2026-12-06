<!-- Documentation Rev. 5 | 2026-12-06 -->
# RealTimeAudioLab Erreger — V1.0.1 FINAL

ESP32-S3 touch synthesizer based on InfeKt-FM1 v1.19.8 by J0KERPACK. V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files. No new sound or MIDI functionality. USB MIDI Device (bidirectional, TinyUSB) only; no USB MIDI Host.

## Build
Open RTAL_ERREGER_V1_0_1/RTAL_ERREGER_V1_0_1.ino. Arduino IDE 2.3.10, Arduino ESP32 3.3.11, ESP32S3 Dev Module, 4 MB flash, Huge APP, OPI PSRAM, CPU 240 MHz; LVGL 8.4.0, Arduino_GFX 1.6.7, TAMC_GT911 1.0.2. USB Device: USB-OTG (TinyUSB), USB CDC On Boot Disabled for release (optional Enabled for diagnostics/upload); Core Debug Level None; DIN-only: retain Hardware CDC/JTAG. Native USB required for USB MIDI. PCM5102A BCLK16/LRCK15/DOUT7; DIN RX17/TX18, suitable MIDI current-loop driver. 32 kHz / 256 frames / 6 slots, no audio-architecture change.

## Hardware and build notes

See [hardware status and pin reference](../schematic/README.md). The shared schematic V1.0.1 is included as a development reference, not electrically qualified. There is no PCM1808 audio input in FINAL. Use the actual 4 MB flash hardware profile and suitable MIDI circuitry.

## ARP HOLD
A fully released old chord is replaced by the next chord without sy_all_off, preserving gate, pending step, rhythm/pattern index and swing phase. Existing generated note(s) finish on their planned grid; no new unscheduled attack. CHORD mode still deliberately plays all notes at scheduled steps. Overlapping physically held keys extend the latch as before. CC120/123 still clear everything. PLAYED starts on first played note in synchronized transport; original free-running behavior retained.

## Transport
INT with CLOCK OUT off: original key-triggered local ARP, no transport gating. INT with CLOCK OUT on: START sends FA and first F8, resets local ARP phase and note/pattern cursor; STOP sends FC, releases generated notes, retains chord and phase; CONTINUE sends FB and resumes. No automatic START at boot. Phase position is 64-bit Q16 MIDI ticks; MIDI scheduler and local ARP use common elapsed phase, shared atomically at block boundaries. EXT waits for first F8 after FA, follows selected clock input and interpolates between ticks; FC stops even if clock ticks continue; FB resumes retained local phase. Clock timeout stops ARP; after explicit transport, issue new FA/FB after dropout. A fresh chord entered while running waits for the next regular grid boundary (swing pair boundary); rhythm patterns begin on that grid, not a reconstructed absolute pattern song position. No SPP or SysEx, no claim of sample-exact DAC/DAW phase lock. Audio block 8 ms, DMA queue, UART/USB latency and jitter remain. Late tick counters retained. Verify start, continue, stop, chord changes, all divisions, swing, tempo changes and real DIN/USB timing on hardware. 

## Release configuration / Release-Konfiguration

```cpp
#define RTAL_SERIAL_DEBUG  0
#define RTAL_DSP_PROFILING 0
```

Edit `rtal_release_config.h` and rebuild to change the mode. `0/0` is the release default, `1/0` basic serial diagnostics, `1/1` full diagnostics, `0/1` internal profiling without serial output. With profiling off, `SY_PROF` is undefined. Static dual-core split, block deadline checks, internal error counters, meter/CLIP, DIN MIDI (`Serial1`) and native USB MIDI Device remain active. Core/ROM/library output is not controlled by these switches. Core Debug Level: None; USB CDC On Boot: Disabled for release, optional for diagnosis/upload. No measured target performance improvement is claimed.

In `rtal_release_config.h` ändern und neu kompilieren: `0/0` Release, `1/0` Basisdiagnose, `1/1` vollständige Diagnose, `0/1` internes Profiling ohne Serial-Ausgabe. Bei deaktiviertem Profiling bleibt `SY_PROF` undefiniert. Statische Dual-Core-Aufteilung, Blockfristprüfung, interne Fehlerzähler, Pegel/CLIP, DIN-MIDI (`Serial1`) und natives USB-MIDI Device bleiben aktiv. ROM-, Core- und Bibliotheksmeldungen sind davon nicht zwingend betroffen. Core Debug Level: None; USB CDC On Boot: Disabled im Release, optional zur Diagnose/zum Upload. Eine gemessene Performance-Steigerung wird nicht behauptet.

## SD and library
Existing A/B/U, WAVES and MIDI.bin unchanged; ERR2/ERR1/raw and ERM3/2/1 readers unchanged. Only the [RTAL USER 128 package](../sd_card_content/RTAL_USER_128.ZIP) is included in this repository; A/B and nine WAVES are supported but not distributed. Existing lawfully obtained local full libraries remain compatible. Original assets are linked only: [official upstream download and format requirements](../sd_card_content/ORIGINAL_DOWNLOAD.md). The firmware has no onboard SysEx bank importer; use the [offline SD Card Builder V1.0.0 FINAL](../tools/SD_CARD_BUILDER/README.md) on your PC to generate the full local library from the two input ZIPs. See [SD notes](../sd_card_content/README_PRESETS.md). Back up before copying; do not overwrite personal sounds unintentionally. Original sound/wave redistribution permission must be obtained separately before public distribution. 

## Validation and license
See [VALIDATION](../VALIDATION/README.md) for the historical RC2 host results and the FINAL check report. V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files. No compiled BIN is included. No separate performance benchmark. Original GPL-3.0-only license and attribution preserved; see [LICENSE](../LICENSE) and [UPSTREAM](../UPSTREAM/README.md). Original project: https://github.com/j0kerpack/InfeKt-FM1 . The original factory patches/waves are not part of the firmware source license; consult their authors before redistribution.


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



## Erreger GUI — illustrated reference

[Vollständige GUI-Referenz / Complete illustrated GUI reference](../images/README.md) (36 photos).

Beispielwerte / Example values, not factory defaults.

### MAIN
![MAIN](../images/gui/01_main.jpg)

### OSC 1
![OSC 1](../images/gui/02_osc_1.jpg)

### MX 1/4
![MX 1/4](../images/gui/20_mx_1_4.jpg)

### SHIMMER
![SHIMMER](../images/gui/32_shimmer.jpg)


[Teaser-Galerie / Teaser gallery](../images/TEASER_GALLERY.md) — visual identity and historical preview.
