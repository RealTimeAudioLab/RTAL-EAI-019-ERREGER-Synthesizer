// SPDX-License-Identifier: GPL-3.0-only
// RTAL Stage 8 output-level audit. Counts final-scale samples, not internal clipping events.
#include "synth.h"
#include "sy_int.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
static sy_synth s;static uint8_t waves[9][SY_UWAVE_LEN];static sy_wtab_t cache[62];static int32_t out[SY_BLOCK*2];
static const uint8_t *uw(int id){return id>=2&&id<=10?waves[id-2]:0;}
int main(int argc,char **argv){if(argc!=3)return 1;s.dl_buf=calloc(1,147456);s.rvx_ring=(float*)s.dl_buf;if(!s.dl_buf)return 1;sy_init(&s,RTAL_SAMPLE_RATE);
 for(int i=0;i<9;i++){char name[512];snprintf(name,sizeof(name),"%s/W%02d.bin",argv[2],i+2);FILE*f=fopen(name,"rb");if(!f||fread(waves[i],1,SY_UWAVE_LEN,f)!=SY_UWAVE_LEN)return 2;fclose(f);}sy_user_wave=uw;for(int i=0;i<62;i++)sy_waves_build(cache+i,i+2);rtal_factory_wave_cache=cache;sy_user_wave=0;
 FILE*f=fopen(argv[1],"rb");if(!f)return 2;uint8_t p[256];unsigned k=0,hot=0,quiet=0;printf("bank,slot,name,peak_dbfs,rms_dbfs,fullscale_samples\n");
 while(fread(p,1,256,f)==256){sy_init(&s,RTAL_SAMPLE_RATE);hyb_rv_reset();sy_load_patch(&s,p);s.rtal_clock_mode=1;double e=0,peak=0;unsigned sat=0;
 for(int b=0;b<160;b++){if(b==0)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);if(b==100)for(int i=0;i<6;i++)sy_midi(&s,0x80,48+i*3,0);sy_render_i24(&s,out,2147483392.f);if(sy_voices_active(&s)>6)return 3;for(int i=0;i<SY_BLOCK*2;i++){double a=fabs((double)out[i]/2147483392.0);if(a>peak)peak=a;e+=a*a;if(a>=0.9999999)sat++;}}
 if(sat)hot++;if(peak<0.01)quiet++;char name[11];for(int i=0;i<10;i++)name[i]=p[240+i]>=32&&p[240+i]<127&&p[240+i]!=','&&p[240+i]!='"'?p[240+i]:' ';name[10]=0;printf("%c,%03u,%s,%.2f,%.2f,%u\n",k<128?'A':'B',k%128,name,20*log10(fmax(peak,1e-12)),10*log10(fmax(e/(160*SY_BLOCK*2),1e-24)),sat);k++;}
 fclose(f);free(s.dl_buf);fprintf(stderr,"%u presets, %u reached final full scale, %u peak below -40 dBFS\n",k,hot,quiet);return k!=256;}
