// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_midi.h"
#include "rtal_tx_clock.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
int main(){
  MidiTarget t[MIDI_NONE]; unsigned n=midi_targets(t);assert(n==192);
  unsigned checks=0;
  for(auto &d:default_ccs){unsigned k=0;while(k<n&&t[k].id!=d.id)++k;assert(k<n);
    for(unsigned v=d.lo;v<=d.hi;v++){unsigned raw=midi_scaled(t[k],default_cc_input(d.cc,d.id,v));unsigned c=rtal_cc_output(t[k],d.cc,raw);assert(c>=d.lo&&c<=d.hi);assert(midi_scaled(t[k],default_cc_input(d.cc,d.id,c))==raw);++checks;}
  }
  for(unsigned k=0;k<n;k++)for(unsigned v=0;v<128;v++){unsigned raw=midi_scaled(t[k],v);unsigned c=rtal_cc_output(t[k],11,raw);assert(midi_scaled(t[k],c)==raw);++checks;}
  printf("RC1 CC feedback roundtrip: %u reachable-value cases, default ranges and all %u learned targets PASS\n",checks,n);
  for(unsigned bpm=63;bpm<=190;bpm++){
    RtalTxClock clk;uint32_t start=0xffff0000u;clk.start(start);unsigned ticks=0;
    for(unsigned i=1;i<=60000;i++)ticks+=clk.advance(start+i*1000u,bpm);
    assert(ticks==24*bpm);clk.stop();assert(clk.advance(start+61000000u,bpm)==0);
  }
  RtalTxClock clk;clk.start(0);assert(clk.advance(1000000,120)==48);assert(clk.advance(1000000,120)==0);clk.stop();clk.start(2000000);assert(clk.advance(2020000,120)==0);assert(clk.advance(2021000,120)==1);
  puts("RC1 MIDI clock: all 128 BPM values, 60 seconds each, wraparound, start/stop and missed-tick accounting PASS");
  assert(PAGE_COUNT==37);unsigned total=0;for(unsigned p=0;p<PAGE_COUNT;p++)for(auto &d:params[p])if(d.name)++total;assert(total==249);puts("37 GUI pages, 249 parameter/action entries, 192 MIDI targets PASS");
}
