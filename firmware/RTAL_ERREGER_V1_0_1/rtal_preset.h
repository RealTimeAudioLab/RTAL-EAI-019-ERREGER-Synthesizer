// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
#include <string.h>
struct RtalPreset { uint8_t patch[256]; uint8_t free_mix,l1,l2; uint8_t shimmer[8]; };
static constexpr unsigned PRESET_SIZE=275;
static inline uint32_t preset_crc(const uint8_t *p,unsigned n){uint32_t c=0xffffffffu;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;}
static inline bool preset_valid(const RtalPreset &r){for(unsigned i=0;i<256;i++)if(r.patch[i]>127)return false;for(auto v:r.shimmer)if(v>127)return false;return r.free_mix<=1&&r.l1<=127&&r.l2<=127&&r.shimmer[1]<=4&&r.shimmer[6]<=1;}
static inline void preset_encode(const RtalPreset &r,uint8_t *b){memcpy(b,"ERR2",4);memcpy(b+4,r.patch,256);b[260]=r.free_mix;b[261]=r.l1;b[262]=r.l2;memcpy(b+263,r.shimmer,8);uint32_t c=preset_crc(b,271);for(int i=0;i<4;i++)b[271+i]=c>>(8*i);}
static inline bool preset_decode(RtalPreset &r,const uint8_t *b,unsigned n){RtalPreset tmp={};if(n==256){memcpy(tmp.patch,b,256);}else{if(!((n==267&&!memcmp(b,"ERR1",4))||(n==275&&!memcmp(b,"ERR2",4))))return false;uint32_t c=0;for(int i=0;i<4;i++)c|=(uint32_t)b[n-4+i]<<(8*i);if(c!=preset_crc(b,n-4))return false;memcpy(tmp.patch,b+4,256);tmp.free_mix=b[260];tmp.l1=b[261];tmp.l2=b[262];if(n==275)memcpy(tmp.shimmer,b+263,8);}if(!preset_valid(tmp))return false;r=tmp;return true;}
