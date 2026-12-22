/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (NACHTEULE) */
// NACHTEULE - electromechanical piano engine. No samples: every note is a hammer hitting a steel rod in front of a magnet.
// hammer (nonlinear rubber tip, two-way contact) -> tine with tuning spring (4 bending modes, tonebar, sideways plane)
// -> magnetic pickup -> coil -> decimator. Mode ratios and strike weights come from a beam calculation (tools/beam.py).
#pragma once
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstring>
namespace ne {
constexpr double NE_PI=3.14159265358979323846;
constexpr int LO=28, HI=100, NK=HI-LO+1, NM=6;         // 73 keys, E1..E7
inline double lerpTab(const double*x,const double*y,int n,double k){ if(k<=x[0])return y[0]; for(int i=1;i<n;i++) if(k<x[i]) return y[i-1]+(y[i]-y[i-1])*(k-x[i-1])/(x[i]-x[i-1]); return y[n-1]; }
struct Rng{ unsigned s=77; double operator()(){ s=s*1664525u+1013904223u; return (s>>8)/8388608.0-1; } };
struct Voicing{ // what a piano technician can turn
  float voicing=0;   // tine height at the pickup: - fuller, + more overtones
  float distance=0;  // pickup distance: + closer = more growl
  float hammer=0;    // tip hardness
  float bell=1;      // upper bending modes
  float decay=1; float sympathy=1; float mechanics=1; float age=1; float cleanLow=1;
  float spread=0;    // every tine its own place: low left, high right, the bass in the middle; only levels, so mono stays the same
  };
class Engine{
  struct Key{ float re[NM],im[NM],c[NM],s[NM],gh[NM],gd[NM],vs[NM],vt[NM],iw[NM]; // z = velocity + i*omega*q
    float off,oy,S,g,last,hp,hpk,dmp,cut,m1,K; bool held=false,on=false,contact=false; float hx,hv,hm; double f0; float nz; float sp[12]; float off0,S0,K0,hm0,oT,sT,gT,bT,bell=1,ds,dk=1; double A5,tilt; float place=0,pan=0; };
  struct Sym{ float re[2],im[2],c[2],s[2],r[2]; };
  Key k[NK]; Sym sy[NK]; double fs=192000; bool ped=false; float bus=0; float kn[3][2]{},kc[3],ks[3],kr[3]; float dt; Voicing vo;
  float coil[4]{},coil2[4]{},side=0,hist2[256]{}; bool wide=false; float cb[5]; Rng rn; unsigned tick=0;
  int OS=4; float symK=1.6e-7f; int quiet=0; std::vector<float> fir; float hist[256]{}; int hp=0;
public:
  double AH(int m)const{ static const double K[]={24,35,45,50,57,62,65,71,76,81,88,100},A[]={2.0,1.75,1.6,1.4,1.05,.85,.68,.55,.38,.25,.13,.06}; return lerpTab(K,A,12,m); }
  double AS(int m)const{ static const double K[]={24,35,45,50,57,62,65,71,76,81,88,100},A[]={.22,.21,.18,.15,.10,.08,.065,.055,.038,.024,.014,.008}; return lerpTab(K,A,12,m); }
  void prepare(double hostRate,const Voicing&v=Voicing(),unsigned serial=77){ OS=hostRate>64000?2:4; fs=hostRate*OS; symK=(float)(1.6e-7*176400/fs); quiet=1<<30; dt=float(1/fs); vo=v; rn.s=serial; ped=false; bus=0;
    for(int i=0;i<NK;i++) build(i);
    const double kf[3]={118,205,390},kt[3]={.028,.017,.008}; for(int i=0;i<3;i++){ kc[i]=cos(2*NE_PI*kf[i]/fs);ks[i]=sin(2*NE_PI*kf[i]/fs);kr[i]=exp(-1/(kt[i]*fs));kn[i][0]=kn[i][1]=0; }
    double w=2*NE_PI*5200/fs,Q=.8,al=sin(w)/2/Q,a0=1+al; cb[0]=(1-cos(w))/2/a0;cb[1]=2*cb[0];cb[2]=cb[0];cb[3]=-2*cos(w)/a0;cb[4]=(1-al)/a0; memset(coil,0,sizeof coil);
    int N=128; fir.resize(N); double sum=0; for(int i=0;i<N;i++){ double t=i-(N-1)/2.0,fc=.44/OS*1.0,x=2*fc*(t==0?1:sin(2*NE_PI*fc*t)/(2*NE_PI*fc*t)),u=(double)i/(N-1); x*=.42-.5*cos(2*NE_PI*u)+.08*cos(4*NE_PI*u); fir[i]=(float)x; sum+=x; } for(auto&x:fir)x/=(float)sum; memset(hist,0,sizeof hist); memset(hist2,0,sizeof hist2); memset(coil2,0,sizeof coil2); wide=vo.spread>0; }
  void build(int i){ int m=LO+i; Key&q=k[i]; q=Key(); const double age=vo.age; double t=440*pow(2,(m-69)/12.0+rn()*1.6*age/1200); q.f0=t;
    // beam table: spring mass 0.10 .. 0.20 of the rod -> ratios; strike line moves from 0.45 (bass) to 0.25 (treble) of the length
    double r2=7.15+.40*rn()*age, r3=20.1+1.0*rn()*age, r4=37.8+2*rn()*age, xs=std::clamp((double)i/NK,0.,1.);
    const double w2[2]={-3.9,-5.4},w3[2]={3.6,11.0},w4[2]={1.0,-10.8};
    double fr[NM]={t,t+(.08+.13*fabs(rn()))*(rn()>0?1:-1)*age,t+(.10+.20*fabs(rn()))*age,t*r2,t*r3,t*r4};
    double wt[NM]={.82,.18,.30+.1*rn()*age,w2[0]+(w2[1]-w2[0])*xs,w3[0]+(w3[1]-w3[0])*xs,w4[0]+(w4[1]-w4[0])*xs};
    static const double DK[]={24,35,45,50,57,62,65,71,76,81,88,100},DR[]={1.5,1.5,1.7,2.3,3.0,3.6,4.0,4.8,6.0,6.8,9,20};
    double d=lerpTab(DK,DR,12,m)*(1+.12*rn()*age), lo=pow(2,(60-m)/24.0);
    const double lb=pow(lo,.3); // the bell is a short flash, in the bass too: its tones lie beside every harmony
    double db[NM]={d,d*1.9,d*1.25,150/lb+d,330/lb+d,600/lb+d}, dd[NM]={116/pow(lo,.8),97/pow(lo,.8),109/pow(lo,.8),435,725,900};
    double L=.1456*sqrt(43.65/t), mb=7850*NE_PI*.76e-3*.76e-3*L; q.m1=float(1/mb);
    for(int n=0;n<NM;n++){ bool ok=fr[n]<16000; double w=2*NE_PI*fr[n]; q.c[n]=ok?(float)cos(w/fs):0;q.s[n]=ok?(float)sin(w/fs):0;q.iw[n]=(float)(1/w);q.gh[n]=(float)pow(10,-db[n]/20/fs);q.gd[n]=(float)pow(10,-(db[n]+dd[n])/20/fs);
      double strike=1.0*(1-.45*xs), tip=2.0; q.vs[n]=(float)strike; q.vt[n]=(float)(ok?wt[n]*tip:0); if(n>0&&n<3)q.vs[n]*=.25f; if(n>=3)q.vs[n]*=(float)(.13/(1+pow(2.,(m-66)/6.0))*pow(10,-std::max(0,55-m)*.55/20)); }
    { const double w=std::clamp((m-43)/17.,0.,1.),at=i*.492+.6; /* worked out over the usual chords from C3 up: none leans to one side */ q.place=(float)std::clamp(w*w*(3-2*w)*(.25*std::clamp((m-70)/26.,-1.,1.)+.55*(2*(at-std::floor(at))-1)),-.85,.85); q.pan=q.place*vo.spread; }
    q.off=(float)((.21-.0012*(m-60))*(1+.14*rn()*age)); q.oy=(float)(.18+.08*rn()*age);
    { static const double HK_[]={28,40,48,60,72,84,100},HT[]={.085,.12,.15,.19,.22,.25,.3}; // contact time of a hard stroke as part of a period, graded like the real tips
      double T=lerpTab(HK_,HT,7,m)/t,h=.35*mb,mr=h*mb/(h+mb); q.hm=(float)h; q.K=(float)(1.5*mr/3.0*pow(3.2/T,3)); }
    // calibrate: swing at the pickup for the hardest stroke (measured on a real instrument), loudness of a medium stroke
    q.S=1; q.g=1; const int G=14; double spd[G],sw[G]; Key keep=q; // measure the swing for 14 hammer speeds, then invert: even dynamics on every key
    for(int a=0;a<G;a++){ spd[a]=.06*pow(3.6/.06,a/(G-1.0)); q=keep; q.dmp=0; hit(q,(float)spd[a]); double pk=0; int N=int(fs*(.012+1.6/t)); for(int j=0;j<N;j++){ float x,y; step(q,x,y,1.f); double u=0; for(int n=0;n<2;n++)u+=q.vt[n]*q.iw[n]*std::sqrt(q.im[n]*q.im[n]+q.re[n]*q.re[n]); pk=u; } // free swing after the hammer has left
      sw[a]=std::max(pk,a?sw[a-1]*1.02:0); }
    q=keep; double lg[G],ls[G]; for(int a=0;a<G;a++){lg[a]=log(sw[a]);ls[a]=log(spd[a]);} double top=exp(lerpTab(ls,lg,G,log(3.0))); q.S=(float)(AH(m)/top);
    for(int a=0;a<12;a++){ double r=AS(m)/AH(m),v=a/11.0; q.sp[a]=(float)exp(lerpTab(lg,ls,G,log(top*pow(r,(1-v)/.8)))); }
    q.tilt=m<57?(57-m)*.12:m>74?3.6-(m-74)*.25:m>60?(m-60)*.26:0; q.A5=AS(m)*pow(AH(m)/AS(m),.55); q.off0=q.off; q.S0=q.S; q.K0=q.K; q.ds=1; voice(q); q.off=q.oT;q.S=q.sT;q.g=q.gT;q.bell=q.bT; q.dmp=1; q.hpk=(float)(1-exp(-2*NE_PI*t*1.1/fs)); q.last=field(-q.off,-q.oy);
    for(int h=0;h<2;h++){ double w=2*NE_PI*t*(h+1)*(1+rn()*.0004); sy[i].c[h]=(float)cos(w/fs);sy[i].s[h]=(float)sin(w/fs);sy[i].r[h]=(float)pow(10,-d*1.2/20/fs);sy[i].re[h]=sy[i].im[h]=0; } }
  // the technician's screws, live: targets per key, the audio thread glides there
  void voice(Key&q){ double sc=pow(1.6,vo.distance),A=q.A5*sc,o=std::clamp(q.off0-.13*vo.voicing,.02,1.),e=0,p0=0; for(int j=0;j<=256;j++){ double x=A*sin(2*NE_PI*j/256)-o,u=1+x*x+q.oy*q.oy,p=1/(u*sqrt(u)); if(j){double y=(p-p0)*256*q.f0; e+=y*y;} p0=p; }
    q.oT=(float)o;q.sT=(float)(q.S0*sc);q.gT=(float)(pow(10,q.tilt/20)*.035*fs/sqrt(e/256));q.bT=vo.bell;q.K=(float)(q.K0*pow(8,vo.hammer)); q.ds=vo.decay; }
  void setVoicing(const Voicing&v){ bool ch=v.voicing!=vo.voicing||v.distance!=vo.distance||v.hammer!=vo.hammer||v.bell!=vo.bell||v.decay!=vo.decay; vo=v; if(ch)todo=NK; }
  int todo=0;
  static inline float field(float a,float b){ float u=1+a*a+b*b; return 1/(u*std::sqrt(u)); }
  void hit(Key&q,float speed){ q.hv=speed; float x=0; for(int n=0;n<NM;n++) x+=q.vs[n]*q.im[n]*q.iw[n]; q.hx=x; q.contact=true; q.on=true; q.nz=0; }
  void strike(Key&q,float v){ float f=v*11; int a=std::min(10,(int)f); hit(q,q.sp[a]*std::pow(q.sp[a+1]/q.sp[a],f-a)); }
  int m_(const Key&q)const{ return (int)std::lround(69+12*std::log2(q.f0/440)); }
  inline void step(Key&q,float&x,float&y,float open){ // one oversampled tick of one key
    float F=0; if(q.contact){ float sx=0,sv=0; for(int n=0;n<NM;n++){ sx+=q.vs[n]*q.im[n]*q.iw[n]; sv+=q.vs[n]*q.re[n]; } float c=q.hx-sx; if(c>0){ q.nz=1; F=q.K*c*c*std::max(0.f,1+.45f*(q.hv-sv)); F=std::min(F,q.hm*3.f/(dt*6)); } else if(q.nz>0) q.contact=false; q.hv-=F/q.hm*dt; q.hx+=q.hv*dt; if(q.hv<-.5f&&c<=0)q.contact=false; }
    float J=F*q.m1*dt; x=y=0; for(int n=0;n<NM;n++){ float gh=1-(1-q.gh[n])*q.dk, r=gh+(q.gd[n]-gh)*q.dmp, a=q.re[n]+J*q.vs[n], b=q.im[n]; q.re[n]=(a*q.c[n]-b*q.s[n])*r; q.im[n]=(a*q.s[n]+b*q.c[n])*r; float d=q.vt[n]*q.im[n]*q.iw[n]; if(n==2)y=d; else if(n<3)x+=d; else x+=d*q.bell; } }
  void noteOn(int m,float v,float cut=0){ while(m<LO)m+=12; while(m>HI)m-=12; quiet=0; Key&q=k[m-LO]; if(!q.on){ q.off=q.oT;q.S=q.sT;q.g=q.gT;q.bell=q.bT; q.last=field(-q.off,-q.oy);} strike(q,std::clamp(v,.02f,1.f)); q.held=true; q.cut=cut*vo.cleanLow; float a=(.00055f*v*v+.0001f)*vo.mechanics; kn[0][1]+=a;kn[1][1]+=a*.8f;kn[2][1]+=a*.5f*v; }
  void noteOff(int m){ while(m<LO)m+=12; while(m>HI)m-=12; Key&q=k[m-LO]; if(q.held){ kn[0][1]+=.00025f*vo.mechanics; kn[1][1]-=.00015f*vo.mechanics; } q.held=false; }
  void pedal(bool p){ ped=p; }
  bool silent()const{ return quiet>(int)(fs/OS); }
  float level(int i)const{ return lv[i]; }  // 0..1, for the panel
  bool open(int i)const{ return k[i].held||(ped&&lv[i]>1e-4f); }
  float lv[NK]{};
  void allOff(){ ped=false; for(auto&q:k)q.held=false; }
  void panic(){ prepare(fs/OS,vo); }
  bool busy=false;
  float tick1(){ float out=0,sd=0; tick++; busy=false;
    for(int i=0;i<NK;i++){ Key&q=k[i]; bool open=q.held||ped;
      if(q.on){ busy=true; q.dmp+=((open?0.f:1.f)-q.dmp)*(dt/.006f); float x,y; const float gl=dt*25; q.off+=(q.oT-q.off)*gl;q.S+=(q.sT-q.S)*gl;q.g+=(q.gT-q.g)*gl;q.bell+=(q.bT-q.bell)*gl;q.dk=1/q.ds; step(q,x,y,open); float p=field(x*q.S-q.off,y*q.S-q.oy),d=(p-q.last)*q.g; q.last=p; q.hp+=(d-q.hp)*q.hpk; { const float o=d-q.cut*q.hp; q.pan+=(q.place*vo.spread-q.pan)*gl; out+=o; sd+=o*q.pan; }
        if(((tick+i)&2047)==0&&!q.contact){ float e=0; for(int n=0;n<NM;n++)if((std::fabs(q.re[n])+std::fabs(q.im[n]))*q.iw[n]*q.S<1e-9f)q.re[n]=q.im[n]=0; for(int n=0;n<NM;n++)e=std::max(e,(std::fabs(q.re[n])+std::fabs(q.im[n]))*q.iw[n]*2*q.S); lv[i]=e; if(e<2e-6f){ q.on=false; lv[i]=0; for(int n=0;n<NM;n++)q.re[n]=q.im[n]=0; } } }
      else q.dmp=open?0.f:1.f; }
    float sum=out; if(vo.sympathy>0) for(int i=0;i<NK;i++){ Key&q=k[i]; Sym&w=sy[i]; bool open=q.held||ped; float am=std::fabs(w.re[0])+std::fabs(w.im[0]); if(am<1e-6f&&!open){ w.re[0]=w.im[0]=w.re[1]=w.im[1]=0; continue; } if(am>2e-6f)busy=true; for(int h=0;h<2;h++){ float r=open?w.r[h]:.9998f,a=w.re[h]+(q.held?0:bus*(h?.35f:1.f)*symK*vo.sympathy); float n=(a*w.c[h]-w.im[h]*w.s[h])*r; w.im[h]=(a*w.s[h]+w.im[h]*w.c[h])*r; w.re[h]=n; out+=n; sd+=n*q.pan; } }
    bus=sum; for(int i=0;i<3;i++){ float a=kn[i][0]*kc[i]-kn[i][1]*ks[i],b=kn[i][0]*ks[i]+kn[i][1]*kc[i]; kn[i][0]=a*kr[i];kn[i][1]=b*kr[i]; out+=kn[i][0]; }
    float z=cb[0]*out+cb[1]*coil[0]+cb[2]*coil[1]-cb[3]*coil[2]-cb[4]*coil[3]; coil[1]=coil[0];coil[0]=out;coil[3]=coil[2];coil[2]=z;
    side=0; if(wide){ side=cb[0]*sd+cb[1]*coil2[0]+cb[2]*coil2[1]-cb[3]*coil2[2]-cb[4]*coil2[3]; coil2[1]=coil2[0];coil2[0]=sd;coil2[3]=coil2[2];coil2[2]=side; } return z; }
  float process(){ float m,s; process(m,s); return m; }
  // m: all tines; s: the difference, left = m-s, right = m+s
  void process(float&m,float&s){ m=s=0; if(todo>0) voice(k[--todo]); if(silent())return; if(vo.spread>0)wide=true; quiet=busy?0:quiet+1; for(int j=0;j<OS;j++){ hist[hp]=tick1(); hist2[hp]=side; hp=(hp+1)&255; } int n=(int)fir.size(); for(int i=0;i<n;i++)m+=fir[i]*hist[(hp-1-i)&255]; if(wide)for(int i=0;i<n;i++)s+=fir[i]*hist2[(hp-1-i)&255]; }
};
}
