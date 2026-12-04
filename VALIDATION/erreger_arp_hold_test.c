// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include "sy_int.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static sy_synth s;
static float l[SY_BLOCK],r[SY_BLOCK];
static void render(unsigned n){while(n--){sy_render(&s,l,r,0,0);assert(sy_voices_active(&s)<=6);for(int i=0;i<SY_BLOCK;i++)assert(isfinite(l[i])&&isfinite(r[i]));}}
static void ev(int st,int a,int b){sy_midi(&s,st,a,b);}
static void param(int id,int v){ev(SY_EV_PARAM,id,v);render(4);}
static void on(int k){ev(0x90,k,100);}
static void off(int k){ev(0x80,k,0);}
static int gates(void){int n=0;for(int i=0;i<SY_MAX_VOICES;i++)n+=s.v[i].on&&s.v[i].gate;return n;}
static void reset(int mode,int hold){sy_all_off(&s);sy_load_patch(&s,INIT_PATCH);s.sustain_hold=0;s.rtal_clock_mode=1;s.rtal_clock_run=1;s.rtal_clock_reset=0;param(129,mode);param(132,hold);}
static void chord(void){on(60);on(64);on(67);render(25);off(60);off(64);off(67);render(50);}
static void empty(void){assert(!s.arp_n&&!s.arp_pc&&s.arp_note<0&&!gates());for(int i=0;i<128;i++)assert(!s.arp_vel[i]);}
int main(void){size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);void *mem=calloc(1,a>b?a:b);assert(mem);s.dl_buf=mem;s.rvx_ring=mem;sy_init(&s,RTAL_SAMPLE_RATE);
reset(1,0);chord();render(100);empty();
for(int mode=1;mode<=6;mode++){
reset(mode,1);chord();assert(s.arp_n==3&&s.arp_vel[60]&&s.arp_vel[64]&&s.arp_vel[67]);unsigned age=s.ages;render(200);assert(s.ages>age);
on(62);on(65);render(25);assert(s.arp_n==2&&!s.arp_vel[60]&&s.arp_vel[62]&&s.arp_vel[65]);off(62);off(65);render(10);param(132,0);render(20);empty();}
reset(1,1);on(60);on(64);render(12);off(60);render(12);on(67);render(12);assert(s.arp_n==3);param(132,0);assert(s.arp_n==2&&!s.arp_vel[60]);off(64);off(67);render(100);empty();
reset(1,1);on(60);render(12);off(60);on(62);render(12);assert(s.arp_n==1&&s.arp_vel[62]&&!s.arp_vel[60]);off(62);on(62);render(12);assert(s.rtal_key_down[62]&&s.arp_n==1);off(62);render(12);param(129,0);render(40);empty();
reset(1,1);chord();s.rtal_clock_mode=2;s.rtal_clock_bpm=120;s.rtal_clock_run=0;render(50);assert(s.arp_n==3&&!s.arp_pc&&s.arp_note<0&&!gates());unsigned age=s.ages;s.rtal_clock_run=1;s.rtal_clock_reset=1;render(100);assert(s.ages>age&&s.arp_n==3);ev(0xb0,123,0);render(30);empty();on(69);render(25);off(69);render(25);assert(s.arp_n==1);ev(0xb0,120,0);render(30);empty();
reset(1,1);ev(0xb0,64,127);on(60);render(12);off(60);render(12);param(132,0);assert(s.arp_n==1);ev(0xb0,64,0);render(100);empty();
reset(1,1);ev(0xb0,64,127);on(60);render(12);off(60);render(12);ev(0xb0,64,0);render(30);assert(s.arp_n==1);param(132,0);render(20);empty();
reset(1,1);on(60);on(64);render(12);off(60);render(12);param(129,0);assert(!s.arp_n&&s.held[64]&&!s.held[60]);off(64);render(100);assert(!gates());
reset(1,1);chord();sy_all_off(&s);sy_load_patch(&s,INIT_PATCH);render(20);empty();
reset(6,1);param(94,5);chord();s.rtal_clock_mode=2;s.rtal_clock_bpm=120;s.rtal_clock_run=0;render(40);assert(s.arp_n==3&&!gates());param(132,0);empty();
reset(1,1);param(130,17);param(133,127);chord();age=s.ages;render(250);assert(s.arp_n==3&&s.ages>age);param(132,0);empty();
reset(1,1);on(60);for(int i=0;i<20&&!s.arp_pc;i++)render(1);assert(s.arp_pc);sy_all_off(&s);render(30);empty();
free(mem);puts("ARP HOLD: 6 modes, chord latch/replacement, overlap, same-block off/on, hold off, arp off, pedal, EXT stop/start, CC120/123, patch reset passed");return 0;}
