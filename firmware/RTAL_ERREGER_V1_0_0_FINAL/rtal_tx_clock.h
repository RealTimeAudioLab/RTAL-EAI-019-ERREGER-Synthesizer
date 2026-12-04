// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
// Fractional MIDI clock scheduler. No burst of late ticks: caller counts and drops extras.
struct RtalTxClock {
 bool running=false;uint32_t last=0;uint64_t phase=0;
 void start(uint32_t now){running=true;last=now;phase=0;}
 void stop(){running=false;}
 void resume(uint32_t now){running=true;last=now;}
 unsigned advance(uint32_t now,unsigned bpm){if(!running)return 0;uint32_t elapsed=now-last;last=now;phase+=(uint64_t)elapsed*bpm*24u;unsigned due=phase/60000000u;phase%=60000000u;return due;}
};
