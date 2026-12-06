# RealTimeAudioLab Erreger V1.0.1 FINAL

**GITHUB RELEASE AUDIT FIX4 · 2026-12-06**

V1.0.1 RELEASE MODE wurde am 06.12.2026 vom Anwender auf Hardware bestätigt (Gesamtbestätigung; keine Einzelprotokolle oder gemessene Beschleunigung). FINAL enthält dieselben 51 Sketch-Dateien.

V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files.

```cpp
#define RTAL_SERIAL_DEBUG  0
#define RTAL_DSP_PROFILING 0
```

Edit `rtal_release_config.h` and rebuild to change the mode. `0/0` is the release default, `1/0` basic serial diagnostics, `1/1` full diagnostics, `0/1` internal profiling without serial output. With profiling off, `SY_PROF` is undefined. Static dual-core split, block deadline checks, internal error counters, meter/CLIP, DIN MIDI (`Serial1`) and native USB MIDI Device remain active. Core/ROM/library output is not controlled by these switches. Core Debug Level: None; USB CDC On Boot: Disabled for release, optional for diagnosis/upload. No measured target performance improvement is claimed.

In `rtal_release_config.h` ändern und neu kompilieren: `0/0` Release, `1/0` Basisdiagnose, `1/1` vollständige Diagnose, `0/1` internes Profiling ohne Serial-Ausgabe. Bei deaktiviertem Profiling bleibt `SY_PROF` undefiniert. Statische Dual-Core-Aufteilung, Blockfristprüfung, interne Fehlerzähler, Pegel/CLIP, DIN-MIDI (`Serial1`) und natives USB-MIDI Device bleiben aktiv. ROM-, Core- und Bibliotheksmeldungen sind davon nicht zwingend betroffen. Core Debug Level: None; USB CDC On Boot: Disabled im Release, optional zur Diagnose/zum Upload. Eine gemessene Performance-Steigerung wird nicht behauptet.

SD library and SD Card Builder V1.0.0 FINAL unchanged. No original factory banks or waves included. [Documentation](docs/README.md) · [Validation](VALIDATION/RESULTS.md) · [Firmware](firmware/README.md).

## Historical V1.0.0 release notes


**DE:** Hybrid-Synthesizer für ESP32-S3 / JC4827W543, 32 kHz, 256 Frames, 1–6 Stimmen, FM/Wavetable, Shimmer, ARP HOLD/SWING, DIN und bidirektionales USB-MIDI Device. 30 Default-CCs und 192 MIDI-Learn-Ziele. Kein USB-MIDI Host. RC2 hardwarebestätigt; FINAL-Quellstand mit bereinigten Namen. Vor Veröffentlichung FINAL kompilieren und kurz testen.

**EN:** Hybrid synthesizer for ESP32-S3 / JC4827W543 with FM/wavetable synthesis, Shimmer, ARP HOLD/SWING, DIN and bidirectional USB MIDI Device, six voice slots, 32 kHz/256 frames. RC2 hardware-confirmed; FINAL source naming cleanup. Compile and smoke-test FINAL before publishing.

Based on InfeKt-FM1 v1.19.8 by J0KERPACK. GPL-3.0-only source, see LICENSE and UPSTREAM. Do not publish the original factory banks or waves without separate permission from the respective authors.

## GitHub Release Audit FIX3 — 2026-12-04

DE: Firmware und 128 RTAL-USER-Klangrezepte unverändert. Keine Original-Factory-Bänke oder externen Wellen im öffentlichen Archiv. Bezug ausschließlich über die [offizielle InfeKt-FM1-Downloadseite](https://j0kerpack.github.io/InfeKt-FM1/); der [SD Card Builder V1.0.0 FINAL](tools/SD_CARD_BUILDER/README.md) erzeugt die vollständige Bibliothek lokal aus beiden ZIPs. Der Schaltplan V1.0.1 liegt als Entwicklungsreferenz mit offenen elektrischen Prüfpunkten bei.

EN: Firmware and USER 128 unchanged. Optional original A/B and wave assets are linked to the [official upstream download](https://j0kerpack.github.io/InfeKt-FM1/), not redistributed. The installer is not a ready-to-use Erreger SD library; use the included [SD Card Builder V1.0.0 FINAL](tools/SD_CARD_BUILDER/README.md) to create the full local library. Schematic V1.0.1 is included as an electrically unqualified development reference.

[Original download guide](sd_card_content/ORIGINAL_DOWNLOAD.md) · [Asset rights](sd_card_content/ASSET_RIGHTS.md) · [Hardware](schematic/README.md) · [Validation](VALIDATION/README.md) · [Release checklist](RELEASE_CHECKLIST.md).

Builder V0.1A was confirmed working by the user (overall; no individual acceptance records). FINAL is a label-only update. Source, GUI, build script and regression tests included; no precompiled EXE. Original and converted third-party assets remain excluded.
