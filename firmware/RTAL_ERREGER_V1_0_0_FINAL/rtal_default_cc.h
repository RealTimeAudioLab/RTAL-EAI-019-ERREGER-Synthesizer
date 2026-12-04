// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Exact user assignments from the supplied STAGE6 Excel workbook.
struct DefaultCC { unsigned cc, id, lo, hi; };
static constexpr DefaultCC default_ccs[] = {
  {102, 40, 0, 127}, // MAIN / F1 CUTOFF
  {103, 42, 0, 127}, // MAIN / F1 RESO
  {105, 41, 0, 127}, // MAIN / F2 CUTOFF
  {104, 43, 0, 127}, // MAIN / F2 RESO
  {118, 59, 0, 127}, // MAIN / ATTACK
  {119, 60, 0, 127}, // MAIN / DECAY
  {75, 61, 0, 127}, // MAIN / SUSTAIN
  {76, 63, 0, 127}, // MAIN / RELEASE
  {22, 17, 4, 103}, // OSC 1 / SHAPE
  {20, 19, 0, 127}, // OSC 1 / WAVE
  {30, 34, 0, 127}, // OSC 1 / SUB LEVEL
  {23, 256, 0, 127}, // OSC 1 / LEVEL
  {26, 22, 4, 103}, // OSC 2 / SHAPE
  {24, 24, 0, 127}, // OSC 2 / WAVE
  {31, 26, 0, 127}, // OSC 2 / DETUNE
  {28, 169, 0, 127}, // OSC 3 / MODE
  {52, 170, 0, 127}, // OSC 3 / LEVEL
  {29, 171, 0, 127}, // OSC 3 / SEMITONE
  {53, 172, 0, 127}, // OSC 3 / DETUNE
  {115, 62, 0, 127}, // AMP ENV / SUS SLOPE
  {109, 54, 0, 127}, // FILT ENV / ATTACK
  {110, 55, 0, 127}, // FILT ENV / DECAY
  {111, 56, 0, 127}, // FILT ENV / SUSTAIN
  {112, 58, 0, 127}, // FILT ENV / RELEASE
  {106, 57, 0, 127}, // FILT ENV / SUS SLOPE
  {86, 113, 0, 127}, // DLY/REV / SEND
  {89, 105, 0, 127}, // CHORUS / MIX
  {90, 213, 0, 127}, // PHASER / MIX
  {77, 129, 0, 127}, // ARP / MODE
  {78, 132, 0, 127}, // ARP / HOLD
 };
static inline unsigned default_cc_input(unsigned cc,unsigned id,unsigned v){
  for(const auto &d:default_ccs) if(d.cc==cc && d.id==id){
    if(v<=d.lo)return 0; if(v>=d.hi)return 127;
    return ((v-d.lo)*127+(d.hi-d.lo)/2)/(d.hi-d.lo);
  }
  return v;
}
static inline void merge_default_ccs(uint16_t *map,unsigned none){
  for(const auto &d:default_ccs){
    if(map[d.cc]!=none)continue;
    bool used=false;for(unsigned i=0;i<128;i++)if(map[i]==d.id){used=true;break;}
    if(!used)map[d.cc]=d.id;
  }
}
