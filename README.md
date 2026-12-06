# RealTimeAudioLab Erreger

### Advanced Virtual Analog, Wavetable & FM Synthesizer for ESP32-S3

![Release](https://img.shields.io/badge/release-V1.0.1_FINAL-blue) ![Platform](https://img.shields.io/badge/platform-ESP32--S3-blue) ![Audio](https://img.shields.io/badge/audio-32_kHz%2F256_frames-blue) ![Polyphony](https://img.shields.io/badge/voices-6-brightgreen)

[Deutsch](README_DE.md) · [GUI reference](images/README.md) · [Teaser gallery](images/TEASER_GALLERY.md) · [Documentation](docs/README.md) · [SD Card Builder](tools/SD_CARD_BUILDER/README.md)

![Erreger 2026](images/teaser/erreger-startup.jpg)

**A dedicated embedded instrument for evolving wavetable textures, FM timbres, expressive leads and spacious shimmer pads.**

Erreger ports selected parts of **j0kerpack's InfeKt-FM1 V1.19.8** synthesis engine to the RTAL ESP32-S3 platform and extends it with a native touchscreen editor, real-time integration, MIDI performance features and an original sound library. It is not the original FM-1 firmware or an official Access Virus product.

## V1.0.1 FINAL — RELEASE MODE & DSP EFFICIENCY

V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files.

```cpp
#define RTAL_SERIAL_DEBUG  0
#define RTAL_DSP_PROFILING 0
```

Edit `rtal_release_config.h` and rebuild to change the mode. `0/0` is the release default, `1/0` basic serial diagnostics, `1/1` full diagnostics, `0/1` internal profiling without serial output. With profiling off, `SY_PROF` is undefined. Static dual-core split, block deadline checks, internal error counters, meter/CLIP, DIN MIDI (`Serial1`) and native USB MIDI Device remain active. Core/ROM/library output is not controlled by these switches. Core Debug Level: None; USB CDC On Boot: Disabled for release, optional for diagnosis/upload. No measured target performance improvement is claimed.

[Release notes](RELEASE_NOTES.md) · [Firmware / Build](firmware/README.md) · [Validation](VALIDATION/RESULTS.md)

## Design and sound demo

![Enclosure preview](images/teaser/erreger-enclosure.jpg)

*Enclosure design preview; physical control assignments are not specified.*

Sound demo from the previous GitHub teaser:

https://github.com/user-attachments/assets/299c03e1-a6ae-4385-99c5-c493957ba484

## Synthesis architecture and RTAL extensions

| Area | V1.0.1 FINAL |
|---|---|
| Synthesis | Three oscillator sections, waveform/wavetable selection, shape, FM/sync, MIX and OSC MOD |
| Filters | Dual filters, flexible routing, amplifier and filter envelopes |
| Modulation | Three LFOs, six matrix slots, voice/unison controls |
| Effects | Delay/reverb, chorus, phaser, distortion/boost, EQ, shimmer with RTAL extensions |
| Performance | ARP HOLD, swing, internal/external clock and shared MIDI clock phase |
| MIDI | DIN IN/OUT/THRU and bidirectional USB MIDI Device; no USB Host; 30 default CCs, 192 learn targets |
| GUI | 37 pages, 249 control entries, visual previews, long-press help |
| Presets | 128 RTAL USER sounds included; 256 factory slots and nine external wave slots supported (assets excluded) |
| Real-time | 32 kHz, 256 frames, six voices, static dual-core workload, DSP state in SRAM and FX in PSRAM |

The synthesis foundations originate upstream; RTAL does not claim to have invented its FM, filter, wavetable or modulation concepts. RTAL contributions include the port, real-time architecture, touch GUI, SD/MIDI integration, clock and HOLD extensions, shimmer integration and sound library.

## Build the complete SD card — SD CARD BUILDER V1.0.0 FINAL

**[SD Card Builder — instructions and source](tools/SD_CARD_BUILDER/README.md)** · [Download builder ZIP](tools/RTAL_Erreger_SD_Card_Builder_V1_0_0_FINAL.zip) · [Original installer 1.19.8 (ZIP)](https://j0kerpack.github.io/InfeKt-FM1/downloads/infekt-fm1_installer_1.19.8.zip) · [RTAL USER 128 ZIP](sd_card_content/RTAL_USER_128.ZIP)

1. Install Erreger using the [build guide](firmware/README.md).
2. Download the official **installer package V1.19.8** from [J0KERPACK](https://j0kerpack.github.io/InfeKt-FM1/) and the USER ZIP. Leave both ZIPs intact. The standalone FM-1 firmware lacks the sound assets; never flash it onto Erreger.
3. Install Python 3.12+ with Tk on Windows, open the builder folder and run `Start_SD_Builder.cmd`, or use `Build_Windows_EXE.cmd` (Internet needed for PyInstaller; no prebuilt EXE supplied).
4. Select both ZIPs, a PC output folder and optionally the SD card root. Confirm authorized local use and click **BUILD SD CARD**. Existing conflicting files are protected by default; backup precedes writes.
5. Verify 128 A + 128 B + 128 USER + 9 WAVES, safely eject the card and start Erreger. Without an SD target the tool generates a local folder and ZIP for manual installation.

The 256 original factory presets and nine external waves are **not distributed** by this repository. Only the 128 RTAL USER recipes are supplied. The builder converts upstream assets locally, where authorized. Do not redistribute generated third-party assets without permission. Existing lawfully obtained Erreger SD libraries remain compatible. [Details and rights](sd_card_content/ORIGINAL_DOWNLOAD.md). V0.1A was confirmed working by the user; FINAL changes release labels only.

Thanks to J0KERPACK, Manuel Schleis (Vengeance Sound), Alan Marcero and Sete. [Support the original developer](https://ko-fi.com/j0kerpack).

## Get started

[Build](firmware/README.md) · [USER 128 ZIP](sd_card_content/RTAL_USER_128.ZIP) · [SD installation](sd_card_content/README_PRESETS.md) · [Hardware status](schematic/README.md) · [Validation](VALIDATION/README.md) · [License](LICENSE) · [Credits and provenance](UPSTREAM/README.md) · [Release notes](RELEASE_NOTES.md) · [Release checklist](RELEASE_CHECKLIST.md)

**Distribution scope:** 128 RTAL USER recipes. Optional original assets are available from the upstream download above, subject to permitted use. [Asset rights](sd_card_content/ASSET_RIGHTS.md). Schematic V1.0.1 is a development reference pending electrical review; V1.0.1 has overall user hardware confirmation.

## Current interface

The photographs below come from the supplied FINAL GUI set. Displayed values are examples, not factory defaults. 36 of 37 pages are photographed; INFO remains documented in text.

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

## Hardware and modification

JC4827W543 (ESP32-S3, 480 × 272 NV3041A QSPI, GT911 touch), 4 MB flash, OPI PSRAM, PCM5102A and microSD. Controlled display reset through GPIO5 (220 Ω to RSTI at R10/C35, R25 removed) improves initialization after MCU restarts. R20–R23 were removed to free GPIO41/42 for expansion; Erreger does not use these pins. Verify PCB revision before modifying.

| JC4827W543 | Reset / GPIO modification |
|---|---|
| ![Front](images/hardware/JC4827W543_Front.jpg) | ![Reset](images/hardware/JC4827W543_GPIO5_RSTI_Mod.jpg) |
| ![Rear](images/hardware/JC4827W543_Rear.jpg) | ![GPIO](images/hardware/JC4827W543_GPIO_Expansion_Mod.jpg) |

[Hardware DE](schematic/RTAL_JC4827W543_HARDWARE_MODIFICATION_DE.pdf) · [Hardware EN](schematic/RTAL_JC4827W543_HARDWARE_MODIFICATION_EN.pdf) · [Build and firmware notes](firmware/README.md) · [SD presets](sd_card_content/README_PRESETS.md)

## Validation and outlook

V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files. Host regression logs from 5 December are identical for V1.0.0, V1.0.1 release and diagnostic builds (586 lines each). The 8 ms block deadline is not measured end-to-end latency. The PC sound design studio and own factory sounds remain future proposals.

## Attribution and license

Thanks to **j0kerpack** for [InfeKt-FM1](https://github.com/j0kerpack/InfeKt-FM1). Original GPL-3.0-only licensing and provenance are retained in the firmware package. Original factory presets and wavetables have separate redistribution rights that must be clarified before public distribution. Teaser imagery is for presentation, not hardware measurements.

**RealTimeAudioLab · 2026 — Embedded Audio Engineering & Sound Design**
