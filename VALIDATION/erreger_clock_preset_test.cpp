#include "rtal_clock.h"
#include "rtal_preset.h"
#include <cassert>
#include <cstdio>
#include <cmath>
int main(){RtalClock c;uint32_t t=0xffff0000u;c.tick(t);for(int i=0;i<120;i++){t+=20833+(i%2?400:-400);c.tick(t);}assert(c.valid());assert(std::abs(c.bpm()-120.f)<.1f);assert(std::abs(c.display-120.f)<.2f);c.stopped=true;t+=20833;c.tick(t);assert(c.valid()&&c.stopped);c.expire(t+600001);assert(!c.valid());RtalPreset a={},b={};a.patch[0]=7;a.patch[132]=1;a.free_mix=1;a.l1=80;a.l2=100;uint8_t buf[PRESET_SIZE];preset_encode(a,buf);assert(preset_decode(b,buf,PRESET_SIZE));assert(!memcmp(&a,&b,sizeof(a)));buf[17]^=1;assert(!preset_decode(b,buf,PRESET_SIZE));assert(preset_decode(b,a.patch,256));assert(!b.free_mix);puts("clock jitter, wrap, stop/timeout and preset CRC roundtrip passed");}
