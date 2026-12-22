/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
// stereo chorus (two bucket-brigade lines), warm delay, reverb, output guard
#pragma once
#include "Engine.h"
namespace ne {
struct Line{ std::vector<float> b; int w=0,m=0; void size(int n){ int s=1; while(s<n)s*=2; b.assign(s,0); m=s-1; w=0; } void put(float x){ b[w]=x; w=(w+1)&m; }
  float get(float d)const{ int i=(int)d; float f=d-i; auto at=[&](int k){ return b[(w-1-k)&m]; }; float a=at(i-1),c=at(i),e=at(i+1),g=at(i+2); return c+f*(.5f*(e-a)+f*(a-2.5f*c+2*e-.5f*g+f*(1.5f*(c-e)+.5f*(g-a)))); } };
struct FxParams{ float choRate=.5f,choDepth=.5f,choMix=0,dlTime=.38f,dlFb=.35f,dlMix=0,rvDecay=2.4f,rvTone=.45f,rvMix=0; };
// a warm plate: predelay, four diffusers a side, 16 slowly drifting lines in a lossless ring, highs and lows fade faster than the middle
class Reverb{ static constexpr int N=16; double fs=48000; Line pre[2],df[2][4],ln[N]; float dl[2][4],len[N],g[N],lp[N]{},lo[N]{},ph[N],inc[N],T=2.4f,tone=.45f,ka=.3f,kb=.02f,in=1,hp[2]{},tl[2]{}; int calm=1<<30;
public: void prepare(double r){ fs=r; static const float D[2][4]={{4.77f,3.60f,12.73f,9.31f},{5.03f,3.39f,12.11f,9.83f}}; static const float M[N]={31.1f,34.3f,37.9f,40.7f,44.9f,48.1f,52.7f,56.3f,60.1f,65.9f,70.3f,75.7f,80.9f,87.1f,93.7f,101.3f};
    for(int c=0;c<2;c++){ pre[c].size((int)(.05*r)); for(int i=0;i<4;i++){ dl[c][i]=(float)(D[c][i]*.001*r); df[c][i].size((int)(.02*r)); } } for(int i=0;i<N;i++){ len[i]=(float)(M[i]*.001*r); ln[i].size((int)(.11*r)); ph[i]=i*.391f-std::floor(i*.391f); inc[i]=(float)((.11+.03*i)/r); } reset(); shape(); }
  void reset(){ for(auto&c:pre)std::fill(c.b.begin(),c.b.end(),0.f); for(auto&c:df)for(auto&l:c)std::fill(l.b.begin(),l.b.end(),0.f); for(auto&l:ln)std::fill(l.b.begin(),l.b.end(),0.f); memset(lp,0,sizeof lp);memset(lo,0,sizeof lo);memset(hp,0,sizeof hp);memset(tl,0,sizeof tl); calm=1<<30; }
  void shape(){ for(int i=0;i<N;i++)g[i]=(float)std::pow(10.,-3*len[i]/fs/T); ka=(float)(1-std::exp(-2*NE_PI*std::min(1700*std::pow(6.5,(double)tone),fs*.4)/fs)); kb=(float)(1-std::exp(-2*NE_PI*170/fs)); in=.42f*std::pow(2.4f/T,.4f); }
  void set(float t,float to){ if(std::fabs(t-T)<.002f&&std::fabs(to-tone)<.002f)return; T+=(t-T)*.08f; tone+=(to-tone)*.08f; shape(); }
  void run(const float*x,float*y){ if(std::fabs(x[0])+std::fabs(x[1])>1e-6f)calm=0; if(calm>(int)fs){ y[0]=y[1]=0; return; }
    float q[2]; for(int c=0;c<2;c++){ pre[c].put(x[c]); float v=pre[c].get((float)(.017*fs)); hp[c]+=(v-hp[c])*(float)(2*NE_PI*110/fs); v-=hp[c]; for(int i=0;i<4;i++){ float z=df[c][i].b[(df[c][i].w-(int)dl[c][i])&df[c][i].m],k=i<2?.7f:.6f,u=v-k*z; df[c][i].put(u); v=z+k*u; } q[c]=v*in; }
    float v[N]; for(int i=0;i<N;i++){ ph[i]+=inc[i]; if(ph[i]>=1)ph[i]-=1; float w=ph[i]<.5f?ph[i]*4-1:3-ph[i]*4; w=w*(1.5f-.5f*w*w); float z=ln[i].get(len[i]-3-(float)(.0012*fs)*(1+w)); lp[i]+=(z-lp[i])*ka; lo[i]+=(lp[i]-lo[i])*kb; v[i]=(lp[i]-.22f*lo[i])*g[i]; }
    float a=0,b=0; for(int i=0;i<N;i++){ float s=(i>>1)&1?-1.f:1.f; if(i&1)b+=s*v[i]; else a+=s*v[i]; }
    for(int h=1;h<N;h*=2)for(int i=0;i<N;i+=2*h)for(int j=i;j<i+h;j++){ float m=v[j],n=v[j+h]; v[j]=m+n; v[j+h]=m-n; }
    for(int i=0;i<N;i++)ln[i].put(v[i]*.25f+(i&1?q[1]:q[0])*((i>>2)&1?-1.f:1.f));
    y[0]=.5f*a+.25f*q[0]; y[1]=.5f*b+.25f*q[1]; if(std::fabs(a)+std::fabs(b)>2e-6f)calm=0; else calm++; }
};
// output guard at -3 dBFS that sees 1.5 ms ahead: the level glides down before a peak arrives, it never bites into a wave
struct Guard{ int n=72,w=0,hold=0; std::vector<float> d[2],h; float low=1,rel=0; double sum=0;
  void prepare(double r){ n=std::max(16,(int)(.0015*r)); rel=(float)(1-std::exp(-1/(.25*r))); reset(); }
  void reset(){ for(auto&v:d)v.assign(n,0.f); h.assign(n,1.f); sum=n; low=1; hold=0; w=0; }
  void run(float*x,float a){ const float want=a>.69f?.69f/a:1.f; if(want<=low){ low=want; hold=n; } else if(hold>0)hold--; else low+=(1-low)*rel;
    sum+=low-h[w]; h[w]=low; const float g=(float)(sum/n); for(int i=0;i<2;i++){ float y=d[i][w]; d[i][w]=x[i]; x[i]=std::clamp(y*g,-.7f,.7f); } if(++w>=n){ w=0; sum=0; for(float v:h)sum+=v; } } };
class Fx{ double fs=48000,cp=0,cq=0,jt=0; Reverb rv; bool wet=false; Line c[2],d[2]; float clp[2]{},chp[2]{},dlp[2]{},dhp[2]{},t=0,mx[3]{}; Guard gd; FxParams p; int idleN=0;
public: void prepare(double r){ fs=r; for(auto&l:c)l.size((int)(.05*r)); for(auto&l:d)l.size((int)(1.4*r)); t=(float)(p.dlTime*r); rv.prepare(r); gd.prepare(r); reset(); }
  void reset(){ for(auto&l:c)std::fill(l.b.begin(),l.b.end(),0.f); for(auto&l:d)std::fill(l.b.begin(),l.b.end(),0.f); memset(clp,0,sizeof clp);memset(chp,0,sizeof chp);memset(dlp,0,sizeof dlp);memset(dhp,0,sizeof dhp);gd.reset(); rv.reset(); }
  void set(const FxParams&q){ p=q; rv.set(q.rvDecay,q.rvTone); }
  void run(float&L,float&R){ float x[2]={L,R}; const float g=(float)(20/fs); mx[0]+=(p.choMix-mx[0])*g;mx[1]+=(p.rvMix-mx[1])*g;mx[2]+=(p.dlMix-mx[2])*g;
    cp+=p.choRate/fs;cp-=std::floor(cp); cq+=2.7*p.choRate/fs;cq-=std::floor(cq);
    for(int i=0;i<2;i++)c[i].put(x[i]); // the bass never swims: only what is above 180 Hz is doubled
    if(mx[0]>1e-4f){ float o[2]; for(int i=0;i<2;i++){ double q=2*NE_PI*(cp+.5*i); float dl=(float)((8.5+2.6*p.choDepth*(std::sin(q)+.25*std::sin(2*NE_PI*(cq+.37*i))))*.001*fs),y=c[i].get(dl); clp[i]+=(y-clp[i])*(float)std::min(1.0,2*NE_PI*5200/fs); chp[i]+=(clp[i]-chp[i])*(float)(2*NE_PI*180/fs); o[i]=clp[i]-chp[i]; } x[0]+=mx[0]*(.8f*o[0]-.25f*o[1]);x[1]+=mx[0]*(.8f*o[1]-.25f*o[0]); }
    t+=((float)(p.dlTime*fs)-t)*(float)(3/fs); jt+=.31/fs;jt-=std::floor(jt); { float w=(float)(std::sin(2*NE_PI*jt)*.00035*fs),y0=d[0].get(std::max(8.f,t+w)),y1=d[1].get(std::max(8.f,t-w)); float y[2]={y0,y1},in=.5f*(x[0]+x[1]); for(int i=0;i<2;i++){ dlp[i]+=(y[i]-dlp[i])*(float)std::min(1.0,2*NE_PI*2900/fs); dhp[i]+=(dlp[i]-dhp[i])*(float)(2*NE_PI*150/fs); y[i]=dlp[i]-dhp[i]; }
      auto sat=[](float v){ return v/std::sqrt(1+v*v); }; d[0].put(sat(in+y[1]*p.dlFb));d[1].put(sat(y[0]*(p.dlFb>.02f?.85f:.85f))); x[0]+=mx[2]*y[0];x[1]+=mx[2]*y[1]; }
    if(mx[1]<=1e-4f){ if(wet){ rv.reset(); wet=false; } } else { wet=true; float y[2]; rv.run(x,y); const float m=mx[1],dry=1-.45f*m*m; for(int i=0;i<2;i++)x[i]=x[i]*dry+m*1.1f*y[i]; }
    float a=std::max(std::fabs(x[0]),std::fabs(x[1])); if(!(a<1e6f)){ reset(); L=R=0; return; } // broken numbers: silence, clean start
    gd.run(x,a); L=x[0];R=x[1]; }
  int latency()const{ return gd.n; }
};
}
