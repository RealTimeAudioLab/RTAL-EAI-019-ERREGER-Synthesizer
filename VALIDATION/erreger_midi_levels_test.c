// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include "rtal_mix.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
static sy_synth s;
int main(void){size_t a=SY_DELAY_FRAMES*sizeof(int16_t)+4096*sizeof(float),b=32768/32*HYB_RV_BITS*sizeof(float);s.dl_buf=calloc(1,a>b?a:b);s.rvx_ring=(float*)s.dl_buf;assert(s.dl_buf);sy_init(&s,RTAL_SAMPLE_RATE);sy_load_patch(&s,INIT_PATCH);int32_t o[SY_BLOCK*2];sy_midi(&s,0xB0,33,64);sy_midi(&s,RTAL_EV_SINGLE_LEVEL,1,100);for(int k=0;k<4;k++)sy_render_i24(&s,o,2147483392.f);assert(s.rtal_mix_free&&s.rtal_levels[1]==100&&s.rtal_levels[0]==(unsigned)(rtal_balance_gain(0,64)*127+.5f));sy_midi(&s,RTAL_EV_SINGLE_LEVEL,0,30);for(int k=0;k<4;k++)sy_render_i24(&s,o,2147483392.f);assert(s.rtal_levels[0]==30&&s.rtal_levels[1]==100);sy_midi(&s,0xB0,33,0);for(int k=0;k<4;k++)sy_render_i24(&s,o,2147483392.f);assert(!s.rtal_mix_free);free(s.dl_buf);puts("learned independent OSC levels and ordered native balance PASS");}
