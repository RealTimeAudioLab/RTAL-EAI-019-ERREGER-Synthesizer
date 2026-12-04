/* RTAL FIX4 host smoke validation (not a target benchmark). GPL-3.0-only */
#include "synth.h"
#include "init_patch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sy_synth s;
int main(int argc,char **argv){
 int mode=argc>1?atoi(argv[1]):0;
 size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float), b=32768/32*HYB_RV_BITS*sizeof(float);
 void *space=calloc(1,a>b?a:b); if(!space)return 1;
 s.dl_buf=space;s.rvx_ring=space;
 sy_init(&s,(float)RTAL_SAMPLE_RATE);uint8_t patch[256];memcpy(patch,INIT_PATCH,256);
 if(mode==5){patch[19]=5;patch[24]=7;patch[17]=127;patch[22]=127;patch[27]=64;patch[28]=1;patch[169]=4;patch[170]=80;}
 if(mode>=1 && mode<=4){patch[105]=45;patch[112]=mode;patch[113]=65;patch[116]=60;}
 sy_load_patch(&s,patch);
 float l[SY_BLOCK],r[SY_BLOCK];unsigned peak=0;double power=0;unsigned n=0;
 for(int k=0;k<500;k++){
   if(k==4)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);
   if(k==70)sy_midi(&s,0x80,48,0);
   if(k==100)sy_midi(&s,0x90,72,100);
   if(k==130)sy_midi(&s,0x90,75,100);
   if(k==170)sy_set_param_queued(&s,40,80);
   if(k==220)sy_midi(&s,0xb0,123,0);
   sy_render(&s,l,r,0,0);
   unsigned v=sy_voices_active(&s);if(v>peak)peak=v;if(v>6)return 2;
   for(int i=0;i<SY_BLOCK;i++){if(!isfinite(l[i])||!isfinite(r[i]))return 3;if(k<220){power+=l[i]*l[i]+r[i]*r[i];n+=2;}}
 }
 printf("mode=%d peakvoices=%u rms=%g endvoices=%d\n",mode,peak,sqrt(power/n),sy_voices_active(&s));
 free(space);return peak!=6 || power<1e-8 || sy_voices_active(&s)!=0;
}
