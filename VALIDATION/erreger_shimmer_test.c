// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sy_synth s; static int32_t out[SY_BLOCK*2]; static float l[SY_BLOCK],r[SY_BLOCK], ring[32768];
static void setup(const uint8_t *p){sy_init(&s,RTAL_SAMPLE_RATE);hyb_rv_reset();sy_load_patch(&s,p);}
static double impulse(int layer,int amount,int decay,int mode,int grain,int tail){uint8_t p[256], v[8]={0,0,0,90,100,100,0,0};memcpy(p,INIT_PATCH,256);p[114]=0;p[115]=35;p[116]=decay;p[117]=2;p[119]=64;v[0]=amount;v[1]=layer;v[2]=grain;v[6]=tail;hyb_rv_set_full(1);hyb_rv_reset();hyb_rv_shim(v);memset(ring,0,sizeof ring);double e=0;int active=0;
 for(int b=-40;b<1000;b++){memset(l,0,sizeof l);memset(r,0,sizeof r);if(b==0)l[0]=r[0]=.5f;hyb_rv_run(ring,p,mode,l,r,0,1,1);hyb_rv_post(l,r);active|=hyb_rv_shim_on();for(int i=0;i<SY_BLOCK;i++){if(!isfinite(l[i])||!isfinite(r[i])||fabsf(l[i])>20||fabsf(r[i])>20)abort();if(b>=0)e+=l[i]*l[i]+r[i]*r[i];}}
 if((amount>0&&decay<127)!=!!active||!(e>0))abort();return e;}
static unsigned hot(float pre){uint8_t p[256];memcpy(p,INIT_PATCH,256);p[91]=127;p[36]=127;p[33]=64;setup(p);s.rtal_mix_free=1;s.rtal_levels[0]=s.rtal_levels[1]=127;unsigned n=0;for(int b=0;b<120;b++){if(b==1)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,127);sy_render_i24_gain(&s,out,2147483392.f,pre,pre,1,1);for(int j=0;j<SY_BLOCK*2;j++)if(abs(out[j])>=2147483000)n++;}return n;}
int main(void){s.dl_buf=calloc(1,147456);s.rvx_ring=(float*)s.dl_buf;setup(INIT_PATCH);double base=impulse(0,0,100,2,64,0);unsigned n=0;for(int layer=0;layer<5;layer++)for(int grain=0;grain<2;grain++)for(int tail=0;tail<2;tail++){double e=impulse(layer,110,100,2,grain?127:0,tail);printf("layer=%d grain=%d tail=%d energy=%g (off %g)\n",layer,grain?127:0,tail,e,base);n++;}impulse(3,127,127,2,127,1);
 uint8_t p[256];memcpy(p,INIT_PATCH,256);p[112]=2;p[113]=95;p[116]=105;p[117]=2;p[192]=27;p[193]=120;p[194]=80;p[139]=8;p[140]=100;setup(p);sy_midi(&s,RTAL_EV_SHIMMER,0,75);sy_midi(&s,RTAL_EV_SHIMMER,1,3);sy_midi(&s,RTAL_EV_SHIMMER,4,64);sy_midi(&s,0x90,60,100);for(int i=0;i<200;i++)sy_render_i24(&s,out,2147483392.f);if(!hyb_rv_shim_on()||s.shx_rt[0]!=1||s.shx_rt[11]!=2||s.shm[0]<=0)abort();sy_midi(&s,RTAL_EV_SHIMMER,0,0);for(int i=0;i<40;i++)sy_render_i24(&s,out,2147483392.f);if(hyb_rv_shim_on())abort();unsigned a=hot(1.f),b=hot(.501187234f),c=hot(.251188643f);printf("%u impulse cases + max-decay bypass; queued controls, matrix and off PASS; hot patch fullscale counts original=%u -6dB=%u -12dB=%u\n",n+1,a,b,c);if(a<=b||b<c)return 4;free(s.dl_buf);return 0;}
