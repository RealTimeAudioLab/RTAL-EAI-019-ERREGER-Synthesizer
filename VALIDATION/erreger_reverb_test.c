// SPDX-License-Identifier: GPL-3.0-only
// RTAL Stage 8: wet-only impulse regression. No hardware performance inference.
#include "synth.h"
#include "init_patch.h"
#include "sy_int.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sy_synth s;
static float ring[32768], l[SY_BLOCK], r[SY_BLOCK];
extern uint32_t hyb_rv_clk;
static int impulse(int full,int room,int mode,int pre,int clock,int decay,double *energy,int *first){
 uint8_t p[256];memcpy(p,INIT_PATCH,256);p[114]=pre;p[115]=50;p[116]=decay;p[117]=room;p[119]=64;
 hyb_rv_set_full(full);hyb_rv_reset();hyb_rv_clk=clock;memset(ring,0,sizeof ring);
 *first=-1;*energy=0;
 for(int b=-80;b<500;b++){
   memset(l,0,sizeof l);memset(r,0,sizeof r);if(b==0)l[0]=r[0]=0.5f;
   hyb_rv_run(ring,p,mode,l,r,0.f,1.f,1.f);hyb_rv_post(l,r);
   if(b<0)continue;
   for(int i=0;i<SY_BLOCK;i++) {if(!isfinite(l[i])||!isfinite(r[i]))return 1;double v=(double)l[i]*l[i]+(double)r[i]*r[i];*energy+=v;if(*first<0&&v>1e-12)*first=b*SY_BLOCK+i;}
 }
 return *first<0||*energy<=0;
}
int main(void){s.dl_buf=calloc(1,147456);s.rvx_ring=(float*)s.dl_buf;sy_init(&s,RTAL_SAMPLE_RATE);unsigned n=0;
 for(int full=0;full<=1;full++)for(int room=0;room<4;room++)for(int mode=2;mode<=4;mode++){
  int a,b;double e,f;if(impulse(full,room,mode,0,0,64,&e,&a)||impulse(full,room,mode,16,0,64,&f,&b))return 1;
  printf("%s room=%d mode=%d first=%d/%d delta=%.2f ms energy=%g/%g\n",full?"FULL":"HALF",room+1,mode,a,b,(b-a)*1000.0/RTAL_SAMPLE_RATE,e,f);
  // Mode 4 has direct tank injection before the feedback echo; no mandatory pre-delay difference.
  if(mode!=4 && (b-a)<1000)return 2;
  n+=2;
 }
 for(int full=0;full<=1;full++)for(int room=0;room<4;room++){int a;double e;if(impulse(full,room,2,0,12000u*256u,95,&e,&a))return 3;n++;}
 printf("%u reverb impulse cases PASS\n",n);free(s.dl_buf);return 0;
}
