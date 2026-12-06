// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
struct RtalClock {
 uint32_t last=0, sum=0, periods[24]={}; unsigned count=0, pos=0; bool seen=false, stopped=false; float display=0;
 void reset(){last=0;sum=0;count=pos=0;seen=false;display=0;}
 void tick(uint32_t now){
   if(seen){uint32_t dt=now-last;
     if(dt>=6000 && dt<=150000){if(count==24)sum-=periods[pos];else count++;periods[pos]=dt;sum+=dt;pos=(pos+1)%24;
       float b=bpm(); if(count>=4)display=display>0?display+.05f*(b-display):b;
     } else if(dt>150000){reset();}
   } last=now;seen=true;
 }
 void expire(uint32_t now){if(seen && now-last>600000)reset();}
 bool valid()const{return count>=4 && sum>0;}
 float bpm()const{return sum?2500000.f*count/sum:0.f;}
};
