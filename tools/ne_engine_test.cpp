/* the sound's rules, without JUCE: tuning, even touch, no distortion of chords, no clicks, silence, broken numbers */
#include "../src/Engine.h"
#include "../src/Preamp.h"
#include "../src/Fx.h"
#include <cstdio>
#include <memory>
#include <complex>
static int bad=0; static void ok(bool c,const char*n,double v){ printf("%s %-46s %.3f\n",c?"ok  ":"FAIL",n,v); if(!c)bad++; }
static double part(const std::vector<float>&y,int a,int n,double f,double sr){ std::complex<double> s=0; for(int i=0;i<n;i++){ double w=.5-.5*cos(2*ne::NE_PI*i/n); s+=w*y[a+i]*std::polar(1.0,-2*ne::NE_PI*f*i/sr);} return std::abs(s)/n; }
int main(){ const double sr=48000; auto E=std::make_unique<ne::Engine>(); E->prepare(sr);
 auto play=[&](std::vector<std::pair<int,float>> k,double hold,double sec){ E->panic(); for(auto&q:k)E->noteOn(q.first,q.second); std::vector<float>y((size_t)(sec*sr)); for(size_t i=0;i<y.size();i++){ if(i==(size_t)(hold*sr))for(auto&q:k)E->noteOff(q.first); y[i]=E->process(); } return y; };
 double worst=0; for(int m=30;m<98;m+=7){ auto y=play({{m,.6f}},2,2); double f=440*pow(2,(m-69)/12.0),best=0,at=0; for(double c=-20;c<=20;c+=.5){ double p=part(y,4800,72000,f*pow(2,c/1200),sr); if(p>best){best=p;at=c;} } worst=std::max(worst,fabs(at)); } ok(worst<=5,"tuning, cent",worst);
 double flat=99,big=0; for(int m=28;m<=100;m+=4){ double o=-99; for(int v=2;v<=10;v++){ auto y=play({{m,v*.1f}},1,.5); double e=0; for(float x:y)e+=x*x; e=10*log10(e/y.size()+1e-15); if(v>2){flat=std::min(flat,e-o);big=std::max(big,e-o);} o=e; } } ok(flat>.3,"each stronger touch is louder, least step dB",flat); ok(big<9,"no jump between touches, largest step dB",big);
 { ne::Preamp P; P.prepare(sr); ne::PreParams q; q.low=4;q.high=-8;q.panDepth=0; P.set(q); auto y=play({{41,.9f},{52,.9f},{57,.9f},{60,.9f},{64,.9f}},3,2.5); float L,R; for(auto&x:y){P.run(x,L,R);x=L;} int n=65536; double tot=0,dirt=0; for(int b=20;b<4000*n/sr;b++){ double f=b*sr/n; double p=part(y,20000,n,f,sr);p*=p; tot+=p; bool own=false; for(int m:{41,52,57,60,64}){ double h=440*pow(2,(m-69)/12.0); double k=std::round(f/h); if(k>=1&&fabs(f-k*h)<3+k*h*.004)own=true; } if(!own)dirt+=p; } ok(10*log10(dirt/tot)<-35,"hard chord, foreign tones dB",10*log10(dirt/tot)); }
 { auto y=play({{36,1.f},{40,1.f},{43,1.f},{48,1.f}},1,30); double e=0; for(size_t i=y.size()-4800;i<y.size();i++)e=std::max(e,(double)fabs(y[i])); ok(e==0&&E->silent(),"after the notes: silence and no work",e); }
 { auto run=[&](float sp,std::vector<int> n,double&ll,double&rr,double&lr,std::vector<float>&mono){ auto e=std::make_unique<ne::Engine>(); ne::Voicing v; v.spread=sp; e->prepare(sr,v); for(int a:n)e->noteOn(a,.6f); ll=rr=lr=0; for(int i=0;i<sr;i++){ float m,s; e->process(m,s); float l=m-s,r=m+s; ll+=l*l;rr+=r*r;lr+=l*r; mono.push_back(l+r); } };
   double a,b,c; std::vector<float> m0,m1; std::vector<int> ch{52,55,59,62,66,71}; run(0,ch,a,b,c,m0); ok(a==b,"spread 0: both sides the same",a-b); run(1,ch,a,b,c,m1); double d=0,e=0; for(size_t i=0;i<m0.size();i++){ d+=pow(m0[i]-m1[i],2); e+=m0[i]*m0[i]; }
   ok(d<e*1e-6,"spread 1: in mono nothing changes, dB",10*log10(d/e+1e-20)); ok(c/sqrt(a*b)<.93,"spread 1: the chord is wide, correlation",c/sqrt(a*b));
   double off=0; for(auto q:{std::vector<int>{48,52,55,60},{53,57,60,64},{55,59,62,65,69},{50,57,60,65},{60,64,67,71}}){ std::vector<float> x; run(1,q,a,b,c,x); off=std::max(off,fabs(10*log10(a/b))); } ok(off<3.5,"spread 1: chords stay balanced, dB",off);
   std::vector<float> x; run(1,{31,38},a,b,c,x); ok(c/sqrt(a*b)>.99,"spread 1: the bass stays in the middle",c/sqrt(a*b)); }
 for(int what=0;what<2;what++){ ne::Fx F; F.prepare(sr); ne::FxParams f; f.choMix=what?0:1; f.choRate=.5f; f.choDepth=1; F.set(f); double a=0,b=0,c=0,j=0; for(int i=0;i<sr*12;i++){ float l=(float)(sin(i*.012)*(what?.9:.3)),r=l; F.run(l,r); double d=l-3*a+3*b-c; if(i>sr*.1)j=std::max(j,fabs(d)); c=b;b=a;a=l; }
   ok(j<2e-5,what?"guard: a loud wave stays smooth":"chorus: no click when its wave comes round",j*1e6); }
 for(float T:{1.f,4.f}){ ne::Reverb R; R.prepare(sr); for(int i=0;i<400;i++)R.set(T,.8f); double e1=0,e2=0,ll=0,rr=0,lr=0; const int a=(int)(.25*T*sr),b=(int)(.75*T*sr),w=(int)(.12*sr); unsigned r=1; for(int i=0;i<b+w;i++){ r=r*1664525u+1013904223u; float x[2]={i<4800?(int)r*2e-10f:0,0},y[2]; x[1]=x[0]; R.run(x,y); double e=y[0]*y[0]+y[1]*y[1]; if(i>=a&&i<a+w)e1+=e; if(i>=b)e2+=e; if(i>=a){ ll+=y[0]*y[0]; rr+=y[1]*y[1]; lr+=y[0]*y[1]; } }
   double db=10*log10(e1/e2); ok(db>27&&db<42,"reverb: half its time is about 30 dB",db); ok(fabs(lr/sqrt(ll*rr))<.35,"reverb: wide",lr/sqrt(ll*rr)); ok(fabs(10*log10(ll/rr))<2,"reverb: both sides alike",10*log10(ll/rr)); }
 { ne::Fx F; F.prepare(sr); float L=NAN,R=1; F.run(L,R); float a=.1f,b=.1f; F.run(a,b); ok(std::isfinite(a)&&L==0,"broken numbers become silence",a); ne::FxParams f; f.choMix=f.rvMix=f.dlMix=1; f.rvDecay=12; f.dlFb=.95f; F.set(f); double pk=0; for(int i=0;i<480000;i++){ float l=(float)sin(i*.05)*3,r=l; F.run(l,r); pk=std::max(pk,(double)std::max(fabs(l),fabs(r))); } ok(pk<=.7072,"guard: never above -3 dBFS",pk); }
 printf(bad?"%d FAILED\n":"all good\n",bad); return bad; }
