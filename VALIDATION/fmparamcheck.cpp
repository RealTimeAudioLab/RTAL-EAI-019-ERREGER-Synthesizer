// SPDX-License-Identifier: GPL-3.0-only
#include "rtal_osc_params.h"
#include "init_patch.h"
#include <cstdio>
int main(){unsigned n=0;for(unsigned p=0;p<PAGE_COUNT;p++)for(auto &d:params[p])if(d.name){++n;if(d.kind==PK_CLKSRC||d.kind==PK_BANK||d.kind==PK_SLOT||d.kind==PK_ACTION||d.kind>=PK_MCHAN)continue;if(d.id>=258)continue;if(d.lo>d.hi||INIT_PATCH[d.id]<d.lo||INIT_PATCH[d.id]>d.hi)return 1;}std::printf("pages=%u controls=%u initial values in range\n",PAGE_COUNT,n);return 0;}
