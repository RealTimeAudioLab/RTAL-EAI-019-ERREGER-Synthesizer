/* SPDX-License-Identifier: GPL-3.0-only */
/* STAGE 3E functional host test; not an ESP32 timing benchmark. */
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
for(unsigned i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);R(10);if(peak!=6)return 2;
P(74,100);P(88,100);P(140,80);P(40,75);
const unsigned sh[]={68,80,136},clk[]={146,147,149};
for(unsigned j=0;j<3;j++){for(unsigned i=0;i<68;i++){P(sh[j],i);}P(sh[j],1);for(unsigned i=0;i<20;i++){P(clk[j],i);}P(clk[j],0);}
const unsigned toggles[]={69,70,73,81,82,85,137};for(unsigned i=0;i<sizeof(toggles)/sizeof(*toggles);i++){P(toggles[i],1);P(toggles[i],0);}
const unsigned continuous[]={67,71,72,74,75,76,77,78,79,83,84,86,87,88,89,90,135,138,140,141,144,154,155,189,208,210};for(unsigned i=0;i<sizeof(continuous)/sizeof(*continuous);i++){P(continuous[i],0);P(continuous[i],127);P(continuous[i],INIT_PATCH[continuous[i]]);}
for(unsigned i=0;i<7;i++){P(139,i);}P(139,0);
// Matrix: nine routes with shared source bytes. Exercise every selector code on slot 1.
P(193,24);P(194,90);for(unsigned i=0;i<28;i++){P(192,i);}P(192,27);for(unsigned i=0;i<128;i++){P(193,i);}P(192,0);
const unsigned sr[]={192,195,195,200,200,200,231,234,237}, ds[]={193,196,198,201,203,205,232,235,238}, am[]={194,197,199,202,204,206,233,236,239};
for(unsigned i=0;i<9;i++){P(sr[i],21+i%3);P(ds[i],24+i%4);P(am[i],i%2?48:80);}R(100);
for(unsigned i=0;i<9;i++){P(sr[i],0);}for(unsigned i=0;i<128;i++){P(207,i);P(209,i);}P(207,24);P(209,25);P(208,90);P(210,40);R(20);
sy_midi(&s,0xb0,123,0);R(500);if(sy_voices_active(&s))return 5;
// Key modes, portamento and all unison counts: new notes after parameter changes.
sy_load_patch(&s,INIT_PATCH);
for(unsigned mode=0;mode<6;mode++){P(94,mode);P(5,64);for(unsigned n=0;n<6;n++){P(97,n);P(98,64);P(99,100);P(100,90);sy_midi(&s,0x90,60,100);R(8);if(mode==0 && sy_voices_active(&s)!=n+1){fprintf(stderr,"uni count %u got %u\n",n+1,sy_voices_active(&s));return 6;}sy_midi(&s,0x90,67,100);R(8);sy_midi(&s,0x80,60,0);sy_midi(&s,0x80,67,0);sy_midi(&s,0xb0,123,0);R(30);if(sy_voices_active(&s))return 7;}}
for(unsigned i=0;i<4;i++){P(153,i);}P(94,0);P(97,0);P(5,0);P(93,76);P(93,64);
printf("LFO shapes=204 clock selections=60 matrix sources=28 destination codes=128 routes=9 unison/key mode combos=36 blocks=%u peakvoices=%u endvoices=%u\n",blocks,peak,sy_voices_active(&s));
#ifdef TEST_DUAL
fn=0;sem_post(&req);pthread_join(th,0);sem_destroy(&req);sem_destroy(&done);
#endif
free(space);return 0;}
