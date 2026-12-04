// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static sy_synth s;
static float l[SY_BLOCK],r[SY_BLOCK];
static int ons,offs,panic_count,last_key;
static void hook(unsigned st,unsigned k,unsigned v){(void)v;if(st==0)panic_count++;if(st==0x90){ons++;last_key=k;}if(st==0x80)offs++;}
static void render(int n){while(n--){sy_render(&s,l,r,0,0);}}
static void ev(int st,int a,int b){sy_midi(&s,st,a,b);}
static void setup(int mode,int pattern,int sync){sy_all_off(&s);uint8_t p[256];memcpy(p,INIT_PATCH,256);p[129]=mode;p[130]=pattern;p[132]=1;p[133]=64;p[134]=0;p[144]=57;p[145]=4;sy_load_patch(&s,p);s.rtal_clock_mode=1;s.rtal_clock_sync=sync;s.rtal_clock_run=1;s.rtal_clock_reset=sync;s.rtal_clock_dt=.008f;s.rtal_clock_phase=0;ons=offs=panic_count=0;}
static void keys(int st,int k){ev(st,k,st==0x90?100:0);ev(st,k+4,st==0x90?100:0);ev(st,k+7,st==0x90?100:0);}
int main(){s.dl_buf=calloc(1,147456);assert(s.dl_buf);s.rvx_ring=(float*)s.dl_buf;sy_init(&s,RTAL_SAMPLE_RATE);rtal_arp_midi_out=hook;
 for(int mode=1;mode<=6;mode++){setup(mode,0,0);keys(0x90,60);render(1);for(int i=0;!ons&&i<30;i++)render(1);assert(ons);keys(0x80,60);render(3);int oldons=ons,oldoff=offs,oldpanic=panic_count;float phase=s.arp_t;int index=s.arp_i;keys(0x90,62);render(3);assert(s.arp_n==3&&!s.arp_vel[60]&&s.arp_vel[62]);assert(ons==oldons&&offs==oldoff&&panic_count==oldpanic);assert(s.arp_t>phase&&s.arp_i==index);render(60);assert(ons>oldons);printf("HOLD mode %d: no unscheduled note or panic; step phase preserved\n",mode);}
 setup(1,0,1);keys(0x90,60);s.rtal_clock_run=0;render(10);assert(!ons);s.rtal_clock_run=1;s.rtal_clock_reset=1;render(1);assert(ons==1&&last_key==60);int first=ons;render(10);s.rtal_clock_run=0;render(1);float t=s.arp_t;render(20);assert(s.arp_t==t&&ons==first);s.rtal_clock_run=1;render(1);assert(ons==first);render(30);assert(ons>first);s.rtal_clock_reset=1;render(1);assert(last_key==60);puts("Synchronized START first step, STOP releases and freezes, CONTINUE resumes, restart step 1 PASS");free(s.dl_buf);}
