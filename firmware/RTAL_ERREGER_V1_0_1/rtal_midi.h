// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "rtal_osc_params.h"
#include "rtal_preset.h"
#include "rtal_default_cc.h"
// IDs 256/257 are the independent oscillator levels; 258–265 are Shimmer; 266 is unmapped.
static constexpr unsigned MIDI_NONE=266;
struct MidiTarget { unsigned id; uint8_t lo,hi; bool invert; const char *page,*name; };
static inline bool midi_target_param(const Param &d){return d.name && d.kind!=PK_CLKSRC && d.kind!=PK_BANK && d.kind!=PK_SLOT && d.kind!=PK_ACTION && (d.kind<PK_MCHAN || d.kind==PK_SHLAYERS || d.kind==PK_SHTAIL);}
static inline unsigned midi_targets(MidiTarget *out){unsigned n=0;bool seen[MIDI_NONE]={};for(unsigned p=0;p<PAGE_COUNT;p++)for(const auto &d:params[p])if(midi_target_param(d)){unsigned id=d.kind==PK_LEVEL1?256:d.kind==PK_LEVEL2?257:d.id;if(seen[id])continue;seen[id]=true;out[n++]={id,d.lo,d.hi,d.kind==PK_DRY,tabs[p],d.name};}return n;}
static inline bool midi_reserved(unsigned c){return c==0||c==1||c==32||c==64||c>=120;}
static inline unsigned midi_scaled(const MidiTarget &t,unsigned v){unsigned x=t.lo+(v*(t.hi-t.lo)+63)/127;return t.invert?127-x:x;}
static inline unsigned rtal_cc_output(const MidiTarget &t,unsigned cc,unsigned raw){
  unsigned lo=0,hi=127;for(const auto &d:default_ccs)if(d.cc==cc&&d.id==t.id){lo=d.lo;hi=d.hi;break;}
  unsigned best=lo,err=999;for(unsigned v=lo;v<=hi;v++){unsigned actual=midi_scaled(t,default_cc_input(cc,t.id,v));unsigned e=actual>raw?actual-raw:raw-actual;if(e<err){err=e;best=v;}}
  return best;
}
struct MidiSettings { uint8_t channel=0,input=0,clock=0,native=1; bool legacy=false; uint16_t map[128]; MidiSettings(){for(auto &m:map)m=MIDI_NONE;} };
static constexpr unsigned MIDI_CFG_SIZE=268;
static inline void midi_encode(const MidiSettings &s,uint8_t *b){memcpy(b,"ERM3",4);b[4]=s.channel;b[5]=s.input;b[6]=s.clock;b[7]=s.native;for(unsigned i=0;i<128;i++){b[8+2*i]=s.map[i]&255;b[9+2*i]=s.map[i]>>8;}uint32_t c=preset_crc(b,264);for(unsigned i=0;i<4;i++)b[264+i]=c>>(8*i);}
static inline bool midi_decode(MidiSettings &s,const uint8_t *b,unsigned n,const MidiTarget *targets,unsigned count){if(n!=MIDI_CFG_SIZE||(memcmp(b,"ERM1",4)&&memcmp(b,"ERM2",4)&&memcmp(b,"ERM3",4))||b[4]>15||b[5]>2||b[6]>1||b[7]>1)return false;uint32_t c=0;for(unsigned i=0;i<4;i++)c|=(uint32_t)b[264+i]<<(8*i);if(c!=preset_crc(b,264))return false;MidiSettings tmp;tmp.legacy=!memcmp(b,"ERM1",4);tmp.channel=b[4];tmp.input=b[5];tmp.clock=b[6];tmp.native=b[7];bool used[MIDI_NONE]={};for(unsigned i=0;i<128;i++){unsigned id=b[8+2*i]|(b[9+2*i]<<8);if(id==MIDI_NONE || (memcmp(b,"ERM3",4)&&id==258))continue;if(id>=MIDI_NONE||midi_reserved(i)||used[id])return false;bool found=false;for(unsigned j=0;j<count;j++)if(targets[j].id==id){found=true;break;}if(!found)return false;used[id]=true;tmp.map[i]=id;}s=tmp;return true;}
// Independent running-status parser; realtime is transparent, system common/SysEx cancel status.
struct MidiParser {uint8_t status=0,first=0;bool have=false; template<class F> void feed(uint8_t b,F emit){if(b>=0xf8){emit(b,0,0);return;}if(b&128){status=b<0xf0?b:0;have=false;return;}if(!status)return;unsigned t=status&0xf0;if(t==0xc0||t==0xd0){emit(status,b,0);return;}if(!have){first=b;have=true;return;}have=false;emit(status,first,b);} };
