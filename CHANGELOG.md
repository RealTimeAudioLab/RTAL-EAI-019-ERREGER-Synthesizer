# RealTimeAudioLab Erreger — Changelog

## V1.0.1 FINAL — RELEASE MODE & DSP EFFICIENCY (2026-12-06)

- V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files.
- Compile-time application Serial logging and detailed DSP profiling disabled by default; diagnostics remain selectable.
- No changes to synthesis C files, MIDI/SD formats, hardware or sound assets.
- Repository FIX4: update DE/EN READMEs and illustrated manuals/DSP analyses to REV5; preserve MIDI chart, hardware guides and SD builder V1.0.0.

## V1.0.0 FINAL

2026-11-27. Based on RC2, confirmed working by the user on hardware.

- Product and version labels standardized; sketch folder and filename renamed.
- Removed stale cross-project comments and unused reference header. Corrected SD recovery path to `/RTAL_ERREGER/`.
- All DSP sources and MIDI/clock headers identical to RC2. No new features or patch format changes.
- USB MIDI Device only; USB MIDI Host deliberately excluded.
- RC2 archives preserved as fallback. Prior host test reports are historical evidence, not FINAL target measurements.

## Repository packaging — GITHUB RELEASE AUDIT FIX1 (2026-12-03)

- Restored LICENSE, upstream notices and validation sources/reports; fixed host-runner layout.
- Repaired local links, added document index and renamed ARP+ image without re-encoding.
- Separated USER 128 from third-party factory and external wave assets. No patch bytes changed.
- Withheld shared schematic V1.0.1 pending electrical review. Hardware guides retained.
- All 50 firmware files remain identical; firmware version stays V1.0.0 FINAL.

## Repository packaging — GITHUB RELEASE AUDIT FIX2 (2026-12-04)

- Official InfeKt-FM1 download links instead of redistribution; bilingual local format/installation guide.
- USER 128 preset bytes unchanged; no new factory library or importer.
- Updated manual page 11 in DE/EN, release notes, README and distribution notes.
- Restored user-supplied V1.0.1 schematic as development reference with electrical review caveats.
- Firmware remains V1.0.0 FINAL; no new target tests.

## Repository packaging — GITHUB RELEASE AUDIT FIX3 (2026-12-04)

- Integrate SD Card Builder V1.0.0 FINAL (user-confirmed V0.1A baseline, version labels only).
- Guide users through local conversion of the official 1.19.8 installer and USER 128 ZIP.
- Update both root READMEs, SD guides, manual page 11 and release documentation.
- No original assets, new sound designs, or firmware changes. No prebuilt Windows EXE.
