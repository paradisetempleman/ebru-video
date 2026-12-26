#include "morning37.h"
#include "coupling.h"
#include "foil36.h"
namespace dawn{
constexpr F X=704,Y=185;
static F insolation,unobstructed;
inline F rise(F t){return S(36,39,t);}
}
#include <vessel.h>
#include "leaf55.h"
#include "beads55.h"
#include "金膜.inc"
#include "contact32.h"
#include "surface71.h"

#include "谷雾.h"
#define DISTANT
#include "同水.h"
#include "色股.h"
#include "留色.h"
#include "水光.h"
#include "湖膜.inc"
#include "晨光.h"
static F scale86;
#include "水面原画.inc"
#include "enamel.h"
#include "浮墨.h"
static F scale81;
// Each worker owns one strip of the height profile. The water-only gap is measured before optical exposure.
static F paintTop[9][1920],waterTop[1920];
static thread_local bool hasDye;
extern "C" void profile85(F* out){
 for(int i=0;i<1920;i++){
   out[i]=waterTop[i];out[i+1920]=9999;
   for(int j=0;j<9;j++)out[i+1920]=min(out[i+1920],paintTop[j][i]);
 }
}
static bool initialized=false;
inline C scene(V p,F t,F angle){
 V ref=farCam.project(p);
 Wave w=slopes(p);
 Wake wake{};
 if(p.x<800&&p.y>300)wake=surge(p,t);
 w.x+=wake.dx;w.y+=wake.dy;
 // Oil damps capillary waves. The displaced water just outside the contact line turns with the pigment.
 if(p.x>-94 && p.x<1175 && p.y>0 && p.y<750){
   Travel v=shift83(p);
   if(v.density>.005f || (p.x>888&&p.x<1036&&p.y>570)){
    V u=p-v.core*2.24f;
    V grad{shift83(u+V{2,0}).density-shift83(u-V{2,0}).density,
           shift83(u+V{0,2}).density-shift83(u-V{0,2}).density};
    F coverage=shift83(u).density;
    F rim=sat(grad.length()*4.8f);
    F hold=G((p-poleWorld(t)).length()/22)*poleWet(t);
    V walk=limit82((v.edge*2.5f+v.core*.82f+grad*2.7f)*(rim*(1-hold)),2.4f);
    Wave r=slopes(p-walk);
    F nx=lerp(w.x,r.x+wake.dx,.71f*rim),ny=lerp(w.y,r.y+wake.dy,.71f*rim);
    w.x=nx*(1-.22f*coverage)+grad.x*.071f;
    w.y=ny*(1-.19f*coverage)+grad.y*.078f;
   }
 }
 Light sun=exposure75(p,ref,w,t);
 flash82=0; C bg=morning(p,ref,w,t,angle,sun);
 if(ref.y<=vapor::shore(ref.x))return bg;
 F l=sat(.41f+3*w.y-1.78f*w.x);
 C col=bg;
 if(p.y>-30 && p.y<794 && p.x>-264 && p.x<1202){
   Parcel a=parcel(p);
   F pole=G((p-poleWorld(t)).length()/31)*poleWet(t);
   F seam=S(475,630,p.y)*S(390,223,p.x);
   F tower=G((p.x-177)/54)*G((p.y-365)/52);
   V lift=limit82(a.drift*3.66f+a.shear*1.48f+V{1.14f*a.h+.87f*w.y,1.27f*a.h+1.73f*w.y},2.78f);
   V uv=p+lift*.24f*((1-.9f*pole)*(1-.35f*seam)*(1-.38f*tower));
   F script=S(693,711,p.x)*(1-stamp81(p));
   if(script<1)col=layer(bg,uv+wake.move,t,l,w,wake,1.f);
   if(script>0)col=mix(col,emulsion81::expose(bg,uv,w,sun,scale81,t),script);
 }
 hasDye=max({abs(col.r-bg.r),abs(col.g-bg.g),abs(col.b-bg.b)})>3.f;
 // The pole breaks the actual seam in the original painted river.
 if(p.x<490&&p.y>555){
   F seam=seamY(p.x),age=t-34.15f;
   F ribbon=S(.019f,.59f,age)*G((p.y-seam-2.4f*w.h)/23)*G((p.x-177)/86);
   ribbon=max(ribbon,S(.6f,1.16f,age)*G((p.x-183)/38)*G((p.y-665)/41));
   col=mix(col,bg,(.88f+.11f*G((p.x-177)/49))*ribbon);
 }
 if(p.x>811||p.y<340)return crosslight(col,bg,sun,w,p,t);
 col=trail(col,bg,p,w,t,wake);
 if(p.x<387&&p.y>556){
  F depth=S(34.10f,34.97f,t)*G((p.y-695)/67)*G((p.x-171)/103);
  col=mix(col,C{12,37,49},depth*.085f);
 }
 col=foil::over(col,p,w,t);
 col=crosslight(col,bg,sun,w,p,t);
 if(t>34 && p.x<373 && p.y>558){
  V ring=p-poleWorld(min(t,35.286f));
  V disp=pool::at(p).v;F age=max(0.f,t-35.29f);
  V warped=ring-(disp*.29f+foil::drift(p,t)+V{14*w.x,22*w.y})*(age*.83f);
  F length=warped.length();
  F time=t-35.29f;
  F adv=noise(p.x*.12f+.1f*t,p.y*.08f)*1.02f+.77f*w.h;
  F amp=sat(.47f+.46f*noise(p.x*.138f+.2f*t,.081f*p.y-.27f*t)+.31f*w.y*5);
  F rad=length-76*max(0.f,time)+adv*1.26f+1.01f*noise(p.x*.069f+t*.08f,p.y*.18f+.37f*t);
  F energy=S(-.032f,.06f,time)*S(.76f,.096f,time)*(.038f+.45f*amp);
  F crest=G((w.y-.03f*w.x-.026f)/.048f);
  F backlit=sat(.21f+.67f*noise(.16f*p.x+1.7f*w.x,.23f*p.y+.07f*t)-.27f*ring.y/(length+1.f));
  F foam=G((rad+2.8f)/5.7f)*backlit*G((w.x-.018f-.62f*w.y)/.075f);
  col=col+C{138,98,47}*energy*(1.08f*foam+.69f*G(rad/1.17f)*backlit);
  col=col+C{118,84,37}*(G(length/12)*G(time/.059f)*(.32f+.58f*crest));
  col=col+C{13,12,9}*(energy*(G(rad/1.73f)-.59f*G((rad+2.4f)/1.63f)+.33f*G((rad+6.6f)/2.62f)));
  F meniscus=G(length/9)*poleWet(t)*G(time/.136f);
  col=col+C{57,42,17}*(meniscus*(.6f+.43f*adv));
 }
 return col;
}
extern "C" void panorama(U*buf,int W,int H,float*paint,float*waves,float*cap,F x,F y,F zoom,F t,int mode,F angle){

 film=(Paint*)paint;water=(Wave*)waves;shorts=(Wave*)cap;
 if(raft!=1){pool::tick=0;raft=1;}
 // Skip the costly horizon integration while the camera sees only near water.
 Camera test{x,y,zoom,cosf(angle),sinf(angle)};
 if(farCam.project(test.plane(640,0)).y<325) vapor::bake(t); else vapor::illuminate(t);
 history(t);ligature::settle(t);balance::update(t);scale86=scale81=zoom;pigments::move();retentive::advance(t);
 if(mode==2)return;
 retentive::finishFilm();
 emulsion81::advect();dawn::unobstructed=.48f+.51f*vapor::irradiance;dawn::insolation=.29f+.68f*vapor::irradiance;
 Camera cam{x,y,zoom,cosf(angle),sinf(angle)};
 for(int i=0;i<W;i++){
  F lo=-500.f,hi=1290.f;
  for(int n=0;n<20;n++){
   F v=(lo+hi)*.5f;
   V ref=farCam.project(cam.plane((i+.5f)*1280/W,v));
   if(ref.y>vapor::shore(ref.x))hi=v;else lo=v;
  }
  waterTop[i]=hi*H/720;
 }
 auto block=[&](int k){
 fill_n(paintTop[k],W,9999.f);
 for(int j=k;j<H;j+=9)for(int i=0;i<W;i++){
  F u=(i+.5f)*1280/W,v=(j+.5f)*720/H;
  V plane=cam.plane(u,v);

  F amt=1.03f*S(173,388,farCam.project(plane).y);
  V p=hit71(cam,u,v,plane,amt);
  hasDye=false;
  C col=scene(p,t,angle);
  if(hasDye)paintTop[k][i]=min(paintTop[k][i],F(j));
  U*dst=buf+3*(j*W+i);
  auto tone=[](F h){return U(clamp(.5f+(h<236?h:236+19*(1-expf((236-h)/22))),0.f,255.f));};
  dst[0]=tone(col.r);dst[1]=tone(col.g);dst[2]=tone(col.b);
 }};
 thread workers[8];for(int j=1;j<9;j++)workers[j-1]=thread(block,j);block(0);for(auto&th:workers)th.join();
 touches(buf,W,H,t,cam);
}
