// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_phase_clock.h"
#include "rtal_tx_clock.h"
#include <cassert>
#include <cstdio>
int main(){for(unsigned bpm=63;bpm<=190;bpm++){RtalPhaseClock p;RtalTxClock c;uint32_t start=0xff000000u;p.start(start,false);c.start(start);unsigned ticks=0;for(unsigned i=1;i<=60000;i++){p.advance(start+1000*i,bpm*100);ticks+=c.advance(start+1000*i,bpm);assert(p.phase/65536==ticks);}assert(ticks==24*bpm);p.stop();c.stop();auto old=p.phase;p.advance(start+70000000,bpm*100);assert(p.phase==old);p.resume(start+70000000,false);c.resume(start+70000000);p.advance(start+71000000,bpm*100);assert(p.phase>old);}
 RtalPhaseClock e;e.start(0,true);assert(!e.running);e.interpolate(10000,12000);assert(e.phase==0);e.tick(10000);assert(e.running&&e.phase==0);e.interpolate(20000,12000);assert(e.phase>0&&e.phase<65536);e.tick(30833);assert(e.phase==65536);e.stop();auto old=e.phase;e.tick(52000);assert(e.phase==old&&!e.running);e.resume(60000,true);assert(!e.running);e.tick(70000);assert(e.running&&e.phase==old);puts("INT common phase agrees with 24 PPQN scheduler for all 128 tempos; EXT first edge, stop/continue PASS");}
