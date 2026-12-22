/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
// stereo chorus (two bucket-brigade lines), four-stage phaser, warm delay, output guard
#pragma once
#include "Engine.h"
namespace ne {
struct Line{ std::vector<float> b; int w=0,m=0; void size(int n){ int s=1; while(s<n)s*=2; b.assign(s,0); m=s-1; w=0; } void put(float x){ b[w]=x; w=(w+1)&m; }
  float get(float d)const{ int i=(int)d; float f=d-i; auto at=[&](int k){ return b[(w-1-k)&m]; }; float a=at(i-1),c=at(i),e=at(i+1),g=at(i+2); return c+f*(.5f*(e-a)+f*(a-2.5f*c+2*e-.5f*g+f*(1.5f*(c-e)+.5f*(g-a)))); } };
struct FxParams{ float choRate=.5f,choDepth=.5f,choMix=0,phRate=.3f,phDepth=.7f,phMix=0,dlTime=.38f,dlFb=.35f,dlMix=0; };
class Fx{ double fs=48000,cp=0,pp=0,jt=0; Line c[2],d[2]; float clp[2]{},chp[2]{},ap[2][4]{},dlp[2]{},dhp[2]{},t=0,fbk[2]{},mx[3]{},gain=1; FxParams p; int idleN=0;
public: void prepare(double r){ fs=r; for(auto&l:c)l.size((int)(.05*r)); for(auto&l:d)l.size((int)(1.4*r)); t=(float)(p.dlTime*r); reset(); }
  void reset(){ for(auto&l:c)std::fill(l.b.begin(),l.b.end(),0.f); for(auto&l:d)std::fill(l.b.begin(),l.b.end(),0.f); memset(clp,0,sizeof clp);memset(chp,0,sizeof chp);memset(ap,0,sizeof ap);memset(dlp,0,sizeof dlp);memset(dhp,0,sizeof dhp);memset(fbk,0,sizeof fbk);gain=1; }
  void set(const FxParams&q){ p=q; }
  void run(float&L,float&R){ float x[2]={L,R}; const float g=(float)(20/fs); mx[0]+=(p.choMix-mx[0])*g;mx[1]+=(p.phMix-mx[1])*g;mx[2]+=(p.dlMix-mx[2])*g;
    cp+=p.choRate/fs;cp-=std::floor(cp); pp+=p.phRate/fs;pp-=std::floor(pp);
    if(mx[1]>1e-4f) for(int i=0;i<2;i++){ float l=(float)std::sin(2*NE_PI*(pp+.18*i)),f=520*std::pow(2.f,1.6f*p.phDepth*l),k=(float)std::tan(NE_PI*std::min((double)f,fs*.4)/fs); k=(k-1)/(k+1); float y=x[i]+fbk[i]*.25f; for(int s=0;s<4;s++){ float v=y-k*ap[i][s],o=k*v+ap[i][s]; ap[i][s]=v; y=o; } fbk[i]=y; x[i]=x[i]*(1-.5f*mx[1])+y*.5f*mx[1]; }
    for(int i=0;i<2;i++)c[i].put(x[i]); // the bass never swims: only what is above 180 Hz is doubled
    if(mx[0]>1e-4f){ float o[2]; for(int i=0;i<2;i++){ double q=2*NE_PI*(cp+.5*i); float dl=(float)((8.5+2.6*p.choDepth*(std::sin(q)+.25*std::sin(2.7*q)))*.001*fs),y=c[i].get(dl); clp[i]+=(y-clp[i])*(float)std::min(1.0,2*NE_PI*5200/fs); chp[i]+=(clp[i]-chp[i])*(float)(2*NE_PI*180/fs); o[i]=clp[i]-chp[i]; } x[0]+=mx[0]*(.8f*o[0]-.25f*o[1]);x[1]+=mx[0]*(.8f*o[1]-.25f*o[0]); }
    t+=((float)(p.dlTime*fs)-t)*(float)(3/fs); jt+=.31/fs;jt-=std::floor(jt); { float w=(float)(std::sin(2*NE_PI*jt)*.00035*fs),y0=d[0].get(std::max(8.f,t+w)),y1=d[1].get(std::max(8.f,t-w)); float y[2]={y0,y1},in=.5f*(x[0]+x[1]); for(int i=0;i<2;i++){ dlp[i]+=(y[i]-dlp[i])*(float)std::min(1.0,2*NE_PI*2900/fs); dhp[i]+=(dlp[i]-dhp[i])*(float)(2*NE_PI*150/fs); y[i]=dlp[i]-dhp[i]; }
      auto sat=[](float v){ return v/std::sqrt(1+v*v); }; d[0].put(sat(in+y[1]*p.dlFb));d[1].put(sat(y[0]*(p.dlFb>.02f?.85f:.85f))); x[0]+=mx[2]*y[0];x[1]+=mx[2]*y[1]; }
    float a=std::max(std::fabs(x[0]),std::fabs(x[1])); if(!(a<1e6f)){ reset(); L=R=0; return; } // broken numbers: silence, clean start
    float want=a>.7f?.7f/a:1; gain=want<gain?want:gain+(want-gain)*(float)(6/fs); L=x[0]*gain;R=x[1]*gain; }
};
}
