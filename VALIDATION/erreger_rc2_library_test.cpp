// SPDX-License-Identifier: GPL-3.0-only
extern "C" {
#include "synth.h"
}
#include "rtal_preset.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <initializer_list>
static sy_synth s;static sy_wtab_t cache[62];
int main(int argc,char**argv){assert(argc==2);s.dl_buf=(int16_t*)calloc(1,147456);s.rvx_ring=(float*)s.dl_buf;assert(s.dl_buf);sy_init(&s,RTAL_SAMPLE_RATE);for(int i=0;i<62;i++)sy_waves_build(cache+i,i+2);rtal_factory_wave_cache=cache;
 int32_t out[SY_BLOCK*2];puts("slot,name,velocity,peak_dbfs,rms_dbfs,clip_samples,max_voices");for(int k=0;k<118;k++){char path[512];snprintf(path,sizeof(path),"%s/P%03d.rtd",argv[1],k);FILE*f=fopen(path,"rb");assert(f);uint8_t b[PRESET_SIZE];assert(fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF);fclose(f);RtalPreset r;assert(preset_decode(r,b,sizeof b));for(int vel: {100,127}){sy_init(&s,RTAL_SAMPLE_RATE);hyb_rv_reset();sy_load_patch(&s,r.patch);s.rtal_clock_mode=1;s.rtal_clock_sync=0;for(int i=0;i<8;i++)sy_set_shimmer(&s,i,r.shimmer[i]);double e=0,peak=0;unsigned clips=0,voices=0;for(int j=0;j<375;j++){if(j==1)for(int n=0;n<6;n++)sy_midi(&s,0x90,48+3*n,vel);if(j==250)for(int n=0;n<6;n++)sy_midi(&s,0x80,48+3*n,0);rtal_meter_t m;sy_render_i24_meter(&s,out,2147483392.f,.354813389f,.354813389f,1.f,1.f,&m);clips+=m.clips;for(auto x:out){double a=(double)x/2147483392.f;e+=a*a;peak=fmax(peak,fabs(a));}unsigned v=sy_voices_active(&s);if(v>voices)voices=v;}assert(e>0&&voices<=6);printf("P%03d,%.10s,%d,%.2f,%.2f,%u,%u\n",k,r.patch+240,vel,20*log10(peak),10*log10(e/(375*SY_BLOCK*2)),clips,voices);}}free(s.dl_buf);}
