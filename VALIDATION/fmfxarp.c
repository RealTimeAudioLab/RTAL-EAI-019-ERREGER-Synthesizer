/* SPDX-License-Identifier: GPL-3.0-only */
/* STAGE 4 functional host test; not an ESP32 timing benchmark. */
#include "synth.h"
#include "init_patch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef TEST_DUAL
#include <pthread.h>
#include <semaphore.h>
static sem_t req,done; static void (*fn)(uint32_t); static uint32_t arg; static pthread_t th;
static void *worker(void *x){(void)x;for(;;){sem_wait(&req);if(!fn)break;fn(arg);sem_post(&done);}return 0;}
static int run(void (*f)(uint32_t),uint32_t a){fn=f;arg=a;sem_post(&req);return 1;}
static int waitjob(void){sem_wait(&done);return 0;}
#endif
static sy_synth s;
static float l[SY_BLOCK],r[SY_BLOCK];
static unsigned blocks,peak;
static int render(unsigned n){for(unsigned k=0;k<n;k++){sy_render(&s,l,r,0,0);blocks++;unsigned v=sy_voices_active(&s);if(v>peak)peak=v;if(v>6)return 1;for(unsigned i=0;i<SY_BLOCK;i++)if(!isfinite(l[i])||!isfinite(r[i]))return 2;}return 0;}
static int param(unsigned id,unsigned v){sy_set_param_queued(&s,id,v);if(render(3)||s.patch[id]!=v){fprintf(stderr,"failed %u=%u\n",id,v);return 1;}return 0;}
#define P(i,v) do{if(param(i,v))return 3;}while(0)
#define R(n) do{if(render(n))return 4;}while(0)
int main(void){
#ifdef TEST_DUAL
sem_init(&req,0,0);sem_init(&done,0,0);pthread_create(&th,0,worker,0);sy_set_cpu2(run,waitjob);
#endif
size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);void *space=calloc(1,a>b?a:b);if(!space)return 1;s.dl_buf=space;s.rvx_ring=space;sy_init(&s,RTAL_SAMPLE_RATE);sy_load_patch(&s,INIT_PATCH);
// Native effects under held six-note chord, every meaningful selector.
for(unsigned i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);R(10);if(peak!=6)return 2;
P(105,55);P(106,50);P(107,38);P(108,48);P(109,64);
for(unsigned k=0;k<6;k++){P(110,k);R(4);}
P(213,50);P(214,40);P(215,64);P(216,70);P(217,72);P(218,48);
for(unsigned k=0;k<6;k++){P(212,k);R(4);}
P(229,48);P(225,24);P(226,64);
for(unsigned k=0;k<12;k++){P(228,k);R(4);}P(228,0);
P(223,80);P(173,45);P(220,48);P(221,64);P(222,80);P(224,80);P(174,74);R(20);
P(113,56);P(114,30);P(115,32);P(116,35);P(117,2);P(119,64);
for(unsigned m=0;m<26;m++){P(112,m);R(12);if(m>=2 && m<=4){for(unsigned room=0;room<4;room++){P(117,room);R(6);}}}
P(112,1);P(117,20);for(unsigned k=0;k<6;k++){P(118,k);R(4);}for(unsigned k=0;k<20;k++){P(148,k);R(4);}P(148,0);
P(186,127);R(10);P(186,0);P(112,2);P(117,1);P(116,75);R(40);
sy_midi(&s,0xb0,123,0);R(100);if(sy_voices_active(&s))return 5;
P(113,0);P(112,0);P(105,0);P(213,0);P(225,0);P(223,64);P(220,64);P(224,64);
// Arp: physical held keys, all modes, all active rhythm pattern codes, clock and octave ranges.
sy_load_patch(&s,INIT_PATCH);P(144,100);P(133,64);
for(unsigned m=1;m<=6;m++){P(129,m);P(130,0);P(131,2);P(145,4);for(unsigned j=0;j<3;j++)sy_midi(&s,0x90,48+5*j,100);R(100);if(!s.arp_on)return 6;for(unsigned j=0;j<3;j++)sy_midi(&s,0x80,48+5*j,0);R(100);if(sy_voices_active(&s)||s.arp_n)return 7;}
P(129,1);for(unsigned j=0;j<3;j++)sy_midi(&s,0x90,48+5*j,100);for(unsigned k=0;k<62;k++){P(130,k);R(32);}P(130,0);
for(unsigned k=0;k<4;k++){P(131,k);R(8);}for(unsigned k=0;k<20;k++){P(145,k);R(8);}
// MIDI clock at 120 BPM approx, alternate 2/3 blocks per tick.
sy_midi(&s,0xfa,0,0);for(unsigned k=0;k<48;k++){sy_midi(&s,0xf8,0,0);R(k%3?3:2);}sy_midi(&s,0xfc,0,0);R(2);
sy_midi(&s,0xb0,123,0);R(200);if(sy_voices_active(&s)||s.arp_n)return 8;P(129,0);
printf("FX modes=26 room selections=12 chorus shapes=6 delay shapes=6 phaser stages=6 dist types=12 delay clocks=20 arp modes=6 patterns=62 clocks=20 octaves=4 blocks=%u peakvoices=%u endvoices=%u\n",blocks,peak,sy_voices_active(&s));
#ifdef TEST_DUAL
fn=0;sem_post(&req);pthread_join(th,0);sem_destroy(&req);sem_destroy(&done);
#endif
free(space);return 0;}
