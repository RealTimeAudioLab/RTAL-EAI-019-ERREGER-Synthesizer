// SPDX-License-Identifier: GPL-3.0-only
#include "synth.h"
#include "init_patch.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
static sy_synth s;
static int32_t lr[SY_BLOCK*2];
static unsigned ons,offs,resets;
static int held[128];
static void hook(unsigned st,unsigned a,unsigned b){if(!st){resets++;memset(held,0,sizeof held);return;}assert(a<128&&b<128);if(st==0x90&&b){ons++;held[a]=1;}else{assert(st==0x80);offs++;held[a]=0;}}
static void setup(int hot){sy_init(&s,RTAL_SAMPLE_RATE);hyb_rv_reset();uint8_t p[256];memcpy(p,INIT_PATCH,256);if(hot){p[91]=127;p[36]=127;p[33]=64;}sy_load_patch(&s,p);if(hot){s.rtal_mix_free=1;s.rtal_levels[0]=s.rtal_levels[1]=127;}}
static unsigned gain(float pre,float post,int met,int hot,uint32_t *hash){setup(hot);unsigned clips=0;*hash=2166136261u;for(int b=0;b<120;b++){if(b==1)for(int i=0;i<6;i++)sy_midi(&s,0x90,48+i*3,127);rtal_meter_t m;if(met)sy_render_i24_meter(&s,lr,2147483392.f,pre,pre,post,post,&m);else sy_render_i24_gain(&s,lr,2147483392.f,pre,pre,post,post);float pk[2]={};for(int i=0;i<SY_BLOCK*2;i++){float a=fabsf((float)lr[i]/2147483392.f);if(a>pk[i&1])pk[i&1]=a;*hash=(*hash^(uint32_t)lr[i])*16777619u;}if(met){assert(fabsf(pk[0]-m.left)<1e-6f&&fabsf(pk[1]-m.right)<1e-6f);clips+=m.clips;}}return clips;}
static unsigned isolated_gain(float pre,float post,int met,int hot,uint32_t *hash){int fd[2];assert(pipe(fd)==0);pid_t pid=fork();assert(pid>=0);if(!pid){close(fd[0]);uint32_t res[2];res[0]=gain(pre,post,met,hot,&res[1]);assert(write(fd[1],res,sizeof res)==sizeof res);close(fd[1]);_exit(0);}close(fd[1]);uint32_t res[2];assert(read(fd[0],res,sizeof res)==sizeof res);close(fd[0]);int st;assert(waitpid(pid,&st,0)==pid&&WIFEXITED(st)&&WEXITSTATUS(st)==0);*hash=res[1];return res[0];}
static double hz(float off){setup(0);s.rtal_pitch_offset=off;sy_midi(&s,0x90,69,100);float l[SY_BLOCK],r[SY_BLOCK],prev=0;unsigned n=0,c=0;for(int k=0;k<400;k++){sy_render(&s,l,r,0,0);if(k>=50)for(int i=0;i<SY_BLOCK;i++){if(prev<0&&l[i]>=0)c++;prev=l[i];n++;}}return c*(double)RTAL_SAMPLE_RATE/n;}
static void run(unsigned n){while(n--)sy_render_i24(&s,lr,2147483392.f);}
int main(void){s.dl_buf=calloc(1,147456);assert(s.dl_buf);s.rvx_ring=(float*)s.dl_buf;uint32_t a,b;for(unsigned i=0;i<3;i++){float pre=i==0?1.f:i==1?.354813389f:.251188643f;isolated_gain(pre,1,0,1,&a);isolated_gain(pre,1,1,1,&b);assert(a==b);}unsigned c0=isolated_gain(1,1,1,1,&a),cm=isolated_gain(1,0,1,1,&a),c9=isolated_gain(.354813389f,1,1,1,&a);assert(c0>0&&c0==cm&&c9==0);printf("Meter on/off audio hashes identical; peaks match I2S; clip original=%u muted=%u -9dB=%u\n",c0,cm,c9);
double h=hz(0),h2=hz(12),h3=hz(12*log2(450./440.));printf("Pitch estimates A4 base=%.3f octave=%.3f tune450=%.3f Hz\n",h,h2,h3);assert(fabs(h2/h-2)<.01&&fabs(h3/h-450./440.)<.006);
rtal_arp_midi_out=hook;for(int mode=1;mode<=6;mode++){setup(0);s.rtal_clock_mode=1;s.rtal_clock_run=1;sy_midi(&s,SY_EV_PARAM,129,mode);run(4);unsigned before=ons;sy_midi(&s,0x90,60,100);sy_midi(&s,0x90,64,110);run(160);assert(ons>before);sy_midi(&s,0x80,60,0);sy_midi(&s,0x80,64,0);run(150);for(int i=0;i<128;i++)assert(!held[i]);sy_all_off(&s);}
assert(ons&&offs&&resets);printf("ARP output hooks: 6 modes, note-on=%u off=%u reset=%u; no held notes after release\n",ons,offs,resets);rtal_arp_midi_out=0;
for(int cap=1;cap<=6;cap++)for(int uni=0;uni<=5;uni++){setup(0);s.max_voices=cap;sy_midi(&s,SY_EV_PARAM,97,uni);run(4);for(int n=0;n<8;n++){sy_midi(&s,0x90,48+n,100);for(int j=0;j<15;j++){run(1);assert(sy_voices_active(&s)<=cap);for(int k=cap;k<6;k++)assert(!s.v[k].on);}}sy_all_off(&s);run(200);assert(!sy_voices_active(&s));}puts("Poly caps 1..6, all six unison settings, note stealing and all off PASS");free(s.dl_buf);return 0;}
