// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_midi.h"
#include <cassert>
#include <cstdio>
#include <vector>
struct Event {unsigned s,a,b;};
int main(){MidiTarget t[MIDI_NONE];unsigned n=midi_targets(t);assert(n>100&&n<256);bool ids[MIDI_NONE]={};for(unsigned j=0;j<n;j++){assert(!ids[t[j].id]);ids[t[j].id]=true;assert(midi_scaled(t[j],0)==(t[j].invert?127-t[j].lo:t[j].lo));assert(midi_scaled(t[j],127)==(t[j].invert?127-t[j].hi:t[j].hi));}assert(ids[256]&&ids[257]&&ids[132]&&ids[145]);
MidiSettings s,r;s.channel=15;s.input=2;s.clock=1;s.native=0;s.map[22]=256;s.map[23]=257;s.map[30]=132;s.map[31]=145;uint8_t b[MIDI_CFG_SIZE];midi_encode(s,b);assert(midi_decode(r,b,sizeof(b),t,n)&&r.map[22]==256&&r.map[23]==257&&r.channel==15&&r.input==2&&r.clock==1&&r.native==0);b[20]^=1;assert(!midi_decode(r,b,sizeof(b),t,n));s.map[64]=40;midi_encode(s,b);assert(!midi_decode(r,b,sizeof(b),t,n));s.map[64]=MIDI_NONE;s.map[24]=256;midi_encode(s,b);assert(!midi_decode(r,b,sizeof(b),t,n));
MidiParser p;std::vector<Event> e;uint8_t stream[]={0x92,60,100,61,0xf8,110,0xc2,5,6,0xb2,32,2,0xf0,1,2,0xf8,0xf7,7,0x82,60,0};for(auto x:stream)p.feed(x,[&](uint8_t a,uint8_t b,uint8_t c){e.push_back({a,b,c});});assert(e.size()==8);assert(e[0].s==0x92&&e[0].a==60&&e[0].b==100);assert(e[1].s==0xf8&&e[2].a==61);assert(e[3].s==0xc2&&e[3].a==5&&e[4].a==6);assert(e[5].s==0xb2&&e[5].a==32&&e[5].b==2);assert(e[6].s==0xf8&&e[7].s==0x82);printf("MIDI targets=%u; all endpoints, CRC, reserved CC, duplicate map, running status/PC/clock parser PASS\n",n);}
