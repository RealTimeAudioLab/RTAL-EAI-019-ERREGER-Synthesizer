// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Original measured balance curve; independent LEVEL mode uses linear gains.
static inline float rtal_balance_gain(unsigned osc, float bal) {
    static const float g[2][17] = {
      {1.f,.9661f,.9441f,.9226f,.8913f,.8710f,.8414f,.8128f,.7943f,.6918f,.5957f,.4955f,.3936f,.2951f,.1972f,.0989f,0.f},
      {0.f,.1000f,.1995f,.2985f,.3981f,.4955f,.5957f,.6998f,.7943f,.8222f,.8511f,.8710f,.9016f,.9226f,.9550f,.9772f,1.f}};
    if(bal<0.f) bal=0.f; if(bal>127.f) bal=127.f;
    int i=(int)(bal*.125f); if(i>15)i=15;
    float f=i==15?(bal-120.f)*(1.f/7.f):bal*.125f-(float)i;
    return g[osc][i]+f*(g[osc][i+1]-g[osc][i]);
}
