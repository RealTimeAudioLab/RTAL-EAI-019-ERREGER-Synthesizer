// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static sy_synth s;
static float l[SY_BLOCK],r[SY_BLOCK];
static void render(void){sy_render(&s,l,r,0,0);for(int i=0;i<SY_BLOCK;i++)assert(isfinite(l[i])&&isfinite(r[i]));}
static void capture(int swing,int clk,int pat,int ext,int *times){uint8_t p[256];for(int i=0;i<256;i++)p[i]=INIT_PATCH[i];p[129]=1;p[130]=pat;p[133]=64;p[134]=swing;p[145]=clk;sy_all_off(&s);sy_load_patch(&s,p);s.rtal_clock_mode=ext?2:1;s.rtal_clock_run=1;s.rtal_clock_bpm=120;s.rtal_clock_reset=0;sy_midi(&s,0x90,60,100);sy_midi(&s,0x90,64,100);sy_midi(&s,0x90,67,100);int last=-1,n=0;for(int b=0;b<2000&&n<12;b++){render();if(s.arp_pc>0&&s.arp_pk!=last){last=s.arp_pk;times[n++]=b;}}assert(n==12);}
int main(void){size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);void *mem=calloc(1,a>b?a:b);assert(mem);s.dl_buf=mem;s.rvx_ring=mem;sy_init(&s,RTAL_SAMPLE_RATE);int t[12],u[12];for(int ext=0;ext<2;ext++){capture(0,4,0,ext,t);capture(127,4,0,ext,u);for(int i=2;i<10;i+=2){int a=u[i+1]-u[i],b=u[i+2]-u[i+1];assert(a>=40&&a<=43&&b>=19&&b<=22);assert(abs((a+b)-63)<=1);}for(int i=2;i<12;i++)assert(t[i]-t[i-1]>=31&&t[i]-t[i-1]<=32);printf("%s: straight %d/%d blocks, swung %d/%d blocks\n",ext?"EXT":"INT",t[3]-t[2],t[4]-t[3],u[3]-u[2],u[4]-u[3]);capture(0,12,0,ext,t);capture(127,12,0,ext,u);for(int i=2;i<12;i++)assert(abs((t[i]-t[0])-(u[i]-u[0]))<=1);capture(0,4,17,ext,t);capture(127,4,17,ext,u);for(int i=2;i<12;i++)assert(abs((t[i]-t[0])-(u[i]-u[0]))<=1);}free(mem);puts("regular straight swing and triplet/pattern bypass PASS");return 0;}
