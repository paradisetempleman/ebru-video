#include <atomic>
#include <cmath>
#include <algorithm>
#include <thread>
#include <vector>
using namespace std;
using F=float;using B=unsigned char;
constexpr F pi=3.14159265f,step=1.f/144;
inline F sat(F x){return clamp(x,0.f,1.f);}
inline F S(F a,F b,F t){t=sat((t-a)/(b-a));return t*t*(3-2*t);}
inline F sq(F x){return x*x;}
inline F G(F a){return expf(-a*a);}
inline F windowed(F a,F b,F c,F d,F t){return S(a,b,t)*S(d,c,t);}
struct V{
 F x,y;
 V operator+(V b)const{return {x+b.x,y+b.y};}
 V operator-(V b)const{return {x-b.x,y-b.y};}
 V operator*(F s)const{return {x*s,y*s};}
 F norm()const{return sqrtf(x*x+y*y);}
};
struct C{
 F r,g,b;
 C operator+(C o)const{return {r+o.r,g+o.g,b+o.b};}
 C operator*(F s)const{return {r*s,g*s,b*s};}
};
inline C mix(C a,C b,F t){return a*(1-t)+b*t;}
const C white{255,255,249},cream{243,235,218},deep{4,40,105},cyan{19,173,207},gold{251,197,86};
static B *mat[3];static F*tex;
inline C rgb(B*p){return {F(p[0]),F(p[1]),F(p[2])};}
inline C sample(int k,F x,F y){
 x=clamp(x,0.f,1918.99f);y=clamp(y,0.f,1078.99f);int i=x,j=y;F u=x-i,v=y-j;
 B*p=mat[k]+3*(1920*j+i);return mix(mix(rgb(p),rgb(p+3),u),mix(rgb(p+5760),rgb(p+5763),u),v);
}
inline F noise(F x,F y){
 x+=4096;y+=4096;int i=x,j=y;F u=x-i,v=y-j;
 auto h=[](int a,int b){return tex[(a&1023)+1024*(b&1023)];};
 return (h(i,j)*(1-u)+h(i+1,j)*u)*(1-v)+(h(i,j+1)*(1-u)+h(i+1,j+1)*u)*v;
}

using P=V;
const C ivory=cream,ruby{149,11,18},coral{255,81,23};
inline F len(F a,F b){return sqrtf(a*a+b*b);}
inline F veins(F a,F b,F t){return sinf(10*a+3.1f*sinf(4*b+t)+1.7f*sinf(a*3+b*4-t))+.48f*sinf(28*a+6*sinf(4*b+t)+b*2);}
#include "bath.h"
#include "strokes.h"
#include "surface.h"

#include "flow.h"
#include "cinnabar.h"
#include "text.h"
#include "ripples.h"
#include "part.h"
static V tipScreen,shutter;static F tipHeight;
inline C droplet(C bg,F x,F y,F R,F aspect,F color){
 F a=x/R,b=y/(R*aspect),d=sq(a)+sq(b);
 if(d>1.26f)return bg;
 F nz=sqrtf(sat(1-d)),r=sqrtf(d);
 F env=atan2f(b,a);
 C gel=mix(C{11,119,176},C{115,233,247},sat(b+.39f+.23f*a));
 gel=mix(gel,C{5,67,110},.6f*G((b-.2f+sq(a)*.16f)/.20f));
 gel=mix(gel,cream,.31f*G((b+.33f+.27f*a*a)/.19f));
 gel=mix(gel,C{12,84,109},.70f*G((r-.955f)/.047f));
 gel=gel+white*(.97f*G((a+.45f)/.24f)*G((b+.56f-a*.21f)/.103f)+.72f*G((r-.78f)/.052f)*G((env-.94f)/.63f)+.89f*G((a-.38f)/.085f)*G((b+.34f)/.056f));
 return mix(bg,gel,S(R+.6f,R-.6f,r*R));
}
#include "tip.inc"
inline C shaft(C c,F x,F y,Cam cam,V tip){
 F a=x-tip.x,b=y-tip.y;
 if(a<-.65f)return c;
 F m=.286f+.089f*sinf(.84f*cam.t);
 F R=1.09f+10.45f*(1-expf(-max(a,0.f)/162));
 F shadow=b-.145f*a-cam.pin.z*cam.scale*.84f+tipHeight*cam.scale*.89f,spread=R+4+.028f*a+.12f*cam.pin.z;
 F reflection=b-.42f*a-cam.pin.z*cam.scale;
 F reflectance=1;
 if(cam.t>2.38f && (abs(shadow)<5*spread || (a<265 && abs(reflection)<6*R+18))){
   V coord=cam.focus+V{(x-640)/cam.scale,(y-360)/(cam.scale*cam.si)};
   V n=ripplebed::sampleVector(ripplebed::slopes,coord);
   F h=ripplebed::sample(coord),tilt=n.y-.31f*n.x;
   F span=S(1,71,a);
   F jac=tilt-ripplebed::sampleVector(ripplebed::slopes,coord+V{1,5}).y;
   F damping=1-.75f*ripplebed::inkAt(coord);
   F distance=span*damping;
   shadow+=distance*(1.34f*h+51*tilt);
   reflection+=distance*(1.26f*h+tilt*(54+.33f*a));
   spread*=1+.28f*distance*tanhf(22*jac);
   reflectance*=sat(1-abs(tilt)*3.7f*distance);
 }
 c=c*(1-.198f*G(shadow/spread)*S(0,45,a)*G(cam.pin.z/87));
 c=mix(c,C{39,71,82},.43f*reflectance*G(reflection/(R*1.23f))*G(a/148)*cam.pin.contact);
 F u=(b+a*m)/R;
 if(abs(u)>2)return c;
 C steel=mix(C{50,38,30},C{187,179,166},sat(.48f-.43f*u-.55f*G((u-.34f)/.29f)));
 steel=steel+white*(.53f*G((u+.27f)/.23f)+.18f*G((u+.9f)/.09f)+.25f*G((u-.83f)/.094f)+.27f*G((a-191+65*sin(cam.t*3))/47)*G((u+.17f)/.3f));
 steel=mix(steel,(cam.t<12.4?C{12,107,148}:(cam.t<17.59?ruby:C{10,24,35})),.69f*G(a/11)*cam.pin.contact);
 if(a<32)steel=wetted(c,steel,a,b+a*m,R,cam);
 return mix(c,steel,S(-.6,.6,a)*S(R+.62f,R-.62f,abs(b+a*m)));
}

inline C metal(C c,F x,F y,Cam cam){
 if(cam.t<18.32f||cam.t>27.3f)return shaft(c,x,y,cam,tipScreen);
 if(x<min(tipScreen.x,shutter.x)-1)return c;
 C q=shaft(c,x,y,cam,tipScreen);
 F along=x-tipScreen.x,across=y-tipScreen.y+along*(.286f+.089f*sinf(.84f*cam.t));
 if(abs(across)>19+abs(shutter.y-tipScreen.y)+.4f*abs(shutter.x-tipScreen.x))return q;
 C v=q*.33f;
 for(int i=1;i<=5;i++){
  F k=i*.196f;
  v=v+shaft(c,x,y,cam,tipScreen*(1-k)+shutter*k)*.134f;
 }
 return v;
}
#include "cast.h"
// Isolated material-space inspection, before perspective projection.
extern "C" void proof25(B* pixels,int n){
 F t=n/24.f;vermilion::evolve(t);
 if(!pixels)return;
 for(int y=0;y<272;y++)for(int x=0;x<352;x++){
  V q=vermilion::center+V{(x-176)/3.4f,(y-136)/3.4f};
  C color=vermilion::print({208,232,227},q,t,noise(q.x*.1f,q.y*.1f),noise(q.x,q.y));
  B *dst=pixels+3*(352*y+x);dst[0]=sat(color.b/255)*255;dst[1]=sat(color.g/255)*255;dst[2]=sat(color.r/255)*255;
 }
}

// The separate aerial camera samples the living pigment field in bath coordinates.
// Store both absorption and unassociated colour. No screenshot or frame border.
extern "C" void aerialPaint(float*dst,int frame){
 const F t=frame/24.f;
 Cam c{t,1,1,0,{640,360},path[frame*6]};
 auto run=[&](int k){
 for(int j=k*1080/5;j<(k+1)*1080/5;j++)for(int i=0;i<1920;i++){
   V xy{i/1.5f,j/1.5f};
   V q=xy+ripplebed::shift(xy,c);
   F n=noise(q.x*.42f-4*t,q.y*.49f),g=noise(q.x*3.2f,q.y*3.3f);
   C dark{},pale{245,245,245};
   F weight;
   if(q.x<765){
    V drift=localOffset(q,t);
    F x=q.x+.42f*drift.x,y=q.y+.42f*drift.y;
    dark=material(dark,x,y,t,n,g);pale=material(pale,x,y,t,n,g);
   }
   if(q.x>628){
    dark=writeInk(dark,q,t,n,g);pale=writeInk(pale,q,t,n,g);
   }
   F a=sat(1-(pale.r+pale.g+pale.b-dark.r-dark.g-dark.b)/735.f);
   F d=sat((xy.y-614)/93)*S(736,301,xy.x);
   F w=S(0,66.f+10*g,xy.x)*S(-2,28+8*g,xy.y)*S(-3,26+43*d+11*g,720-xy.y);
   float *o=dst+(j*1920+i)*4;
   o[0]=dark.r*w;o[1]=dark.g*w;o[2]=dark.b*w;o[3]=a*w;
 }};
 thread a(run,0),b(run,1),u(run,2),v(run,3);run(4);a.join();b.join();u.join();v.join();
}
