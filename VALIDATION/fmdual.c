#include "synth.h"
#include "init_patch.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
static sem_t req,done; static void (*fn)(uint32_t); static uint32_t arg; static pthread_t th;
static void *worker(void *x){(void)x; for(;;){sem_wait(&req); if(!fn)break; fn(arg); sem_post(&done);} return 0;}
static int run(void (*f)(uint32_t),uint32_t a){fn=f;arg=a;sem_post(&req);return 1;}
static int waitjob(void){sem_wait(&done);return 0;}
#ifdef SY_PROF
extern uint32_t (*sy_prof_clock)(void);
static uint32_t clk(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint32_t)(t.tv_sec*1000000ull+t.tv_nsec/1000);}
#endif
static sy_synth s;
int main(){
#ifdef RTAL_SPLIT_SPACE
 size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float), b=32768/32*HYB_RV_BITS*sizeof(float); s.dl_buf=calloc(1,a>b?a:b); s.rvx_ring=(float*)s.dl_buf;
#endif
 sem_init(&req,0,0);sem_init(&done,0,0);pthread_create(&th,0,worker,0);
#ifdef SY_PROF
 sy_prof_clock=clk;
#endif
 sy_set_cpu2(run,waitjob); sy_init(&s,(float)RTAL_SAMPLE_RATE); sy_load_patch(&s,INIT_PATCH); uint32_t hash=2166136261u; int32_t out[SY_BLOCK*2]; unsigned peak=0;
 for(int k=0;k<600;k++){if(k==4)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100); if(k==300)for(int i=0;i<6;i++)sy_midi(&s,0x80,48+i*3,0); sy_render_i24(&s,out,2147483392.f); for(int i=0;i<SY_BLOCK*2;i++)hash=(hash^(uint32_t)out[i])*16777619u; unsigned v=sy_voices_active(&s); if(v>peak)peak=v; } printf("state=%zu hash=%08x peakvoices=%u\n",sizeof s,hash,peak); fn=0;sem_post(&req);pthread_join(th,0);return peak!=6; }
