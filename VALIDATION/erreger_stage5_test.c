// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include "sy_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static sy_synth s;
static unsigned char waves[9][SY_UWAVE_LEN];
static sy_wtab_t cache[62];
static float l[SY_BLOCK],r[SY_BLOCK];
static const uint8_t *uw(int id){return id>=2&&id<=10?waves[id-2]:0;}
static int render(unsigned n){while(n--){sy_render(&s,l,r,0,0);if(sy_voices_active(&s)>6)return 1;for(int i=0;i<SY_BLOCK;i++)if(!isfinite(l[i])||!isfinite(r[i]))return 1;}return 0;}
int main(int argc,char **argv){if(argc!=3)return 1;size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);void *mem=calloc(1,a>b?a:b);s.dl_buf=mem;s.rvx_ring=mem;sy_init(&s,RTAL_SAMPLE_RATE);
for(int i=0;i<9;i++){char name[512];snprintf(name,sizeof(name),"%s/W%02d.bin",argv[2],i+2);FILE*f=fopen(name,"rb");if(!f||fread(waves[i],1,SY_UWAVE_LEN,f)!=SY_UWAVE_LEN)return 2;fclose(f);}sy_user_wave=uw;for(int i=0;i<62;i++)sy_waves_build(cache+i,i+2);rtal_factory_wave_cache=cache;sy_user_wave=0;
FILE *f=fopen(argv[1],"rb");if(!f)return 2;uint8_t p[256];unsigned k=0;while(fread(p,1,256,f)==256){sy_all_off(&s);sy_load_patch(&s,p);s.rtal_clock_mode=1;for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);if(render(10)){fprintf(stderr,"failed preset %u\n",k);return 3;}for(int i=0;i<6;i++)sy_midi(&s,0x80,48+i*3,0);if(render(4))return 4;k++;}fclose(f);if(k!=256)return 5;
sy_all_off(&s);sy_load_patch(&s,INIT_PATCH);s.rtal_clock_mode=1;sy_midi(&s,SY_EV_PARAM,129,1);sy_midi(&s,SY_EV_PARAM,145,12);sy_midi(&s,0x90,60,100);if(render(100)||fabsf(s.bpm_now-120.f)>0.1f)return 6;s.rtal_clock_mode=2;s.rtal_clock_bpm=137.f;s.rtal_clock_run=1;if(render(100)||fabsf(s.bpm_now-137.f)>0.1f)return 7;s.rtal_clock_run=0;if(render(100)||s.arp_note!=-1||s.arp_pc)return 8; s.rtal_clock_run=1;if(render(100)||s.arp_note<0)return 9;free(mem);printf("256 factory patches, 9 custom waves, INT/EXT tempo and arp stop/resume passed\n");return 0;}
