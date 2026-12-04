// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
// Q16 MIDI ticks; wrap-safe deltas. One writer (MIDI task). START resets, CONTINUE resumes.
struct RtalPhaseClock {
 uint32_t last=0,edge=0; uint64_t phase=0,anchor=0,rem=0; bool running=false,await_edge=false,seen=false;
 void start(uint32_t now,bool external){phase=anchor=0;last=edge=now;rem=0;running=!external;await_edge=external;seen=false;}
 void stop(){running=false;await_edge=false;}
 void resume(uint32_t now,bool external){last=edge=now;running=!external;await_edge=external;seen=false;anchor=phase;}
 void advance(uint32_t now,unsigned bpm100){if(!running)return;uint32_t elapsed=now-last;last=now;uint64_t v=rem+(uint64_t)elapsed*bpm100*24u*65536u;phase+=v/6000000000ull;rem=v%6000000000ull;}
 void tick(uint32_t now){if(await_edge){await_edge=false;running=true;anchor=phase;seen=true;}else if(!running)return;else if(seen)anchor+=65536u;else{anchor=phase;seen=true;} edge=now;last=now; if(anchor>phase)phase=anchor;}
 void interpolate(uint32_t now,unsigned bpm100){if(!running||!seen)return;uint64_t f=(uint64_t)(now-edge)*bpm100*24u*65536u/6000000000ull;if(f>65535u)f=65535u;uint64_t v=anchor+f;if(v>phase)phase=v;}
};
