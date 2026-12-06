# Validation / Validierung

Original test sources and historical logs retained; host runner adapted to repository layout and independent USER testing. Linux/WSL, Bash, GCC/G++, standard libraries and pthreads. From repository root:

```bash
bash VALIDATION/run_host_tests.sh
```

Optional: 10 shimmer demos and 118 USER recipes at velocities 100 and 127 (internal generated waves; not equivalent to external wave overrides):

```bash
unzip sd_card_content/RTAL_USER_128.ZIP -d /tmp/erreger-user
bash VALIDATION/run_host_tests.sh "" /tmp/erreger-user/RTAL_ERREGER/U
```

Optional complete local factory data (not distributed):

```bash
bash VALIDATION/run_host_tests.sh /path/to/RTAL_ERREGER /path/to/RTAL_ERREGER/U
```

[FINAL check](FINAL_CHECK.md) · [historical FINAL host log](VALIDATION_FINAL_HOST.txt) · [RC2 log](VALIDATION_RC2.txt) · [original GitHub audit log](GITHUB_AUDIT_HOST_LOG.txt) · [FIX1 host log](FIX1_HOST_LOG.txt) · [FIX1 integrity](FIX1_INTEGRITY.txt) · [historical firmware hashes](FIRMWARE_V1_0_0_SHA256.txt) · [library levels](LIBRARY_LEVEL_AUDIT_RC2.csv) · [reverb audit](REVERB_IMPULSE_AUDIT.txt).

RC2 confirmed working 27 November 2026. Host results are not a fresh ESP32 compile, target timing or electrical measurements. The preceding statement refers to V1.0.0; V1.0.1 overall confirmation is recorded below; 8 ms is block deadline, not measured end-to-end latency.

FIX2: [integrity report](FIX2_INTEGRITY.txt). FIX1 reports are historical. The optional factory test expects an already converted, lawfully obtained local SD library; the original installer is not a test input. See [upstream download and formats](../sd_card_content/ORIGINAL_DOWNLOAD.md). No new DSP or target regression run for this documentation-only update.

FIX3: [builder validation](../tools/SD_CARD_BUILDER/VALIDATION.txt) · [new regression](../tools/SD_CARD_BUILDER/VALIDATION_FINAL.txt) · [integrity report](FIX3_INTEGRITY.txt). No new DSP or target regression required for this packaging change; prior firmware evidence retained.

## V1.0.1 FINAL / FIX4

V1.0.1 RELEASE MODE was confirmed working on hardware by the user on 6 December 2026 (overall confirmation; no individual test logs or measured speedup supplied). FINAL contains the identical 51 sketch files. [Results](RESULTS.md) · [FINAL check](FINAL_CHECK_V1_0_1.md) · [Firmware hashes](FIRMWARE_SHA256.txt). Historical logs remain unchanged.
