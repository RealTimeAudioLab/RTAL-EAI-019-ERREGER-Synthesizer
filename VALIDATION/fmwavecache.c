/* SPDX-License-Identifier: GPL-3.0-only */
#include "synth.h"
#include "init_patch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static sy_synth s;
int main(void) {
  sy_wtab_t *bank=calloc(62,sizeof *bank), *check=calloc(1,sizeof *check);
  size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float), b=32768/32*HYB_RV_BITS*sizeof(float);
  void *space=calloc(1,a>b?a:b);
  if(!bank || !check || !space) return 1;
  s.dl_buf=space; s.rvx_ring=space;
  sy_init(&s,RTAL_SAMPLE_RATE); sy_load_patch(&s,INIT_PATCH);
  for(int id=2;id<=63;id++) sy_waves_build(&bank[id-2],id);
  rtal_factory_wave_cache=bank;
  for(int id=2;id<=63;id++) {
    memset(check,0,sizeof *check); sy_waves_build(check,id);
    if(memcmp(check->tab,bank[id-2].tab,sizeof check->tab)) return 2;
    for(int i=0;i<SY_WAVE_LEVELS;i++)for(int j=0;j<=SY_WAVE_N;j++)if(!isfinite(check->tab[i][j]))return 3;
  }
  float l[SY_BLOCK],r[SY_BLOCK];
  for(int i=0;i<6;i++) sy_midi(&s,0x90,48+i*3,100);
  sy_set_param_queued(&s,17,0); sy_set_param_queued(&s,22,0);
  sy_set_param_queued(&s,170,48); sy_set_param_queued(&s,27,40); sy_set_param_queued(&s,28,1);
  unsigned peak=0; double power=0;
  for(int id=0;id<=68;id++) {
    sy_set_param_queued(&s,19,id%65); sy_set_param_queued(&s,24,id%64); sy_set_param_queued(&s,169,id);
    sy_set_param_queued(&s,162,id%5);
    for(int k=0;k<8;k++) {
      sy_render(&s,l,r,0,0);
      unsigned v=sy_voices_active(&s); if(v>peak)peak=v;if(v>6)return 4;
      for(int j=0;j<SY_BLOCK;j++) {if(!isfinite(l[j])||!isfinite(r[j]))return 5;power+=l[j]*l[j]+r[j]*r[j];}
    }
    if(s.patch[19]!=id%65 || s.patch[24]!=id%64 || s.patch[169]!=id || s.patch[162]!=id%5)return 6;
  }
  sy_midi(&s,0xb0,123,0); for(int k=0;k<150;k++)sy_render(&s,l,r,0,0);
  printf("factory tables=62 identical; cache=%zu bytes; all 69 osc3 modes + wave and FM sweep; peak=%u power=%g end=%u\n",62*sizeof *bank,peak,power,sy_voices_active(&s));
  rtal_factory_wave_cache=0;free(bank);free(check);free(space);
  return peak!=6 || power<1e-8 || sy_voices_active(&s)!=0;
}
