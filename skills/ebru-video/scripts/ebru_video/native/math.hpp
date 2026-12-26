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
