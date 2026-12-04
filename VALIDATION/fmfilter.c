/* SPDX-License-Identifier: GPL-3.0-only */
/* STAGE 3D host functional check, not a realtime benchmark. */
#include "synth.h"
#include "init_patch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static sy_synth s;
static float l[SY_BLOCK],r[SY_BLOCK];
static unsigned blocks,peak;
static int render(unsigned n) {
 for(unsigned k=0;k<n;k++) {
  sy_render(&s,l,r,0,0);blocks++;
  unsigned v=sy_voices_active(&s);if(v>peak)peak=v;if(v>6)return 1;
  for(unsigned i=0;i<SY_BLOCK;i++)if(!isfinite(l[i])||!isfinite(r[i]))return 2;
 }
 return 0;
}
static int param(unsigned id,unsigned v) {
 sy_set_param_queued(&s,id,v);
 if(render(3)||s.patch[id]!=v){fprintf(stderr,"parameter failed %u=%u\n",id,v);return 1;}return 0;
}
int main(void) {
 size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);
 void *space=calloc(1,a>b?a:b);if(!space)return 1;
 s.dl_buf=space;s.rvx_ring=space;sy_init(&s,RTAL_SAMPLE_RATE);sy_load_patch(&s,INIT_PATCH);
 for(unsigned i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,100);
 if(render(10)||peak!=6)return 2;
 unsigned modes=0;
 for(unsigned route=0;route<4;route++)for(unsigned f1=0;f1<8;f1++)for(unsigned f2=0;f2<4;f2++) {
  if(param(53,route)||param(51,f1)||param(52,f2))return 3;
  modes++;
 }
 if(param(51,0)||param(52,0)||param(53,2))return 4;
 for(unsigned i=0;i<15;i++)if(param(49,i))return 5;
 if(param(49,0))return 6;
 const unsigned ids[]={40,41,42,43,44,45,46,47,48,54,55,56,57,58,59,60,61,62,63,161,182,183,184,185,188,91,10};
 for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);i++)if(param(ids[i],32)||param(ids[i],96)||param(ids[i],INIT_PATCH[ids[i]]))return 7;
 for(unsigned i=158;i<=160;i++)if(param(i,0)||param(i,1)||param(i,INIT_PATCH[i]))return 8;
 sy_midi(&s,0xb0,123,0);if(render(500)||sy_voices_active(&s)!=0)return 9;
 printf("filter/routing combinations=%u saturation modes=15 blocks=%u peakvoices=%u endvoices=%u\n",modes,blocks,peak,sy_voices_active(&s));free(space);return 0;
}
