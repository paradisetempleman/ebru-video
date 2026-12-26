#include <cmath>
#include <algorithm>
#include <thread>
using namespace std;
using F=float;
struct C{F r,g,b;
 C operator+(C b)const{return{r+b.r,g+b.g,this->b+b.b};}
 C operator-(C b)const{return{r-b.r,g-b.g,this->b-b.b};}
 C operator*(F f)const{return{r*f,g*f,b*f};}};
using U=unsigned char;
C rgb(const U*p){return {F(p[0]),F(p[1]),F(p[2])};}
C mix(C a,C b,F t){return a+(b-a)*t;}
F sat(F q){return clamp(q,0.f,1.f);}
F S(F a,F b,F t){F k=sat((t-a)/(b-a));return k*k*(3-2*k);}
F G(F q){return expf(-q*q);}
F grey(C p){return .22f*p.r+.68f*p.g+.1f*p.b;}
extern "C" void transition(U*base,U*wave,U*facet,U*diffuse,U*dst,F*map,int i){
 const F link=S(680,741,i),lift=S(698,748,i);
 F fade=S(757,738,i);
 F detail=link*fade;
 F tm=i;
 F select=S(686,721,i)*S(750,727,i);
 F entering=S(728,745,i);
 auto row=[&](int k){
 for(int y=k;y<1080;y+=7){
  F xinv=1/(map[7]*y+map[8]);
  F V=(map[4]*y+map[5])*xinv;
  F yy=F(y)/1080;
  for(int x=0;x<1920;x++){
   F Ux=(map[0]*x+map[1]*y+map[2])*xinv;
   int offset=(1920*y+x)*3;
   C p=rgb(base+offset),w=rgb(wave+offset),f=rgb(facet+offset),d=rgb(diffuse+offset);
   F dx=Ux-964,dy=V-645;
   F rho=max(abs(dx),abs(dy));
   F l=grey(p),lw=grey(w);
   F inkCore=S(121,52,l)*S(80,36,p.b-p.r);
   F inkOnWater=S(24,92,grey(d)-l)*S(112,24,p.b-p.r)*S(42,3,p.g-p.r);
   F stroke=max(inkCore,inkOnWater);
   F amber=S(14,72,p.r-p.b)*S(126,77,p.g);
   F wax=S(67,38,rho)*S(-11,37,p.r-p.g);
   F pearl=S(37,27,rho)*S(81,137,p.r);
   F verm=S(63,35,rho)*S(3,73,p.r-p.g)*S(3,72,p.r-p.b);
   F print=max(max(wax,pearl),verm);
   F vein=S(12,42,p.b-p.g)*S(90,46,p.r);
   F shore=S(738,675,Ux)*S(725,744,i)*sat(.31f+vein+.69f*S(16,63,p.r-p.b));
   F ink=S(165,73,l)*S(79,32,p.b-p.r)*S(26,5,p.g-p.r);
   F key=1-max({print,stroke,ink,amber,shore});
   F water=sat(key)*S(32,88,l);
   F glare=S(12,83,p.r-p.b)*S(121,208,l);
   F angle=G((dy+67)/93);
   F shield=1-.87f*glare;
   F edge=S(55,22,rho);
   F gleam=G((p.r-p.g-13)/34)*S(158,212,l);
   F root=sat(.25f+.75f*S(39,70,rho));
   // Observe a common height field through two different focal footprints.
   // Resolve the small ripples progressively while the broader reflection is still visible.
   C facets=mix(f,w,.24f+.69f*lift);
   F small=detail*(.882f-.233f*angle*(1-lift));
   F broad=detail*(.72f+.14f*lift);
   F height=grey(facets)-grey(d);
   F crest=sat(.51f+height*.031f);
   F glancing=S(105,193,l)*G((p.r-p.b-4)/60);
   F inherit=.30f*glancing*(1-entering)+.21f*gleam;
   // Reference sky keeps a long warm reflection on the upper left of the moving lake.
   F sunPath=G((Ux-616)/146)*G((V-421)/262);
   F wash=G((Ux-793)/190)*G((V-490)/144);
   F gleamNear=(.18f+.82f*G((dx+48+111*lift)/167))*G((dy+113)/111);
   F light=select*(.29f*gleamNear+.52f*wash+.37f*sunPath);
   F upwind=G((Ux-719)/157)*G((V-437)/135)*S(700,728,i)*S(747,731,i);
   F glintNear=S(703,725,i)*S(744,731,i)*G((V-465)/181)*G((Ux-803)/236);
   C colour=d+(p-d)*(1-broad*(1-inherit));
   C reflect=(facets-d)*(.93f*small+.13f*detail*crest);
   C gold=C{48,20,-9}*(light*(.65f+.42f*crest))+
          C{31,7,-19}*(upwind*(.63f+.68f*crest))+C{12,3,-5}*glintNear;
   gold=gold*(1-.49f*S(201,241,lw));
   C tint=C{6,5,6}*(detail*(1-entering));
   C result=colour+reflect+gold+tint;
   F preserve=S(146,232,l)*S(16,74,p.r-p.b);
   C out=mix(p,result,water*shield*(1-.7f*preserve));
   // The pigment attenuates the reflection, retaining separate red and pearl detail.
   F coat=(.21f*stroke+.174f*print+.065f*root*print)*detail;
   out=out+C{.94f,.99f,1}*(clamp(height,-29.f,34.f)*coat);
   F shine=G((l-156)/58)*S(.025f,.74f,print)*G((p.r-p.g-86)/61);
   out=out+C{.91f,.83f,.67f}*(.093f*shine*height*detail);
   F channel=sat((p.r-p.g-18)/91);
   F shell=S(89,42,rho)*channel;
   // Ease the chroma of the cinnabar as the camera turns. White filaments are held out by the channel mask.
   out=out+C{2,-2,-1}*(select*shell);
   out=out+C{-5.4f,1.8f,-1.2f}*(G((tm-726.4f)/8.3f)*shell)+C{4.f,-2.f,1.f}*(G((tm-737.2f)/5.9f)*shell);
   F grain=F((uint32_t(offset)*21577537u>>20)&4095)/4096-.5f;
   auto put=[&](F v){return U(clamp(v+.5f+.68f*detail*grain,0.f,255.f));};
   U*u=dst+offset;u[0]=put(out.r);u[1]=put(out.g);u[2]=put(out.b);
  }
 }
 };
 thread th[6];for(int k=0;k<6;k++)th[k]=thread(row,k+1);row(0);for(auto& h:th)h.join();
}
