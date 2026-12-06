// SPDX-License-Identifier: GPL-3.0-only
extern "C" {
#include "synth.h"
}
#include "rtal_preset.h"
#include "rtal_midi.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
static sy_synth s;
int main(int argc,char**argv){assert(argc==2);s.dl_buf=(int16_t*)calloc(1,147456);s.rvx_ring=(float*)s.dl_buf;assert(s.dl_buf);int32_t out[SY_BLOCK*2];
 for(int k=118;k<128;k++){char path[512];snprintf(path,sizeof(path),"%s/P%03d.rtd",argv[1],k);FILE*f=fopen(path,"rb");assert(f);uint8_t b[PRESET_SIZE];assert(fread(b,1,sizeof b,f)==sizeof b);fclose(f);RtalPreset r;assert(preset_decode(r,b,sizeof b));sy_init(&s,RTAL_SAMPLE_RATE);hyb_rv_reset();sy_load_patch(&s,r.patch);for(int i=0;i<8;i++)sy_set_shimmer(&s,i,r.shimmer[i]);double e=0;unsigned peak=0,active=0;for(int j=0;j<500;j++){if(j==1)for(int n=0;n<6;n++)sy_midi(&s,0x90,48+3*n,100);if(j==250)for(int n=0;n<6;n++)sy_midi(&s,0x80,48+3*n,0);sy_render_i24_gain(&s,out,2147483392.f,.501187234f,.501187234f,1.f,1.f);for(auto x:out){double a=(double)x/2147483392.f;e+=a*a;}unsigned v=sy_voices_active(&s);if(v>peak)peak=v;active|=hyb_rv_shim_on();}assert(e>0&&peak<=6&&active);printf("U%03d %.10s energy=%.3f peakvoices=%u shimmer=%u\n",k,r.patch+240,e,peak,active);uint8_t old[267]={};memcpy(old,"ERR1",4);memcpy(old+4,r.patch,256);uint32_t crc=preset_crc(old,263);for(int i=0;i<4;i++)old[263+i]=crc>>(8*i);assert(preset_decode(r,old,sizeof old)&&!r.shimmer[0]);assert(preset_decode(r,b,sizeof b));b[263]^=1;assert(!preset_decode(r,b,sizeof b));}
 MidiTarget t[MIDI_NONE];unsigned n=midi_targets(t);assert(n==192);MidiSettings a,b;uint8_t buf[MIDI_CFG_SIZE];a.map[11]=258;a.map[12]=265;midi_encode(a,buf);assert(midi_decode(b,buf,sizeof buf,t,n)&&b.map[11]==258&&b.map[12]==265);memcpy(buf,"ERM2",4);for(int i=0;i<128;i++){buf[8+2*i]=2;buf[9+2*i]=1;}uint32_t crc=preset_crc(buf,264);for(int i=0;i<4;i++)buf[264+i]=crc>>(8*i);assert(midi_decode(b,buf,sizeof buf,t,n)&&b.map[11]==MIDI_NONE);puts("10 demos, ERR1/ERR2 CRC, ERM2 sentinel migration and ERM3 shimmer mapping PASS");free(s.dl_buf);}
