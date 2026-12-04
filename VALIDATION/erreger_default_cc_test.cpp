// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_midi.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
  MidiTarget t[MIDI_NONE]; unsigned n=midi_targets(t); MidiSettings defaults;
  merge_default_ccs(defaults.map,MIDI_NONE);
  assert(sizeof(default_ccs)/sizeof(default_ccs[0])==30);
  bool cc_seen[128]={}, id_seen[MIDI_NONE]={};
  for(const auto &d:default_ccs){
    assert(d.cc<128 && !midi_reserved(d.cc) && !cc_seen[d.cc] && !id_seen[d.id]);
    cc_seen[d.cc]=id_seen[d.id]=true;assert(defaults.map[d.cc]==d.id);
    unsigned j=0;while(j<n && t[j].id!=d.id)++j;assert(j<n);
    assert(default_cc_input(d.cc,d.id,d.lo)==0 && default_cc_input(d.cc,d.id,d.hi)==127);
    unsigned prev=0;for(unsigned v=0;v<128;v++){unsigned x=default_cc_input(d.cc,d.id,v);assert(x>=prev&&x<=127);prev=x;unsigned y=midi_scaled(t[j],x);assert(y>=t[j].lo&&y<=t[j].hi);}
  }
  assert(defaults.map[32]==MIDI_NONE && defaults.map[23]==256 && !id_seen[257]);
  for(unsigned cc: {22u,26u}){unsigned id=defaults.map[cc];assert(default_cc_input(cc,id,0)==0&&default_cc_input(cc,id,4)==0&&default_cc_input(cc,id,53)==63&&default_cc_input(cc,id,103)==127&&default_cc_input(cc,id,127)==127);}
  assert(default_cc_input(21,17,4)==4);
  // Existing custom assignment takes priority over both a default CC and a default target.
  MidiSettings old, decoded; old.map[22]=257;old.map[21]=40;
  uint8_t bytes[MIDI_CFG_SIZE];midi_encode(old,bytes);memcpy(bytes,"ERM1",4);uint32_t crc=preset_crc(bytes,264);for(int i=0;i<4;i++)bytes[264+i]=crc>>(8*i);
  assert(midi_decode(decoded,bytes,sizeof(bytes),t,n)&&decoded.legacy);merge_default_ccs(decoded.map,MIDI_NONE);
  assert(decoded.map[22]==257&&decoded.map[21]==40&&decoded.map[102]==MIDI_NONE&&decoded.map[26]==22);
  // Explicit clear in new config is preserved across reboot.
  defaults.map[22]=MIDI_NONE;midi_encode(defaults,bytes);assert(midi_decode(decoded,bytes,sizeof(bytes),t,n)&&!decoded.legacy&&decoded.map[22]==MIDI_NONE);
  printf("30 default CCs, all 128 inputs per assignment, unique targets, reserved CC, shape endpoints, legacy migration and ERM2 clear retention PASS\n");
}
