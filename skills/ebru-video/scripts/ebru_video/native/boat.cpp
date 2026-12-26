// Project an articulated hull onto the camera tangent plane. All coordinates
// below are local boat units, not tied to the output resolution.
#include "math.hpp"
#include <new>
inline F dot(V a,V b){return a.x*b.x+a.y*b.y;}
inline V unit(V a){return a*(1.f/max(.001f,a.length()));}
static V keel,abeam,screen;
static int raft=1;
static F *surface, pixels;
static int sw,sh;
struct Wave{F h,x,y;};
struct Camera{
 F z,si,co;
 V project(V p,F h=0)const{return {screen.x+z*p.x,screen.y+z*(p.y*si-h*co)};}
 V plane(F x,F y)const{return {(x-screen.x)/z,(y-screen.y)/(z*si)};}
};
inline Wave slopes(V p){
 F a=clamp(sw*.5f+p.x*pixels,0.f,sw-1.001f);
 F b=clamp(sh*.5f+p.y*pixels,0.f,sh-1.001f);
 int i=int(a),j=int(b);a-=i;b-=j;
 auto get=[&](int k){
  F *r=surface+3*(j*sw+i)+k;
  return lerp(lerp(r[0],r[3],a),lerp(r[sw*3],r[sw*3+3],a),b);
 };
 return {get(0),get(1),get(2)};
}
namespace pool {
 struct Fluid{F h;V v;};
 inline Fluid at(V p){auto z=slopes(p);return {z.h,{z.x,z.y}};}
}
static V craft(F){return {0,0};}
namespace dawn{static F X=0,Y=-750,insolation=.7f,unobstructed=.85f;inline F rise(F){return .76f;}}
static Camera farCam{1,1,0};
#include "pole.hpp"
#include "vessel.h"
extern "C" void tip(float phase,F* dst){
 V q=poleAt(34.15f+phase);
 dst[0]=q.x;dst[1]=q.y;dst[2]=poleWet(34.15f+phase);
}
extern "C" int boat(U*rgb,int W,int H,F *cfg,F *samples,int size,U*deck,U*man,F* report){
 if(W<1||H<1||size<2||!rgb||!cfg||!samples||!report)return -1;
 try{
  surface=samples;sw=sh=size;pixels=F(size)/240.f;
  F t=34.15f+cfg[4];
  screen={cfg[0]*1280/W,cfg[1]*1280/W};
  keel={cosf(cfg[3]),sinf(cfg[3])};abeam={-keel.y,keel.x};
  F angle=clamp(cfg[5],.38f,1.27f);
  F zoom=clamp(cfg[2],.01f,1120.f)*1280/(144*W);
  Camera c{zoom,sinf(angle),cosf(angle)};
  dawn::X=cfg[6];dawn::insolation=cfg[7];
  materials36(deck,man);
  // The original actuator clock is replayed from rest, so seeking a
  // storyboard frame gives the same heel and pitch as a full render.
  balance::tick=0;balance::update(t);
  vessel(rgb,W,H,t,c,[](){});
  copy_n(telemetry,12,report);
  return 0;
 }catch(...){return -2;}
}
