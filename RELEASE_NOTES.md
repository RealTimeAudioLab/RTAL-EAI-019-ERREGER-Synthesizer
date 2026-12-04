# RealTimeAudioLab Erreger V1.0.0 FINAL

**DE:** Hybrid-Synthesizer für ESP32-S3 / JC4827W543, 32 kHz, 256 Frames, 1–6 Stimmen, FM/Wavetable, Shimmer, ARP HOLD/SWING, DIN und bidirektionales USB-MIDI Device. 30 Default-CCs und 192 MIDI-Learn-Ziele. Kein USB-MIDI Host. RC2 hardwarebestätigt; FINAL-Quellstand mit bereinigten Namen. Vor Veröffentlichung FINAL kompilieren und kurz testen.

**EN:** Hybrid synthesizer for ESP32-S3 / JC4827W543 with FM/wavetable synthesis, Shimmer, ARP HOLD/SWING, DIN and bidirectional USB MIDI Device, six voice slots, 32 kHz/256 frames. RC2 hardware-confirmed; FINAL source naming cleanup. Compile and smoke-test FINAL before publishing.

Based on InfeKt-FM1 v1.19.8 by J0KERPACK. GPL-3.0-only source, see LICENSE and UPSTREAM. Do not publish the original factory banks or waves without separate permission from the respective authors.

## GitHub Release Audit FIX3 — 2026-12-04

DE: Firmware und 128 RTAL-USER-Klangrezepte unverändert. Keine Original-Factory-Bänke oder externen Wellen im öffentlichen Archiv. Bezug ausschließlich über die [offizielle InfeKt-FM1-Downloadseite](https://j0kerpack.github.io/InfeKt-FM1/); der [SD Card Builder V1.0.0 FINAL](tools/SD_CARD_BUILDER/README.md) erzeugt die vollständige Bibliothek lokal aus beiden ZIPs. Der Schaltplan V1.0.1 liegt als Entwicklungsreferenz mit offenen elektrischen Prüfpunkten bei.

EN: Firmware and USER 128 unchanged. Optional original A/B and wave assets are linked to the [official upstream download](https://j0kerpack.github.io/InfeKt-FM1/), not redistributed. The installer is not a ready-to-use Erreger SD library; use the included [SD Card Builder V1.0.0 FINAL](tools/SD_CARD_BUILDER/README.md) to create the full local library. Schematic V1.0.1 is included as an electrically unqualified development reference.

[Original download guide](sd_card_content/ORIGINAL_DOWNLOAD.md) · [Asset rights](sd_card_content/ASSET_RIGHTS.md) · [Hardware](schematic/README.md) · [Validation](VALIDATION/README.md) · [Release checklist](RELEASE_CHECKLIST.md).

Builder V0.1A was confirmed working by the user (overall; no individual acceptance records). FINAL is a label-only update. Source, GUI, build script and regression tests included; no precompiled EXE. Original and converted third-party assets remain excluded.
