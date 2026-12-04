#include "synth.h"
#include "init_patch.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
static sy_synth s;
int main(){
#ifdef RTAL_SPLIT_SPACE
 size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float), b=32768/32*HYB_RV_BITS*sizeof(float); s.dl_buf=calloc(1,a>b?a:b); s.rvx_ring=(float*)s.dl_buf;
#endif
 sy_init(&s,(float)RTAL_SAMPLE_RATE); sy_load_patch(&s,INIT_PATCH); uint32_t hash=2166136261u; int32_t out[SY_BLOCK*2]; unsigned peak=0;
 for(int k=0;k<600;k++){if(k==4)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100); if(k==300)for(int i=0;i<6;i++)sy_midi(&s,0x80,48+i*3,0); sy_render_i24(&s,out,2147483392.f); for(int i=0;i<SY_BLOCK*2;i++)hash=(hash^(uint32_t)out[i])*16777619u; unsigned v=sy_voices_active(&s); if(v>peak)peak=v; } printf("state=%zu hash=%08x peakvoices=%u\n",sizeof s,hash,peak); return peak!=6; }
