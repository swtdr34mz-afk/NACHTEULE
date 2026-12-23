// render <seconds> <events> [voicing distance hammer bell]: mono float at 44.1 kHz; event = t type(1 on,0 off,2 pedal) key vel cut
#include "../src/Engine.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
struct Ev{double t;int a,m;double v,c,g;};
int main(int c,char**v){ std::vector<Ev>e;Ev x; FILE*f=fopen(v[2],"r"); while(fscanf(f,"%lf %d %d %lf %lf %lf",&x.t,&x.a,&x.m,&x.v,&x.c,&x.g)==6)e.push_back(x); fclose(f); std::stable_sort(e.begin(),e.end(),[](auto&a,auto&b){return a.t<b.t;});
 ne::Voicing o; if(c>3)o.voicing=atof(v[3]); if(c>4)o.distance=atof(v[4]); if(c>5)o.hammer=atof(v[5]); if(c>6)o.bell=atof(v[6]);
 auto E=std::make_unique<ne::Engine>(); E->prepare(44100,o); size_t i=0; long N=atof(v[1])*44100; std::vector<float>y(N); for(long n=0;n<N;n++){ while(i<e.size()&&e[i].t<=n/44100.0){ auto&q=e[i++]; if(q.a==2)E->pedal(q.v>.5); else if(q.a)E->noteOn(q.m,q.v,q.c); else E->noteOff(q.m);} y[n]=E->process(); } fwrite(y.data(),4,N,stdout); }
