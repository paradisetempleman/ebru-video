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
constexpr int NX=3200,NY=560;
static C ridge[NY][NX];
static F coast[NX];
static C mirrored[NY][NX];static F masks[NY][NX],mirrorAlpha[NY][NX];
static F hills(F x,int i){
 F X=x*.0047f;
 F v=fbm(X+i*6.3f,i*39.13f+40,7);
 F r=fbm(X*2.1f-2*i,9.71f*i+1.31f,6);
 F horizon=29+24*v+19*r+9*G((x-892)/194);
 if(i==0)return horizon-36-22*G((x-568)/123);
 if(i==1)return horizon-18-57*G((x-128)/174)+9*G((x-913)/133);
 if(i==2)return 36-70*G((x-404)/132)-58*G((x-1276)/117)+21*v+16*r;
 if(i==3)return 96-118*G((x-70)/212)-53*G((x-298)/108)-110*G((x-1280)/180)+19*v+12*r;
 if(i==4)return 118-105*G((x-30)/132)-80*G((x-1210)/95)-52*G((x-508)/78)+24*v+7*r;
 return 193-120*G((x+6)/153)-131*G((x-1257)/121)+23*v+8*r;
}
static void landscape(){
 for(int i=0;i<NX;i++){
  F x=.5f*i-160;F sun=G((x-773)/389);
  F top[6],low[6],slope[6],upper[6];
  F shore=55+11*fbm(x*.0035f,235);
  for(int j=0;j<6;j++){
   top[j]=upper[j]=hills(x,j);
   slope[j]=(hills(x+7,j)-hills(x-7,j))*.0714f;
   low[j]=(j<3?39+j*13:j==3?93:j==4?116:166)+16*fbm(.006f*x+16.2f*j,12.f*j+56.f);
   if(j>2){
    low[j]+=7*G((x-89)/115)-19*G((x-1001)/246);
    top[j]+=j*.68f*fbm(.117f*x,72*j,4)+.25f*j*rnd(i,j);
   }
   if(top[j]<low[j])shore=max(shore,low[j]);
  }
  coast[i]=44+6*fbm(x*.009f,37,4);
  for(int j=0;j<NY;j++){mirrored[j][i]={0,0,0};masks[j][i]=0.f;}
  for(int j=0;j<3;j++)low[j]=min(low[j],coast[i]);
  for(int k=0;k<NY;k++){
   F y=k*.5f-66;
   C sky=mix(C{168,199,201},C{255,218,165},.83f*sun)+C{18,21,19}*(.63f+.21f*fbm(.007f*x,.053f*y));
   C c=sky;F mask=S(coast[i]+1.2f,coast[i]-1.4f,y);
   for(int j=0;j<6;j++){
    F z=y-top[j];if(z<-.5f||y>low[j])continue;
    F elev=sat((low[j]-y)/max(8.f,low[j]-top[j]));
    F a=fbm(.018f*x+j*31+z*.003f,.022f*y+.004f*x,6);
    F b=fbm(.087f*x-46*j,.073f*y+.2f*a,5);
    F foliage=fbm(x*.246f+b,y*.301f+a,4);
    F shade=sat(.45f+.25f*slope[j]+.29f*a+.2f*b+.35f*foliage);
    F gold=sat(.87f*shade+.26f*sun-.19f);
    C land=mix(C{11,45,53},C{64,98,81},shade)+C{64,43,11}*(gold*gold*elev);
    F haze=clamp(.91f-.167f*j+.136f*sun+.12f*(1-elev)+.052f*a,.012f,.971f);
    C mist=mix(C{156,193,194},C{255,221,178},sun*.96f);
    F cloud=G((y-57+18*fbm(.006f*x,17)+5*a)/(12+5*j));
    haze+=(1-haze)*cloud*(.46f+.21f*sun);
    land=mix(land,mist,haze);
    F broadTop=upper[j];
    F cover=S(-1.02f,1.5f,z)*S(low[j]+1.6f,low[j]-2.4f,y)*S(3,18,low[j]-broadTop);
    mask=max(mask,cover);
    int mirror=int(roundf((2*low[j]-y)*2));
    if(mirror>=0&&mirror<NY){
     F depth=max(0.f,low[j]-y);
     F absorption=cover*expf(-depth/(49+9*j));
     C dark=land*.77f+C{0,14,19};
     mirrorAlpha[mirror][i]=lerp(mirrorAlpha[mirror][i],1.f,absorption);
     mirrored[mirror][i]=mix(mirrored[mirror][i],dark,absorption);
    }
    c=mix(c,land,cover);
   }
   ridge[k][i]=c;masks[k][i]=mask;
  }
 }
}
inline C sampleHill(F x,F y){
 x=clamp((x+160)*2,.001f,NX-1.01f);y=clamp((y+66)*2,.001f,NY-1.01f);
 int a=x,b=y;F r=x-a,s=y-b;return mix(mix(ridge[b][a],ridge[b][a+1],r),mix(ridge[b+1][a],ridge[b+1][a+1],r),s);
}
inline F terrainMask(F x,F y){
 if(y>210)return 0;
 x=clamp((x+160)*2,.001f,NX-1.01f);y=clamp((y+66)*2,.001f,NY-1.01f);
 int a=x,b=y;F r=x-a,s=y-b;
 return lerp(lerp(masks[b][a],masks[b][a+1],r),lerp(masks[b+1][a],masks[b+1][a+1],r),s);
}
inline C mountainMirror(F x,F y,C water){
 if(y>278||y<0)return water;
 x=clamp((x+160)*2,.001f,NX-1.01f);y=clamp(y*2,.001f,NY-1.01f);
 int a=x,b=y;F r=x-a,s=y-b;
 F amt=lerp(lerp(mirrorAlpha[b][a],mirrorAlpha[b][a+1],r),lerp(mirrorAlpha[b+1][a],mirrorAlpha[b+1][a+1],r),s);
 return water*(1-amt)+mix(mix(mirrored[b][a],mirrored[b][a+1],r),mix(mirrored[b+1][a],mirrored[b+1][a+1],r),s);
}
inline F shoreAt(F x){x=clamp((x+160)*2,.1f,NX-1.01f);int a=x;return lerp(coast[a],coast[a+1],x-a);}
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
static Camera farCam{552,285,.823f,.772f,sqrtf(1-sq(.772f))};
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
 F x=1.5f*p.x,y=1.5f*p.y;if(x<0||y<0||x>=1919||y>=1079)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 auto*q=film+j*1920+i;
 return (q[0]*(1-a)+q[1]*a)*(1-b)+(q[1920]*(1-a)+q[1921]*a)*b;
}
