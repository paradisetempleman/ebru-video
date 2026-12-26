// Aerial view backdrop, sampled along sight lines shared by the lake and shoreline.
#include <cmath>
#include <vector>
#include <thread>
#include <algorithm>
#include <cstdint>
using namespace std;
using F=float;using U=unsigned char;
constexpr F PI=3.14159265f;
inline F sat(F x){return clamp(x,0.f,1.f);}
inline F S(F a,F b,F t){t=sat((t-a)/(b-a));return t*t*(3-2*t);}
inline F sq(F x){return x*x;}
inline F G(F a){return expf(-a*a);}
inline F lerp(F a,F b,F w){return a+(b-a)*w;}
struct V{F x,y;V operator+(V b)const{return{x+b.x,y+b.y};}V operator-(V b)const{return{x-b.x,y-b.y};}V operator*(F s)const{return{x*s,y*s};}F length()const{return sqrtf(x*x+y*y);}};
struct C{F r,g,b;C operator+(C a)const{return{r+a.r,g+a.g,b+a.b};}C operator-(C a)const{return{r-a.r,g-a.g,b-a.b};}C operator*(F s)const{return{r*s,g*s,b*s};}};
inline C mix(C a,C b,F f){return a+(b-a)*f;}
inline F rnd(int x,int y){
 unsigned h=(uint32_t(x)*0x85ebca77u)^(uint32_t(y)*0xc2b2ae3du);
 h^=h>>16;h*=0x7feb352d;h^=h>>15;h*=0x846ca68b;h^=h>>16;
 return (h&16777215)*(1.f/8388608.f)-1;
}
inline F noise(F a,F b){
 int i=floorf(a),j=floorf(b);F x=a-i,y=b-j;x=x*x*(3-2*x);y=y*y*(3-2*y);
 return lerp(lerp(rnd(i,j),rnd(i+1,j),x),lerp(rnd(i,j+1),rnd(i+1,j+1),x),y);
}
inline F fbm(F x,F y,int n=5){
 F r=0,w=.73f;
 for(int k=0;k<n;k++){
  r+=noise(x,y)*w;
  F a=1.683f*x+1.264f*y+23; y=1.683f*y-1.264f*x+43;x=a;w*=.516f;
 }
 return r;
}
struct Camera{
 F x,y,z,si,co;
 V project(V p,F h=0)const{
  F dy=p.y-y;
  F k=z/(1-(dy*co+h*si)*z/1780);
  return {640+(p.x-x)*k,360+(dy*si-h*co)*k};
 }
 V plane(F u,F v)const{
  F y0=(v-360)/(z*(si+co*(v-360)/1780));
  return {x+(u-640)*(1/z-y0*co/1780),y+y0};
 }
};
static Camera farCam{552,232,.813f,cosf(.858f),sinf(.858f)};
struct Wave{F h,x,y;};
static Wave*water;
inline Wave slopes(V p){
 F x=p.x*.66f+2255,y=p.y*.83f+2286;
 int i=x,j=y;x-=i;y-=j;
 Wave a=water[(j&1023)*1024+(i&1023)],b=water[(j&1023)*1024+((i+1)&1023)],c=water[((j+1)&1023)*1024+(i&1023)],d=water[((j+1)&1023)*1024+((i+1)&1023)];
 return {lerp(lerp(a.h,b.h,x),lerp(c.h,d.h,x),y),lerp(lerp(a.x,b.x,x),lerp(c.x,d.x,x),y),lerp(lerp(a.y,b.y,x),lerp(c.y,d.y,x),y)};
}
struct Paint{F r,g,b,a;
 Paint operator+(Paint c)const{return{r+c.r,g+c.g,b+c.b,a+c.a};}
 Paint operator*(F f)const{return{r*f,g*f,b*f,a*f};}
};
static Paint*film;
inline Paint coat(V p){
 F x=3.f*p.x,y=3.f*p.y;if(x<0||y<0||x>=3839||y>=2159)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 auto*q=film+j*3840+i;
 return (q[0]*(1-a)+q[1]*a)*(1-b)+(q[3840]*(1-a)+q[3841]*a)*b;
}

// Independent short capillaries ride the long gravity waves. Attenuate
// toward the horizon so that the pixel footprint never collapses to a strobe.
static Wave *shorts;
inline Wave ripple37(V p){
 F x=p.x*1.721f+p.y*.206f+4335,y=p.y*2.089f-.243f*p.x+4129;
 int i=floorf(x),j=floorf(y);x-=i;y-=j;
 Wave a=shorts[(j&1023)*1024+(i&1023)],b=shorts[(j&1023)*1024+((i+1)&1023)],c=shorts[((j+1)&1023)*1024+(i&1023)],d=shorts[((j+1)&1023)*1024+((i+1)&1023)];
 return {lerp(lerp(a.h,b.h,x),lerp(c.h,d.h,x),y),lerp(lerp(a.x,b.x,x),lerp(c.x,d.x,x),y),lerp(lerp(a.y,b.y,x),lerp(c.y,d.y,x),y)};
}
