# V1.0.1 validation — 2026-12-05

Actual Linux host runs using GCC/G++ -O2 and existing locally available SD reference library, not ESP32 timing measurements. All three invocations completed with exit code 0: baseline V1.0.0 FINAL, V1.0.1 release (0/0), V1.0.1 diagnostics (1/1). Stdout/stderr captured in HOST_BASELINE.txt, HOST_RELEASE.txt, HOST_DIAG.txt: **586 lines each, byte-identical across all three logs**. This includes dual-core INIT rendering hash cb6e95bd and six-voice Shimmer rendering hash d79c3a5e; identical reported test results are not a proof of all possible audio output being bit-identical. 25 test executables per run (15 C core tests, 6 C++ mapping/clock tests, plus 2 factory and 2 USER tests). No new target performance benchmark. Factory and USER tests use local SD files; they are not shipped.

- 256 factory patches and 9 external waves, 10 Shimmer demos, 118 USER patches × 2 velocities, filter, LFO, FX, ARP, clock, polyphony and MIDI regression tests.
- `HOST_SWITCHES.txt`: four combinations passed structural sketch preprocessing (external Arduino headers deliberately omitted), logging argument evaluation in a standalone C++ test, actual C header macro checks, and actual host object-symbol audit (profiling symbols absent with switch 0 and present with 1). This is not a full Arduino compilation or linkage test.
- Source comparison: 48/50 old sketch files are byte-identical; only renamed/edited INO and synth.h changed; one new configuration header. All engine C files and board, MIDI, preset and clock headers unchanged. See SOURCE_DIFF.txt and FIRMWARE_SHA256.txt.

## Reproduce

From `VALIDATION`, using Linux Bash, GCC/G++, Python 3 and a private lawfully obtained SD tree:

```bash
bash run_host_tests.sh /path/RTAL_ERREGER /path/RTAL_ERREGER/U
RTAL_TEST_FLAGS='-DRTAL_SERIAL_DEBUG=1 -DRTAL_DSP_PROFILING=1' bash run_host_tests.sh /path/RTAL_ERREGER /path/RTAL_ERREGER/U
python3 check_release_switches.py
```

With no arguments, core tests run without the optional asset tests. The baseline log is historical for this particular comparison, produced from FIX3 V1.0.0 in the same validation session. The two profiling-aware tests conditionally attach the host profiling clock only when SY_PROF is defined. The test script supplies shared flags to all translation units. There is no separate benchmark.

Target toolchain was not available. ESP32 compilation, USB enumeration, real audio timing and physical hardware test remain pending.

## FINAL release — 2026-12-06

V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files. The pending statements above describe the 5 December host-test session, not the current overall acceptance status. No independent Arduino build log or hardware benchmark is supplied.
