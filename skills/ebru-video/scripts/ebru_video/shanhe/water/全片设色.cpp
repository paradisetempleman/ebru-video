#include <cmath>
#include <algorithm>
#include <thread>
#include <cstdint>
using namespace std;
using F=float;
struct RGB{
 F r,g,b;
 RGB operator+(RGB a)const{return{r+a.r,g+a.g,b+a.b};}
 RGB operator-(RGB a)const{return{r-a.r,g-a.g,b-a.b};}
 RGB operator*(F s)const{return{r*s,g*s,b*s};}
};
F sat(F a){return clamp(a,0.f,1.f);}
F S(F a,F b,F x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
F sq(F x){return x*x;}
F bell(F x){return expf(-x*x);}
F lum(RGB p){return .2126f*p.r+.7152f*p.g+.0722f*p.b;}
RGB mix(RGB a,RGB b,F k){return a+(b-a)*k;}
F roll(F a){return a>238?238+17*(1-expf((238-a)/17)):a<13?13*expf((a-13)/13):a;}
using U=uint8_t;
struct Setting{
 RGB zenith,haze,sky,mid,deep,ridge,sun;
 F brilliance,depth,ink,greens,heat,cool;
};
static const Setting sets[]={
 {{-21,-7,8},{19,-2,-27},{18,-5,-16},{-18,2,3},{-39,-21,-10},{-23,-14,-2},{13,-62,-47},.76f,.72f,.81f,.72f,.72f,.89f},
 {{-21,-31,5},{26,-12,-45},{22,-15,-17},{-30,-2,3},{-54,-34,-11},{-40,-32,-6},{20,-83,-54},1.05f,1.13f,1.1f,1.06f,1.18f,1.16f},
 {{-58,-18,17},{19,1,-38},{19,-8,-17},{-35,3,-5},{-53,-24,-20},{-33,-14,-4},{17,-73,-49},.88f,.95f,.91f,1.4f,.95f,1.12f},
 {{-42,-34,10},{21,-13,-30},{15,-15,-11},{-21,0,1},{-36,-20,-13},{-31,-27,-8},{14,-73,-53},.83f,.91f,.97f,1.27f,1.09f,.9f},
 {{-35,-27,3},{24,-8,-31},{23,-19,-22},{-21,3,2},{-38,-25,-12},{-31,-22,-5},{13,-70,-52},.95f,.91f,.95f,1.20f,1.12f,.94f},
 {{-44,-36,1},{21,-11,-34},{16,-13,-14},{-21,-2,3},{-44,-27,-10},{-40,-27,-8},{13,-69,-50},.94f,.94f,.90f,1.06f,1.04f,1.02f}
};
extern "C" void filmGrade(U* src,U* dst,U* broad,F* mat,F tx,F ty,F weight,int style,int W,int H,int frame){
 Setting a=sets[style];
 auto run=[&](int k){
 for(int j=k;j<H;j+=7)for(int i=0;i<W;i++){
  int index=j*W+i;
  const U* raw=src+3*index;
  RGB p{F(raw[0]),F(raw[1]),F(raw[2])};
  F inv=1/(mat[6]*i+mat[7]*j+mat[8]);
  F x=(mat[0]*i+mat[1]*j+mat[2])*inv,y=(mat[3]*i+mat[4]*j+mat[5])*inv;
  F dx=x-tx,dy=y-ty;
  F Y=lum(p),yl=broad[index];
  F cb=p.b-p.r,teal=p.g-p.r,blue=p.b-p.g,ochre=-cb;
  F disc=S(59.f,45.f,hypotf(dx,1.041f*dy))*S(55,123,ochre)*S(31,62,-teal);
  F air=S(338,205,y),bay=S(186,375,y),deep=S(312,1100,y);
  F mountains=bell((y-249)/114)*S(1,33,teal)*S(240,156,Y);
  F sky=air*S(178,226,Y)*S(35,-8,teal);
  F high=S(6,215,211-y);
  F amber=bell(dx/516)*bell((y-220)/284);
  F clear=S(152,224,Y);
  F inSun=bell(dx/(136+.18f*max(0.f,y-300)))*S(210,352,y)*S(1080,510,y);
  F warm=S(6,51,ochre)*S(123,192,Y);
  F fire=inSun*S(6,64,ochre)*S(157,225,Y);
  F gold=S(40,105,ochre)*S(72,158,p.g)*S(10,74,-blue)*S(95,41,-teal)*bay;
  F cinnabar=S(42,117,-teal)*S(68,146,ochre)*S(192,100,p.g)*S(510,780,y)*S(1020,1400,x);
  F black=S(119,49,Y)*S(73,24,abs(cb))*S(928,1176,x);
  F lapis=S(11,45,blue)*S(33,81,cb)*S(213,126,Y)*bay;
  F malachite=S(13,45,teal)*S(24,-2,blue)*S(191,97,Y)*bay*S(900,725,y)*S(1152,900,x);
  F brown=S(3,30,ochre)*S(180,70,Y)*(1-cinnabar);
  F jade=(1-warm)*(1-lapis*.9f)*(1-black)*(1-cinnabar)*(1-brown)*S(34,93,Y);
  F water=bay*jade*S(-9,24,teal);
  F tonal=bell((Y-143)/98);
  F contrast=((-11.f-12.2f*deep)*tonal+9.f*S(181,238,Y))*a.depth;
  contrast*=S(10,91,Y)*(1-.43f*sky);
  F detail=clamp((Y-yl)*.16f,-9.f,9.f)*(.59f+.61f*mountains+.52f*water+.37f*gold+.58f*fire);
  // Split mineral blues, jade and amber, anchoring the neutral ink independently.
  F gain=.24f*a.cool+water*.28f*a.cool+.17f*warm*a.heat+.25f*lapis+.12f*gold;
  gain*=1-.81f*black-.51f*brown;
  RGB z=p+(p-RGB{Y,Y,Y})*gain+RGB{1,1,1}*(contrast+detail);
  F airFall=sky*(.58f+.42f*S(225,185,Y))*(1-.58f*amber);
  z=z+a.zenith*(airFall*high)+a.haze*(sky*(.36f+.64f*amber)*(1-high*.69f));
  z=z+a.sky*(air*warm*(.38f+amber*.68f)) + a.ridge*(mountains*(.65f+.35f*tonal));
  z=z+mix(a.mid,a.deep,deep)*(water*(.76f+.24f*tonal));
  z=z+RGB{-9,-5,10}*(a.depth*water*deep*deep);
  // Preserve a pale breathing space through the middle distance. Keep the foreground more saturated.
  F pearl=clear*(1-warm)*(1-sky);
  z=z+RGB{-4,4,3}*(pearl*bay);
  z=z+RGB{8,4,14}*(a.ink*lapis)+RGB{2,13,-19}*(malachite*a.greens);
  z=z+RGB{7,1,-5}*black+RGB{9,-3,-11}*brown;
  z=z+RGB{8,-8,-24}*(a.heat*warm*bay*(1-.82f*gold));
  z=z+RGB{19,-2,-32}*(fire*a.brilliance)+RGB{18,10,2}*(fire*S(218,247,Y));
  z=z+RGB{14,2,-18}*(gold*a.brilliance*(1-.8f*fire));
  z=z+RGB{8,-12,-5}*cinnabar;
  // The solar limb is keyed from tracked source colour, including passing cloud.
  RGB solar=p+a.sun+RGB{.21f,1.18f,.64f}*(Y-180);
  z=mix(z,solar,.93f*disc);
  if(style>=3){
   // Rebuild the sun shoulder from the source luminosity, keeping darker horizontal cloud lines.
   F sunY=clamp((Y-137)/64,0.f,1.f);
   RGB discTone=mix({249,61,29},{255,127,49},sunY)+RGB{.15f,1.02f,.8f}*clamp((Y-yl)*.54f,-14.f,14.f);
   discTone=discTone+RGB{.05f,.62f,.42f}*(p.g-158);
   z=mix(z,discTone,.93f*disc);
   F side=S(.09f,.68f,abs(dx)/1024)*S(235,20,y);
   z=z+RGB{-18,-8,4}*(side*sky);
   // Cooler slate crest, luminous return in the mist and the high parts of the reflected image.
   z=z+RGB{-5,-3,6}*(mountains*(1-warm));
   z=z+RGB{5,3,1}*(1-mountains)*bell((y-260)/55.f)*clear;
   F light=bell(dx/(250+.085f*max(0.f,y-330)))*bell((y-441)/330)*warm;
   z=z+RGB{3,-7,4}*(light*(1-gold));
   F smith=warm*bay*S(202,241,Y);
   z=z+RGB{0,5,32}*smith;
   // Separate the intense mineral deposits from the quieter jade around them.
   F oil=sat(lapis+malachite+gold);
   F reed=S(6,49,teal)*S(22,2,blue)*S(154,98,Y)*bay;
   F shade=bell((Y-121)/84);
   z=z+RGB{4,5,-6}*(reed*(1-brown));
   z=z+RGB{4,1,-4}*(water*deep*shade)+RGB{5,0,2}*lapis;
   z=z+RGB{0,1,-6}*(malachite*(1-lapis));
   z=z+RGB{4,1,1}*(1-oil)*water;
   F blackPoint=1-S(52,134,Y);
   z=z+RGB{5,3,2}*(blackPoint*(.3f+.7f*brown));
   z=mix(z,p,.10f*water*(1-oil)+.085f*gold+.088f*brown);
   if(style==3){
    z=z+RGB{-1,-10,6}*(sky*warm*bell(dx/389)*(1-disc));
    z=z+RGB{1,18,6}*(disc*S(192,143,Y));
    z=z+RGB{-3,1,-2}*(clear*bell((y-307)/76)*(1-.33f*amber));
    z=z+RGB{2,3,4}*(black*bay*.52f);
   }
   if(style==4)z=z+RGB{-4,-9,-3}*(sky*amber*(1-disc));
   if(style==5)z=z+RGB{4,4,-4}*(water*deep);
   // Keep colour separation in very bright cloud and in deep blue shadows.
   F top=max({z.r,z.g,z.b});
   F excess=max(0.f,top-237);
   z=z+RGB{-.24f,.145f,.12f}*(excess*S(230,277,z.r)*(.28f+.72f*(1-disc)));
   F low=min({z.r,z.g,z.b});
   F ky=sat((15.f-low)/(max(0.f,lum(z)-low)+17.f));
   z=mix(z,RGB{lum(z),lum(z),lum(z)},.77f*ky);
  }
  #include "映水.inc"
  F dither=0;
  uint32_t seed=uint32_t(index)*747796405u+2891336453u;
  seed=((seed>>((seed>>28)+4))^seed)*277803737u;
  dither=F((seed^(seed>>22))&255)/255.f-.5f;
  auto out=[&](F a,F b){return U(clamp(a+(roll(b)-a)*weight+.5f+dither*.88f*weight,0.f,255.f));};
  U* q=dst+3*index;q[0]=out(p.r,z.r);q[1]=out(p.g,z.g);q[2]=out(p.b,z.b);
 }
 };
 thread workers[6];for(int l=1;l<7;l++)workers[l-1]=thread(run,l);run(0);for(auto& th:workers)th.join();
}
