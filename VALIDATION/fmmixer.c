/* SPDX-License-Identifier: GPL-3.0-only */
#include "synth.h"
#include "init_patch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static sy_synth s;
static double measure(int a,int b) {
    float l[SY_BLOCK],r[SY_BLOCK]; double sum=0;
    sy_midi(&s,RTAL_EV_LEVELS,a,b);
    for(int k=0;k<40;k++) {
        sy_render(&s,l,r,0,0);
        if(k>=30)for(int j=0;j<SY_BLOCK;j++){if(!isfinite(l[j])||!isfinite(r[j]))return -1;sum+=l[j]*l[j]+r[j]*r[j];}
    }
    if(!s.rtal_mix_free || s.rtal_levels[0]!=a || s.rtal_levels[1]!=b)return -1;
    return sum;
}
int main(void) {
    size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float), b=32768/32*HYB_RV_BITS*sizeof(float);
    void *space=calloc(1,a>b?a:b); if(!space)return 1;
    s.dl_buf=space;s.rvx_ring=space;sy_init(&s,RTAL_SAMPLE_RATE);sy_load_patch(&s,INIT_PATCH);
    sy_set_param(&s,25,76); /* OSC2 octave higher */
    for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);
    double o1=measure(127,0),o2=measure(0,127),both=measure(127,127),quiet=measure(0,0);
    printf("six-voice power: OSC1=%g OSC2=%g both=%g mute=%g, voices=%d\n",o1,o2,both,quiet,sy_voices_active(&s));
    if(o1<=0||o2<=0||both<=0||quiet<0||quiet>fmin(o1,o2)*.01||sy_voices_active(&s)!=6)return 2;
    float l[SY_BLOCK],r[SY_BLOCK];sy_midi(&s,0xb0,33,64);for(int k=0;k<8;k++)sy_render(&s,l,r,0,0);
    if(s.rtal_mix_free||s.patch[33]!=64)return 3;
    if(measure(60,90)<=0)return 4;
    sy_load_patch(&s,INIT_PATCH);if(s.rtal_mix_free)return 5;
    free(space);puts("native CC33 and patch load restore original mixer; paired level commands OK");return 0;
}
