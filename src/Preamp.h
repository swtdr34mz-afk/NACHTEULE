/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
// clean solid-state preamp: compressor -> soft diode drive (off at 0) -> LOW 75 Hz / MID sweep / HIGH 3 kHz -> tremolo with 4 waves
#pragma once
#include <cmath>
#include <algorithm>
#include "Engine.h"
namespace ne {
struct PreParams{ float comp=0,drive=0,low=0,mid=0,midHz=600,high=0,topHz=9000,panRate=1,panDepth=.4f,vol=0; int panWave=3; };
class Preamp{ struct Bq{ double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0; float run(float x){ double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return (float)y; }
    void pk(double fs,double f,double g,double Q){ double A=pow(10,g/40),w=2*NE_PI*f/fs,al=sin(w)/2/Q,a0=1+al/A; b0=(1+al*A)/a0;b1=-2*cos(w)/a0;b2=(1-al*A)/a0;a1=b1;a2=(1-al/A)/a0; }
    void lp(double fs,double f){ double w=2*NE_PI*std::min(f,fs*.45)/fs,al=sin(w)/1.4142,a0=1+al; b0=(1-cos(w))/2/a0;b1=2*b0;b2=b0;a1=-2*cos(w)/a0;a2=(1-al)/a0; } } eq[4][2];
  double fs=48000,ph=0; float env=0,g=1,x1[2]{},pan=0; PreParams p;
 public:
  float sway()const{ return pan; }
 private:
  static double F1(double x){ return std::sqrt(1+x*x); }
public:
  void prepare(double r){ fs=r; set(p); } void phase(double x){ ph=x; }
  void set(const PreParams&q){ p=q; for(int c=0;c<2;c++){ eq[0][c].pk(fs,75,q.low,.6);eq[1][c].pk(fs,q.midHz,q.mid,.6);eq[2][c].pk(fs,3000,q.high,.6);eq[3][c].lp(fs,q.topHz); } }
  void run(float x,float&L,float&R){ run(x,0,L,R); }
  void run(float x,float s,float&L,float&R){ float y[2]={x-s,x+s};
    env+=(x*x-env)*(float)(1/(.02*fs)); if(p.comp>.0005f){ float l=std::sqrt(env)+1e-6f,th=.06f,t=l>th?std::pow(l/th,-.6f*p.comp):1; g+=(t-g)*(float)(1/(.03*fs)); for(float&v:y)v*=g*(1+p.comp); }
    if(p.drive>.0005f){ const float k=1+7*p.drive,down=std::pow(k,-.7f); for(int c=0;c<2;c++){ float u=y[c]*k+.12f*p.drive; double d=u-x1[c]; float v=(float)(std::fabs(d)>1e-5?(F1(u)-F1(x1[c]))/d:u/F1(u)); x1[c]=u; y[c]=(v-.12f*p.drive)*down; } }
    for(auto&e:eq)for(int c=0;c<2;c++)y[c]=e[c].run(y[c]);
    ph+=p.panRate/fs; ph-=std::floor(ph); float w=p.panWave==0?(ph<.5?1.f:-1.f):p.panWave==1?(float)(2*ph-1):p.panWave==2?(float)(ph<.5?4*ph-1:3-4*ph):(float)std::sin(2*NE_PI*ph);
    pan+=(w-pan)*(float)std::min(1.0,2*NE_PI*std::max(60.f,p.panRate*4)/fs); /* louder and softer, both sides alike (it wandered from left to right up to 1.4); the power stays the same on average */ const float a=std::clamp(1+p.panDepth*pan,0.f,2.f)*(float)(NE_PI/4),v=std::pow(10.f,p.vol/20)*1.41421f*std::sin(a); L=y[0]*v;R=y[1]*v; }
};
// a tired power supply: a hard chord pulls the level down a little, then it blooms again. Slow enough never to bend a wave.
class Sag{ double fs=48000; float a=0,b=0,amt=0,to=0; public: void prepare(double r){ fs=r; a=b=0; amt=to; } void set(float s){ to=s; }
  void run(float&l,float&r){ amt+=(to-amt)*(float)(8/fs); if(amt<1e-4f){ a=b=0; return; } a+=(.5f*(l*l+r*r)-a)*(float)(1/(.015*fs)); const float e=std::sqrt(a); b+=(e-b)*(float)(1/((e>b?.045:.38)*fs)); const float g=(1+.55f*amt)/(1+2.2f*amt*b); l*=g; r*=g; } };
}
