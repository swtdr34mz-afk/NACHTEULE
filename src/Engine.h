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
#include "Simd.h"
namespace ne {
constexpr double NE_PI=3.14159265358979323846;
constexpr int LO=21, HI=108, NK=HI-LO+1, NM=6;         // 88 keys, A0..C8
constexpr int E1=28-LO, SHOWN=73;                       // the panel shows the 73 from E1 to E7
inline double lerpTab(const double*x,const double*y,int n,double k){ if(k<=x[0])return y[0]; for(int i=1;i<n;i++) if(k<x[i]) return y[i-1]+(y[i]-y[i-1])*(k-x[i-1])/(x[i]-x[i-1]); return y[n-1]; }
struct Rng{ unsigned s=77; double operator()(){ s=s*1664525u+1013904223u; return (s>>8)/8388608.0-1; } };
/* the knobs DECAY (0.3 .. 2) and NOISE (0 .. 2): even steps for the ear, so both ends are clearly heard. DECAY 1 .. 1.3 is as it reads. */
inline float decayOf(float k){ const float u=std::max(0.f,(k-1.3f)/.7f),d=std::max(0.f,(1-k)/.7f); return k*(1+1.2f*u*u)*(1-.55f*d*d); }
inline float noiseOf(float k){ return k*std::pow(10.f,20.f*std::pow(std::max(0.f,k)*.5f,2.5f)/20); }
/* where a knob of version 1.0 stands on the new way, so that an older project or sound keeps its tone */
template<class F> inline float standsAt(F f,float old,float lo,float hi){ for(int i=0;i<30;i++){ const float m=.5f*(lo+hi); (f(m)<old?lo:hi)=m; } return .5f*(lo+hi); }
inline float clickOf(float k){ const float u=std::clamp((k-.8f)/1.2f,0.f,1.f); return u*u*.9f; }
struct Voicing{ // what a piano technician can turn
  float voicing=0;   // tine height at the pickup: - fuller, + more overtones
  float distance=0;  // pickup distance: + closer = more growl
  float hammer=0;    // tip hardness
  float bell=1;      // upper bending modes
  float decay=1; float sympathy=1; float mechanics=1; float click=0; float age=1; float cleanLow=1;
  float spread=0;    // every tine its own place: low left, high right, the bass in the middle; only levels, so mono stays the same
  };
class Engine{
  struct Key{ double f1=0,w0[NM]{}; float tune=0; float re[NM],im[NM],c[NM],s[NM],gh[NM],gd[NM],vs[NM],vt[NM],iw[NM]; // z = velocity + i*omega*q
    float off,oy,S,g,last,hp,hpk,dmp,cut,cutT=0,m1,K; bool held=false,on=false,contact=false; float hx,hv,hm; double f0; float nz; float sp[12]; float off0,S0,K0,hm0,oT,sT,gT,bT,bell=1,ds,dk=1; double A5,tilt; float thud=1; /* the noise of a softer key is softer too */ float place=0,pan=0; };
  static constexpr int NP=(NK+3)/4*4,MAX=32; // the other tines' answer, all keys side by side, at the host's rate
  struct Sym{ float re[2][NP]{},im[2][NP]{},c[2][NP]{},s[2][NP]{},r[2][NP]{}; };
  Key k[NK]; Sym sy; float cl=.9992f; double fs=192000; bool ped=false; float rest=1; /* how firmly the dampers lie on the tines: 1 pedal up .. 0 all lifted */ static constexpr int NN=4; float kn[NN][2]{},kc[NN],ks[NN],kr[NN]; float dt; Voicing vo;
  float coil[4]{},coil2[4]{},hist2[256+128]{}; bool wide=false; float cb[5]; Rng rn; unsigned turn=0;
  double symw[2][NP]{}; int look=0; int OS=4; float symK=1.6e-7f; int quiet=0; std::vector<float> fir; float hist[256+128]{}; int hp=0;
public:
  double AH(int m)const{ static const double K[]={24,35,45,50,57,62,65,71,76,81,88,100},A[]={2.0,1.75,1.6,1.4,1.05,.85,.68,.55,.38,.25,.13,.06}; return lerpTab(K,A,12,m); }
  double AS(int m)const{ static const double K[]={24,35,45,50,57,62,65,71,76,81,88,100},A[]={.22,.21,.18,.15,.10,.08,.065,.055,.038,.024,.014,.008}; return lerpTab(K,A,12,m); }
  void prepare(double hostRate,const Voicing&v=Voicing(),unsigned serial=77){ OS=hostRate>64000?2:4; fs=hostRate*OS; symK=(float)(1.6e-7*176400/fs); quiet=1<<30; dt=float(1/fs); vo=v; rn.s=serial; pedal(false); sy=Sym(); cl=(float)std::pow(.9998,176400*1./hostRate);
    for(int i=0;i<SHOWN;i++)build(E1+i); for(int i=0;i<E1;i++)build(i); for(int i=E1+SHOWN;i<NK;i++)build(i);
    const double kf[NN]={118,205,390,1750},kt[NN]={.028,.017,.008,.0035}; /* the key bed, the frame, the wood and (NOISE far up) the click */ for(int i=0;i<NN;i++){ kc[i]=cos(2*NE_PI*kf[i]/fs);ks[i]=sin(2*NE_PI*kf[i]/fs);kr[i]=exp(-1/(kt[i]*fs));kn[i][0]=kn[i][1]=0; }
    double w=2*NE_PI*5200/fs,Q=.8,al=sin(w)/2/Q,a0=1+al; cb[0]=(1-cos(w))/2/a0;cb[1]=2*cb[0];cb[2]=cb[0];cb[3]=-2*cos(w)/a0;cb[4]=(1-al)/a0; memset(coil,0,sizeof coil);
    int N=128; fir.resize(N); double sum=0; for(int i=0;i<N;i++){ double t=i-(N-1)/2.0,fc=.44/OS*1.0,x=2*fc*(t==0?1:sin(2*NE_PI*fc*t)/(2*NE_PI*fc*t)),u=(double)i/(N-1); x*=.42-.5*cos(2*NE_PI*u)+.08*cos(4*NE_PI*u); fir[i]=(float)x; sum+=x; } for(auto&x:fir)x/=(float)sum; memset(hist,0,sizeof hist); memset(hist2,0,sizeof hist2); memset(coil2,0,sizeof coil2); wide=vo.spread>0; }
  void build(int i){ int m=LO+i; Key&q=k[i]; q=Key(); const double age=vo.age; double t=440*pow(2,(m-69)/12.0+rn()*1.6*age/1200); q.f0=q.f1=t;
    // beam table: spring mass 0.10 .. 0.20 of the rod -> ratios; strike line moves from 0.45 (bass) to 0.25 (treble) of the length
    double r2=7.15+.40*rn()*age, r3=20.1+1.0*rn()*age, r4=37.8+2*rn()*age, xs=std::clamp((double)(i-E1)/SHOWN,0.,1.);
    const double w2[2]={-3.9,-5.4},w3[2]={3.6,11.0},w4[2]={1.0,-10.8};
    double fr[NM]={t,t+(.08+.13*fabs(rn()))*(rn()>0?1:-1)*age,t+(.10+.20*fabs(rn()))*age,t*r2,t*r3,t*r4};
    double wt[NM]={.82,.18,.30+.1*rn()*age,w2[0]+(w2[1]-w2[0])*xs,w3[0]+(w3[1]-w3[0])*xs,w4[0]+(w4[1]-w4[0])*xs};
    static const double DK[]={24,35,45,50,57,62,65,71,76,81,88,100},DR[]={1.5,1.5,1.7,2.3,3.0,3.6,4.0,4.8,6.0,6.8,9,20};
    double d=lerpTab(DK,DR,12,m)*(1+.12*rn()*age), lo=pow(2,(60-m)/24.0);
    const double lb=pow(lo,.3); // the bell is a short flash, in the bass too: its tones lie beside every harmony
    double db[NM]={d,d*1.9,d*1.25,150/lb+d,330/lb+d,600/lb+d}, dd[NM]={116/pow(lo,.8),97/pow(lo,.8),109/pow(lo,.8),435,725,900};
    double L=.1456*sqrt(43.65/t), mb=7850*NE_PI*.76e-3*.76e-3*L; q.m1=float(1/mb);
    for(int n=0;n<NM;n++){ bool ok=fr[n]<16000; double w=2*NE_PI*fr[n]; q.w0[n]=ok?w/fs:0; q.c[n]=ok?(float)cos(w/fs):0;q.s[n]=ok?(float)sin(w/fs):0;q.iw[n]=(float)(1/w);q.gh[n]=(float)pow(10,-db[n]/20/fs);q.gd[n]=(float)pow(10,-(db[n]+dd[n])/20/fs);
      double strike=1.0*(1-.45*xs), tip=2.0; q.vs[n]=(float)strike; q.vt[n]=(float)(ok?wt[n]*tip:0); if(n>0&&n<3)q.vs[n]*=.25f; if(n>=3)q.vs[n]*=(float)(.13/(1+pow(2.,(m-66)/6.0))*pow(10,-std::max(0,55-m)*.55/20)); }
    { const double w=std::clamp((m-43)/17.,0.,1.),at=(i+88-E1)*.492+.6-88*.492; /* worked out over the usual chords from C3 up: none leans to one side */ q.place=(float)std::clamp(w*w*(3-2*w)*(.25*std::clamp((m-70)/26.,-1.,1.)+.55*(2*(at-std::floor(at))-1)),-.85,.85); q.pan=q.place*vo.spread; }
    q.off=(float)((.21-.0012*(m-60))*(1+.14*rn()*age)); q.oy=(float)(.18+.08*rn()*age);
    { static const double HK_[]={28,40,48,60,72,84,100},HT[]={.085,.12,.15,.19,.22,.25,.3}; // contact time of a hard stroke as part of a period, graded like the real tips
      double T=lerpTab(HK_,HT,7,m)/t,h=.35*mb,mr=h*mb/(h+mb); q.hm=(float)h; q.K=(float)(1.5*mr/3.0*pow(3.2/T,3)); }
    // calibrate: swing at the pickup for the hardest stroke (measured on a real instrument), loudness of a medium stroke
    q.S=1; q.g=1; const int G=14; double spd[G],sw[G]; Key keep=q; // measure the swing for 14 hammer speeds, then invert: even dynamics on every key
    for(int a=0;a<G;a++){ spd[a]=.06*pow(3.6/.06,a/(G-1.0)); q=keep; q.dmp=0; hit(q,(float)spd[a]); double pk=0; int N=int(fs*(.012+1.6/t)); for(int j=0;j<N;j++){ float x,y; step(q,x,y,1.f); double u=0; for(int n=0;n<2;n++)u+=q.vt[n]*q.iw[n]*std::sqrt(q.im[n]*q.im[n]+q.re[n]*q.re[n]); pk=u; } // free swing after the hammer has left
      sw[a]=std::max(pk,a?sw[a-1]*1.02:0); }
    q=keep; double lg[G],ls[G]; for(int a=0;a<G;a++){lg[a]=log(sw[a]);ls[a]=log(spd[a]);} double top=exp(lerpTab(ls,lg,G,log(3.0))); q.S=(float)(AH(m)/top);
    for(int a=0;a<12;a++){ double r=AS(m)/AH(m),v=a/11.0; q.sp[a]=(float)exp(lerpTab(lg,ls,G,log(top*pow(r,(1-v)/.8)))); }
    /* the level of the keys. 1.0 bit in the ears from C5 on (the EQ of INIT lifts just those), 1.2 took up to 10 dB off and the piano was dull: now about 3 dB below 1.0 */
    static const double TK[]={24,57,60,64,68,72,76,80,84,88,100},TV[]={3.96,0,0,.5,1.1,.6,.1,-.9,-2.4,-3.9,-7}; q.tilt=lerpTab(TK,TV,11,m); q.thud=(float)pow(10,std::min(0.,q.tilt)/20); q.A5=AS(m)*pow(AH(m)/AS(m),.55); q.off0=q.off; q.S0=q.S; q.K0=q.K; q.ds=1; voice(q); q.off=q.oT;q.S=q.sT;q.g=q.gT;q.bell=q.bT; q.dmp=1; q.hpk=(float)(1-exp(-2*NE_PI*t*1.1/fs)); q.last=field(-q.off,-q.oy);
    for(int h=0;h<2;h++){ const double fb=fs/OS,w=2*NE_PI*t*(h+1)*(1+rn()*.0004); symw[h][i]=w/fb; sy.c[h][i]=(float)cos(w/fb);sy.s[h][i]=(float)sin(w/fb);sy.r[h][i]=(float)pow(10,-d*1.2/20/fb); } }
  /* the scale of the session (MTS-ESP), semitones for each key: a tine is as much longer or shorter as it takes, also while it rings */
  const float*tuned=nullptr;
  void retune(int i){ Key&q=k[i]; const float s=tuned?tuned[LO+i]:0.f; if(s==q.tune)return; q.tune=s; const double r=std::pow(2.,s/12.),old=q.f0; q.f0=q.f1*r; for(int n=0;n<NM;n++)if(q.w0[n]>0){ const double w=std::min(q.w0[n]*r,2.8); q.c[n]=(float)cos(w);q.s[n]=(float)sin(w); }
    q.gT*=(float)(old/q.f0); if(!q.on)q.g=q.gT; q.hpk=(float)(1-exp(-2*NE_PI*q.f0*1.1/fs)); for(int h=0;h<2;h++){ const double w=std::min(symw[h][i]*r,2.8); sy.c[h][i]=(float)cos(w);sy.s[h][i]=(float)sin(w); } }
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
  void noteOn(int m,float v,float cut=0){ while(m<LO)m+=12; while(m>HI)m-=12; quiet=0; retune(m-LO); Key&q=k[m-LO]; const bool sounding=q.on; if(!q.on){ q.off=q.oT;q.S=q.sT;q.g=q.gT;q.bell=q.bT; q.last=field(-q.off,-q.oy);} strike(q,std::clamp(v,.02f,1.f)); q.held=true; q.cutT=cut*vo.cleanLow; if(!sounding)q.cut=q.cutT; float a=(.00055f*v*v+.0001f)*vo.mechanics*q.thud; kn[0][1]+=a;kn[1][1]+=a*.8f;kn[2][1]+=a*.5f*v; kn[3][1]+=a*vo.click; }
  void noteOff(int m){ while(m<LO)m+=12; while(m>HI)m-=12; Key&q=k[m-LO]; if(q.held){ const float a=vo.mechanics*q.thud; kn[0][1]+=.00025f*a; kn[1][1]-=.00015f*a; kn[3][1]+=.00008f*a*vo.click; } q.held=false; }
  void pedal(bool p){ pedal(p?1.f:0.f); }
  // half pedal: from a quarter of the way the felts leave the tines, first they only brush them; at three quarters all are free
  void pedal(float way){ const float f=std::clamp((.75f-way)*2,0.f,1.f); rest=f*f*f; ped=f<=0; }
  float target(const Key&q)const{ return q.held?0.f:rest; }
  bool silent()const{ return quiet>(int)(fs/OS); }
  float level(int i)const{ return lv[i]; }  // 0..1, for the panel
  bool open(int i)const{ return k[i].held||(rest<.5f&&lv[i]>1e-4f); }
  float lv[NK]{};
  void allOff(){ pedal(false); for(auto&q:k)q.held=false; }
  void panic(){ prepare(fs/OS,vo); }
  float process(){ float m,s; process(m,s); return m; }
  void process(float&m,float&s){ render(&m,&s,1); }
  // m: all tines; s: the difference, left = m-s, right = m+s. Notes and pedal come between two calls.
  void render(float*m,float*s,int n){ while(n>MAX){ part(m,s,MAX); m+=MAX; s+=MAX; n-=MAX; } if(n>0)part(m,s,n); }
private:
  bool settle(int i){ Key&q=k[i]; float e=0; for(int n=0;n<NM;n++)if((std::fabs(q.re[n])+std::fabs(q.im[n]))*q.iw[n]*q.S<1e-9f)q.re[n]=q.im[n]=0; for(int n=0;n<NM;n++)e=std::max(e,(std::fabs(q.re[n])+std::fabs(q.im[n]))*q.iw[n]*2*q.S); lv[i]=e; if(e<2e-6f){ q.on=false; lv[i]=0; for(int n=0;n<NM;n++)q.re[n]=q.im[n]=0; } return q.on; }
  // a key under its hammer: alone, one tick after the other
  void single(Key&q,float*o,float*d,int N){ const bool open=q.held||ped; const float gl=dt*25; for(int j=0;j<N;j++){ q.dmp+=(target(q)-q.dmp)*(dt/.006f); float x,y; q.off+=(q.oT-q.off)*gl;q.S+=(q.sT-q.S)*gl;q.g+=(q.gT-q.g)*gl;q.bell+=(q.bT-q.bell)*gl;q.pan+=(q.place*vo.spread-q.pan)*gl;q.dk=1/q.ds; step(q,x,y,open); const float p=field(x*q.S-q.off,y*q.S-q.oy),e=(p-q.last)*q.g; q.last=p; q.hp+=(e-q.hp)*q.hpk; q.cut+=(q.cutT-q.cut)*(dt*200); const float v=e-q.cut*q.hp; o[j]+=v; d[j]+=v*q.pan; } }
  // up to four freely ringing keys side by side
  void four(Key**q,int cnt,float*o,float*d,int N){ Key*a[4]; for(int i=0;i<4;i++)a[i]=i<cnt?q[i]:q[0]; float t[4]; auto in=[&](auto get){ for(int i=0;i<4;i++)t[i]=get(*a[i],i<cnt); return F4::load(t); };
    F4 re[NM],im[NM],c[NM],si[NM],gh[NM],gd[NM],w[NM]; for(int n=0;n<NM;n++){ re[n]=in([n](Key&x,bool){ return x.re[n]; }); im[n]=in([n](Key&x,bool){ return x.im[n]; }); c[n]=in([n](Key&x,bool){ return x.c[n]; }); si[n]=in([n](Key&x,bool){ return x.s[n]; }); gh[n]=in([n](Key&x,bool){ return 1-(1-x.gh[n])/x.ds; }); gd[n]=in([n](Key&x,bool){ return x.gd[n]; })-gh[n]; w[n]=in([n](Key&x,bool){ return x.vt[n]*x.iw[n]; }); }
    const float gl=(float)((1-std::exp(-25.*dt*N))/N); // the screws glide in a straight line through this block
    F4 off=in([](Key&x,bool){ return x.off; }),S=in([](Key&x,bool){ return x.S; }),g=in([](Key&x,bool u){ return u?x.g:0; }),be=in([](Key&x,bool){ return x.bell; }),pn=in([](Key&x,bool){ return x.pan; }),oy=in([](Key&x,bool){ return x.oy; }),la=in([](Key&x,bool){ return x.last; }),hp_=in([](Key&x,bool u){ return u?x.hp:0; }),hk=in([](Key&x,bool){ return x.hpk; }),cu=in([](Key&x,bool){ return x.cut; }),dm=in([](Key&x,bool){ return x.dmp; });
    const F4 doff=in([&](Key&x,bool){ return (x.oT-x.off)*gl; }),dS=in([&](Key&x,bool){ return (x.sT-x.S)*gl; }),dg=in([&](Key&x,bool u){ return u?(x.gT-x.g)*gl:0; }),db=in([&](Key&x,bool){ return (x.bT-x.bell)*gl; }),dp=in([&](Key&x,bool){ return (x.place*vo.spread-x.pan)*gl; }),to=in([&](Key&x,bool){ return target(x); }),dc=in([&](Key&x,bool){ return (x.cutT-x.cut)*(float)((1-std::exp(-200.*dt*N))/N); }),dk=F4(dt/.006f),one=F4(1.f);
    for(int j=0;j<N;j++){ dm=dm+(to-dm)*dk; off=off+doff;S=S+dS;g=g+dg;be=be+db;pn=pn+dp;cu=cu+dc; F4 m[NM]; for(int n=0;n<NM;n++){ const F4 r=gh[n]+gd[n]*dm,x=re[n],y=im[n]; re[n]=(x*c[n]-y*si[n])*r; im[n]=(x*si[n]+y*c[n])*r; m[n]=w[n]*im[n]; }
      const F4 x=(m[0]+m[1]+(m[3]+m[4]+m[5])*be)*S-off,y=m[2]*S-oy,u=one+x*x+y*y,p=one/(u*root(u)),e=(p-la)*g; la=p; hp_=hp_+(e-hp_)*hk; const F4 v=e-cu*hp_; o[j]+=sum(v); d[j]+=sum(v*pn); }
    auto out=[&](F4 f,auto put){ f.store(t); for(int i=0;i<cnt;i++)put(*a[i],t[i]); };
    for(int n=0;n<NM;n++){ out(re[n],[n](Key&x,float f){ x.re[n]=f; }); out(im[n],[n](Key&x,float f){ x.im[n]=f; }); } out(off,[](Key&x,float f){ x.off=f; });out(S,[](Key&x,float f){ x.S=f; });out(g,[](Key&x,float f){ x.g=f; });out(be,[](Key&x,float f){ x.bell=f; });out(pn,[](Key&x,float f){ x.pan=f; });out(cu,[](Key&x,float f){ x.cut=f; });out(la,[](Key&x,float f){ x.last=f; });out(hp_,[](Key&x,float f){ x.hp=f; });out(dm,[](Key&x,float f){ x.dmp=f<1e-6f?0:f; }); }
  void part(float*m,float*s,int n){ for(int i=0;i<n&&todo>0;i++)voice(k[--todo]); for(int i=0;i<NK;i++)if(k[i].on)retune(i); for(int i=0;i<4;i++){ retune(look); look=(look+1)%NK; } if(silent()){ std::fill(m,m+n,0.f); std::fill(s,s+n,0.f); return; } if(vo.spread>0)wide=true;
    const int N=n*OS; float o[MAX*4]{},d[MAX*4]{}; bool busy=false; Key*ring[4]; int r=0; turn++;
    for(int i=0;i<NK;i++){ Key&q=k[i]; if(!q.on){ q.dmp=target(q); continue; } busy=true; if(q.contact)single(q,o,d,N); else { if((turn+(unsigned)i)%(n<8?64u:8u)==0&&!settle(i))continue; ring[r++]=&q; if(r==4){ four(ring,4,o,d,N); r=0; } } } if(r)four(ring,r,o,d,N);
    float so[MAX]{},sd[MAX]{}; if(vo.sympathy>0){ float go[2][NP],ex[NP]{},pn[NP]{}; for(int i=0;i<NK;i++){ const float t=target(k[i]); for(int h=0;h<2;h++)go[h][i]=sy.r[h][i]+(cl-sy.r[h][i])*t; ex[i]=k[i].held?0:symK*vo.sympathy; pn[i]=k[i].pan; } for(int i=NK;i<NP;i++)go[0][i]=go[1][i]=0;
      float e[MAX]; for(int j=0;j<n;j++){ e[j]=0; for(int a=0;a<OS;a++)e[j]+=o[j*OS+a]; } float top=0;
      for(int h=0;h<2;h++)for(int i=0;i<NP;i+=4){ F4 a=F4::load(sy.re[h]+i),b=F4::load(sy.im[h]+i); const F4 c=F4::load(sy.c[h]+i),t=F4::load(sy.s[h]+i),g=F4::load(go[h]+i),x=F4::load(ex+i)*F4(h?.35f:1.f),p=F4::load(pn+i); for(int j=0;j<n;j++){ a=a+x*F4(e[j]); const F4 u=(a*c-b*t)*g; b=(a*t+b*c)*g; a=u; so[j]+=sum(u); sd[j]+=sum(u*p); } a.store(sy.re[h]+i); b.store(sy.im[h]+i); const float l=sum(a*a+b*b); top=std::max(top,l); if(l<1e-16f)for(int q=0;q<4;q++)sy.re[h][i+q]=sy.im[h][i+q]=0; }
      if(top>4e-12f)busy=true; }
    const int L=(int)fir.size(); for(int j=0;j<n;j++){ for(int a=0;a<OS;a++){ const int t=j*OS+a; float x=o[t]+so[j],y=d[t]+sd[j]; for(int i=0;i<NN;i++){ const float u=kn[i][0]*kc[i]-kn[i][1]*ks[i],v=kn[i][0]*ks[i]+kn[i][1]*kc[i]; kn[i][0]=u*kr[i];kn[i][1]=v*kr[i]; x+=kn[i][0]; }
        const float z=cb[0]*x+cb[1]*coil[0]+cb[2]*coil[1]-cb[3]*coil[2]-cb[4]*coil[3]; coil[1]=coil[0];coil[0]=x;coil[3]=coil[2];coil[2]=z; float z2=0; if(wide){ z2=cb[0]*y+cb[1]*coil2[0]+cb[2]*coil2[1]-cb[3]*coil2[2]-cb[4]*coil2[3]; coil2[1]=coil2[0];coil2[0]=y;coil2[3]=coil2[2];coil2[2]=z2; }
        hist[hp]=z; hist2[hp]=z2; if(hp<128){ hist[hp+256]=z; hist2[hp+256]=z2; } hp=(hp+1)&255; }
      const int at=(hp-L)&255; F4 a(0.f),b(0.f); for(int i=0;i<L;i+=4){ const F4 f=F4::load(&fir[(size_t)i]); a=a+f*F4::load(hist+at+i); if(wide)b=b+f*F4::load(hist2+at+i); } m[j]=sum(a); s[j]=sum(b); }
    for(int i=0;i<NN;i++)if(std::fabs(kn[i][0])+std::fabs(kn[i][1])<1e-12f)kn[i][0]=kn[i][1]=0;
    quiet=busy?0:quiet+n; }
};
}
