/* RTAL host pitch sanity check. GPL-3.0-only */
#include "synth.h"
#include "init_patch.h"
#include <stdio.h>
#include <stdlib.h>
static sy_synth s;
int main(void){
 size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);s.dl_buf=calloc(1,a>b?a:b);s.rvx_ring=(float*)s.dl_buf;
 sy_init(&s,(float)RTAL_SAMPLE_RATE);sy_load_patch(&s,INIT_PATCH);sy_midi(&s,0x90,69,100);
 float l[SY_BLOCK],r[SY_BLOCK],prev=0;unsigned n=0, crossings=0;
 for(int k=0;k<300;k++){sy_render(&s,l,r,0,0);if(k>=50)for(int i=0;i<SY_BLOCK;i++){if(prev<0&&l[i]>=0)crossings++;prev=l[i];n++;}}
 double hz=(double)crossings*RTAL_SAMPLE_RATE/n;printf("pitch A4 crossing estimate: %.3f Hz\n",hz);free(s.dl_buf);return hz<435||hz>445;
}
