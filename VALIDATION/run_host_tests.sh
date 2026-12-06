#!/usr/bin/env bash
# Optional first argument: full local SD root RTAL_ERREGER; optional second argument: U directory. Use empty first argument for USER-only tests.
set -euo pipefail
sd="${1:-}"; user="${2:-}"
if [[ -n "$sd" ]]; then sd=$(cd "$sd" && pwd); fi
if [[ -n "$user" ]]; then user=$(cd "$user" && pwd); fi
cd "$(dirname "$0")"
p=../firmware/RTAL_ERREGER_V1_0_1
# All C and C++ units must use the same flags.
read -r -a flags <<< "${RTAL_TEST_FLAGS:-}"
build=$(mktemp -d); trap 'rm -rf "$build"' EXIT
for f in "$p"/*.c; do gcc "${flags[@]}" -std=gnu99 -O2 -I"$p" -c "$f" -o "$build/$(basename "$f" .c).o"; done
for t in fmdual fmfilter fmmod fmmixer fmwavecache fmpitch fmfxarp erreger_arp_hold_test erreger_swing_test erreger_midi_levels_test erreger_reverb_test erreger_shimmer_test erreger_shimmer_dual_test erreger_stage10_test erreger_rc2_arp_test; do gcc "${flags[@]}" -std=gnu99 -O2 -I"$p" "$t.c" "$build"/*.o -lm -pthread -o "$build/$t"; "$build/$t"; done
for t in fmparamcheck erreger_default_cc_test erreger_midi_test erreger_clock_preset_test erreger_rc1_midi_test erreger_rc2_phase_test; do g++ "${flags[@]}" -std=c++11 -O2 -I"$p" "$t.cpp" -o "$build/$t"; "$build/$t"; done
if [[ -n "$sd" ]]; then cat "$sd"/A/P*.rtd "$sd"/B/P*.rtd > "$build/factory.bin"; for t in erreger_stage5_test erreger_factory_levels_test; do gcc "${flags[@]}" -std=gnu99 -O2 -I"$p" "$t.c" "$build"/*.o -lm -o "$build/$t"; "$build/$t" "$build/factory.bin" "$sd/WAVES"; done; fi
if [[ -n "$user" ]]; then g++ "${flags[@]}" -std=c++11 -O2 -I"$p" erreger_demo_test.cpp "$build"/*.o -lm -o "$build/demo"; "$build/demo" "$user"; g++ "${flags[@]}" -std=c++11 -O2 -I"$p" erreger_rc2_library_test.cpp "$build"/*.o -lm -o "$build/library"; "$build/library" "$user"; fi
