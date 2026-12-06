# RealTimeAudioLab Erreger

### Fortschrittlicher Virtual-Analog-, Wavetable- und FM-Synthesizer für ESP32-S3

![Release](https://img.shields.io/badge/release-V1.0.1_FINAL-blue) ![Platform](https://img.shields.io/badge/platform-ESP32--S3-blue) ![Audio](https://img.shields.io/badge/audio-32_kHz%2F256_frames-blue) ![Polyphony](https://img.shields.io/badge/voices-6-brightgreen)

[English](README.md) · [GUI reference](images/README.md) · [Teaser gallery](images/TEASER_GALLERY.md) · [Documentation](docs/README.md)

![Erreger 2026](images/teaser/erreger-startup.jpg)

**Ein eigenständiges Instrument für lebendige Wavetable-Texturen, FM-Klänge, expressive Leads und räumliche Shimmer-Flächen.**

Erreger portiert ausgewählte Teile der InfeKt-FM1 V1.19.8 Syntheseengine von **j0kerpack** auf die RTAL ESP32-S3-Plattform und erweitert sie durch eine native Touch-Oberfläche, Echtzeitintegration, MIDI-Performance und eigene Klangbibliotheken. Es ist keine Original-FM-1-Firmware und kein offizielles Access-Virus-Produkt.

## V1.0.1 FINAL — RELEASE MODE & DSP EFFICIENCY

V1.0.1 RELEASE MODE wurde am 06.12.2026 vom Anwender auf Hardware bestätigt (Gesamtbestätigung; keine Einzelprotokolle oder gemessene Beschleunigung). FINAL enthält dieselben 51 Sketch-Dateien.

```cpp
#define RTAL_SERIAL_DEBUG  0
#define RTAL_DSP_PROFILING 0
```

In `rtal_release_config.h` ändern und neu kompilieren: `0/0` Release, `1/0` Basisdiagnose, `1/1` vollständige Diagnose, `0/1` internes Profiling ohne Serial-Ausgabe. Bei deaktiviertem Profiling bleibt `SY_PROF` undefiniert. Statische Dual-Core-Aufteilung, Blockfristprüfung, interne Fehlerzähler, Pegel/CLIP, DIN-MIDI (`Serial1`) und natives USB-MIDI Device bleiben aktiv. ROM-, Core- und Bibliotheksmeldungen sind davon nicht zwingend betroffen. Core Debug Level: None; USB CDC On Boot: Disabled im Release, optional zur Diagnose/zum Upload. Eine gemessene Performance-Steigerung wird nicht behauptet.

[Release notes](RELEASE_NOTES.md) · [Firmware / Build](firmware/README.md) · [Validation](VALIDATION/RESULTS.md)

## Design und Sounddemo

![Gehäusevorschau](images/teaser/erreger-enclosure.jpg)

*Gehäuse-Designvorschau; die physische Reglerbelegung ist nicht spezifiziert.*

Sounddemo aus dem bisherigen GitHub-Teaser:

https://github.com/user-attachments/assets/b95629f8-60cc-425b-96e1-e71230a4c7c6

## Klangarchitektur und RTAL-Erweiterungen

| Bereich | V1.0.1 FINAL |
|---|---|
| Synthese | Drei Oszillatorbereiche, Wellenform-/Wavetable-Auswahl, Shape, FM/Sync, MIX und OSC MOD |
| Filter | Zwei Filter, flexibles Routing, Amplituden- und Filterhüllkurven |
| Modulation | Drei LFOs, sechs Matrix-Slots, Voice-/Unison-Funktionen |
| Effekte | Delay/Reverb, Chorus, Phaser, Distortion/Boost, EQ, Shimmer mit eigenen RTAL-Erweiterungen |
| Performance | ARP HOLD, Swing, interne/externe Clock und gemeinsame MIDI-Clock-Phase |
| MIDI | DIN IN/OUT/THRU und bidirektionales USB-MIDI Device; kein USB Host; 30 Default-CCs, 192 Learn-Ziele |
| GUI | 37 Seiten, 249 Bedieneinträge, grafische Vorschauen, Long-Press-Hilfe |
| Presets | 128 RTAL-USER-Sounds enthalten; 256 Factory-Slots und 9 externe Wavetable-Slots unterstützt (Dateien nicht enthalten) |
| Echtzeit | 32 kHz, 256 Frames, 6 Stimmen, statische Dual-Core-Aufteilung, DSP-Zustände in SRAM, FX in PSRAM |

Die Synthesegrundlagen stammen aus dem Upstream-Projekt; RTAL beansprucht nicht, dessen FM-, Filter-, Wavetable- und Modulationskonzepte erfunden zu haben. Eigene Beiträge sind insbesondere die Portierung, Echtzeitarchitektur, Touch-GUI, SD- und MIDI-Integration, Clock- und HOLD-Erweiterungen, Shimmer-Integration und Soundbibliothek.

## SD-Karte vollständig erstellen — SD CARD BUILDER V1.0.0 FINAL

**[SD Card Builder – Anleitung und Quellcode](tools/SD_CARD_BUILDER/README.md)** · [Builder ZIP herunterladen](tools/RTAL_Erreger_SD_Card_Builder_V1_0_0_FINAL.zip) · [Original-Installer 1.19.8 (ZIP)](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip) · [RTAL USER 128 ZIP](sd_card_content/RTAL_USER_128.ZIP)

1. Erreger-Firmware nach [Build-Anleitung](firmware/README.md) installieren.
2. Den offiziellen **Installer package V1.19.8** von [J0KERPACK](https://j0kerpack.github.io/InfeKt-FM1/) und das USER-ZIP herunterladen. Beide ZIPs geschlossen lassen. Die einzelne FM-1-Firmware enthält die Klangdaten nicht; niemals auf Erreger flashen.
3. Unter Windows Python 3.12+ inklusive Tk installieren, den Builder-Ordner öffnen und `Start_SD_Builder.cmd` ausführen. Alternativ `Build_Windows_EXE.cmd` verwenden (Internet für PyInstaller nötig; keine fertige EXE enthalten).
4. Beide ZIPs, PC-Ausgabeordner und optional SD-Kartenwurzel auswählen, lokale Nutzungsberechtigung bestätigen und **BUILD SD CARD** drücken. Vorhandene abweichende Dateien werden standardmäßig geschützt; Sicherung vor Schreibzugriffen.
5. 128 A + 128 B + 128 USER + 9 WAVES prüfen, SD-Karte sicher auswerfen und Erreger starten. Ohne SD-Ziel erzeugt der Builder einen lokalen Ordner und ein ZIP zum manuellen Kopieren.

Die 256 Original-Presets und neun externen Wellen werden **nicht** mit diesem Repository verteilt. Nur die 128 RTAL-USER-Klangrezepte sind enthalten. Der Builder verarbeitet die Originaldaten lokal, soweit dies zulässig ist. Keine Weitergabe der erzeugten Originaldaten ohne Erlaubnis. Bereits vorhandene rechtmäßig bezogene Erreger-SD-Daten bleiben kompatibel. [Details und Rechte](sd_card_content/ORIGINAL_DOWNLOAD.md). V0.1A wurde vom Anwender als funktionierend bestätigt; FINAL ändert nur Versionsbezeichnungen.

Vielen Dank an J0KERPACK, Manuel Schleis (Vengeance Sound), Alan Marcero und Sete. [Originalentwickler unterstützen](https://ko-fi.com/j0kerpack).

## Einstieg

[Build](firmware/README.md) · [USER 128 ZIP](sd_card_content/RTAL_USER_128.ZIP) · [SD-Installation](sd_card_content/README_PRESETS.md) · [Hardwarestatus](schematic/README.md) · [Validierung](VALIDATION/README.md) · [Lizenz](LICENSE) · [Credits und Herkunft](UPSTREAM/README.md) · [Release Notes](RELEASE_NOTES.md) · [Freigabecheckliste](RELEASE_CHECKLIST.md)

**Lieferumfang:** 128 RTAL-USER-Klangrezepte. Originaldaten ausschließlich über den oben genannten Originaldownload beziehen, soweit die Nutzung zulässig ist. [Asset-Rechte](sd_card_content/ASSET_RIGHTS.md). Schaltplan V1.0.1 als Entwicklungsreferenz, elektrische Prüfung offen; V1.0.1 insgesamt hardwarebestätigt.

## Aktuelle Bedienoberfläche

Die folgenden Aufnahmen gehören zur bereitgestellten FINAL-GUI. Angezeigte Werte sind Beispiele, keine Werkseinstellungen. 36 von 37 Seiten sind fotografiert; INFO bleibt textlich dokumentiert.

| MAIN | OSC 1 |
|---|---|
| ![MAIN](images/gui/01_main.jpg) | ![OSC 1](images/gui/02_osc_1.jpg) |
| **FM/SYNC** | **FILTER 1** |
| ![FM/SYNC](images/gui/05_fm_sync.jpg) | ![FILTER 1](images/gui/08_filter_1.jpg) |
| **LFO 1** | **MX 1/4** |
| ![LFO 1](images/gui/13_lfo_1.jpg) | ![MX](images/gui/20_mx_1_4.jpg) |
| **SHIMMER** | **PRESETS** |
| ![SHIMMER](images/gui/32_shimmer.jpg) | ![PRESETS](images/gui/33_presets.jpg) |

[36 GUI photographs / 36 GUI-Aufnahmen](images/README.md) · [Earlier teaser imagery / Frühere Teaserbilder](images/TEASER_GALLERY.md)

## Hardware und Modifikation

JC4827W543 (ESP32-S3, 480 × 272 NV3041A QSPI, GT911 Touch), 4 MB Flash, OPI PSRAM, PCM5102A und microSD. Der kontrollierte Display-Reset über GPIO5 (220 Ω zu RSTI am Knoten R10/C35, R25 entfernt) verbessert die Initialisierung bei MCU-Neustarts. R20–R23 wurden für die Erweiterungspins GPIO41/42 entfernt; diese Pins nutzt Erreger nicht. Platinenrevision vor dem Umbau prüfen.

| JC4827W543 | Reset / GPIO modification |
|---|---|
| ![Front](images/hardware/JC4827W543_Front.jpg) | ![Reset](images/hardware/JC4827W543_GPIO5_RSTI_Mod.jpg) |
| ![Rear](images/hardware/JC4827W543_Rear.jpg) | ![GPIO](images/hardware/JC4827W543_GPIO_Expansion_Mod.jpg) |

[Hardware DE](schematic/RTAL_JC4827W543_HARDWARE_MODIFICATION_DE.pdf) · [Hardware EN](schematic/RTAL_JC4827W543_HARDWARE_MODIFICATION_EN.pdf) · [Build and firmware notes](firmware/README.md) · [SD presets](sd_card_content/README_PRESETS.md)

## Validierung und Ausblick

V1.0.1 RELEASE MODE wurde am 06.12.2026 vom Anwender auf Hardware bestätigt (Gesamtbestätigung; keine Einzelprotokolle oder gemessene Beschleunigung). FINAL enthält dieselben 51 Sketch-Dateien. Die drei Host-Protokolle vom 05.12.2026 sind byteidentisch (je 586 Zeilen). Die Blockfrist von 8 ms ist keine gemessene End-to-End-Latenz. PC-Studio und eigene Factory-Sounds bleiben spätere Projekte.

## Herkunft und Lizenz

Danke an **j0kerpack** für [InfeKt-FM1](https://github.com/j0kerpack/InfeKt-FM1). Die ursprünglichen GPL-3.0-only Lizenz- und Herkunftshinweise bleiben im Firmwarepaket erhalten. Original-Factory-Presets und Wavetables unterliegen separaten Weitergaberechten; diese sind vor öffentlicher Verteilung zu klären. Die Teaserbilder dienen der Produktpräsentation und sind keine Hardwaremessungen.

**RealTimeAudioLab · 2026 — Embedded Audio Engineering & Sound Design**
