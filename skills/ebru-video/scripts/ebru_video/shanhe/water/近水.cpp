#include "morning37.h"
#include "同水.h"
#include "色股.h"
struct P{U r,g,b;};
constexpr int W=1920,H=1080;
inline C read(P*src,F x,F y){
 x=clamp(x,0.f,1918.999f);y=clamp(y,0.f,1078.999f);
 int a=x,b=y;x-=a;y-=b;
 P*q=src+b*W+a;
 auto value=[](P a){return C{F(a.r),F(a.g),F(a.b)};};
 return mix(mix(value(q[0]),value(q[1]),x),mix(value(q[W]),value(q[W+1]),x),y);
}
inline F amount(C v){
 F red=S(14,94,v.r-v.g);
 F blue=S(8,56,v.b-v.g)*S(149,76,v.g);
 F ink=S(91,32,gray82(v))*S(56,22,v.b-v.r);
 return sat(red+blue+ink);
}
extern "C" void sheet(P*src,P*dst,Parcel*flow,F*cam,Travel*model,int i){
 flow83=model;
 field82=flow;
 F X=cam[0]*1.5f,Y=cam[1]*1.5f,cx=cam[2],cy=cam[3],z=cam[4]*1.5f,si=cam[5],t=i/24.f;
 F m=.286f+.089f*sinf(.84f*t);
 F cross=S(29,62,i),surf=S(45,75,i),written=S(437,470,i);
 F fall=S(650,658,i)*S(679,669,i);
 F pull=S(695,743,i);
 auto job=[&](int k){
 for(int j=k;j<H;j+=7){
  F y=cy+(j-540)/(z*si);
  for(int l=0;l<W;l++){
   F x=cx+(l-960)/z;V p{x,y};F ax=l-X;
   F r=1.09f+10.45f*(1-expf(-max(ax,0.f)/243));
   F shield=S(-10.f,1.f,ax)*S(1.5f*r+14.f,1.5f*r+2.f,abs(j-Y+m*ax));
   F tip=S(2,30,hypotf(ax,j-Y));
   F live=(1-shield)*tip;
   if(live<.0001f)continue;
   F top=S(740,95,j),rise=lerp(.26f+.58f*top,1,cross);
   F koi=fall*G((x-986)/108)*G((y-590)/84);
   F contact=1-.92f*koi;
   Parcel a=parcel(p);
   F nx=a.x,ny=a.y;
   F h=a.h;
   F fracture=noise(x*.19f-.48f*t+1.9f*nx,.47f*y+.54f*t+.48f*h);
   F wind=noise(x*.057f+.087f*t,.124f*y-.21f*t+.14f*h);
   F crest=ny+.29f*nx+.72f*a.c+.017f*fracture;
   F gate=sat(.28f+.78f*wind+.53f*fracture+.28f*h);
   F glancing=G((nx+.02f*wind+.025f*fracture-.016f)/.037f);
   F facets=noise(.048f*x+.11f*h,.089f*y-.22f*t);
   F light=(.35f+.65f*gate)*G((crest-.041f-.02f*facets)/.023f)*G((nx+.012f)/.079f);
   F slope=(.22f+.78f*glancing)*G((ny-.22f*nx+.027f-.39f*a.c+.006f*h)/.016f)*G((nx-.019f)/.065f);
   F high=G((ny+.36f*nx+.051f+.011f*h)/.036f);
   F shadow=G((crest+.092f)/.036f);
   F pool=G((x-cx+77*nx+11*h+26*facets)/193)*G((y-cy+34)/167);
   F glint=(.07f+.93f*gate)*G((crest-.066f+.018f*h)/.012f)*G((nx+.018f+.28f*a.c)/.036f);
   F fire=sat(.57f+.42f*facets+.11f*h+.17f*pool);
   F tower=G((x-177)/48)*G((y-364)/73);
   F script=written*S(689,768,x)*S(603,555,y);
   Travel tr=shift83(p);
   F pond=sat(1.7f*tr.density);
   F strength=live*rise*contact;
   F warm=S(279,313,i)*S(441,425,i);
   F seal=S(642,686,i)*S(865,932,x)*S(558,598,y);
   F safety=1-.51f*tower-.26f*script-.31f*seal;
   F wet=sat(.37f*light+.45f*slope+.2f*high+.12f*glint);
   // Sample along two characteristics. The margin stretches farther than the body.
   V small=limit82(a.drift*.64f+a.shear*.34f+V{nx*4.1f+.17f*h,ny*4.9f+.18f*h},1.9f);
   F drag=cross*(.53f+.47f*pond)*(1-.27f*pull);
   V bulk=limit82(tr.core*2.87f,4.31f);
   V part=small*(1-.74f*drag)+bulk*drag;
   F carry=strength*safety*(1-.22f*pull);
   F u=l-z*part.x*carry,v=j-z*si*part.y*carry;
   auto safeRead=[&](F rx,F ry){
    if(rx>X-14 && abs(ry-Y+m*(rx-X))<1.5f*r+3.f)return read(src,l,j);
    return read(src,rx,ry);
   };
   C c=safeRead(u,v);
   F mass=amount(c),edge=0,lip=0;
   if(cross>0 && (tr.density>.008f || mass>.001f || c.r>c.g+20 || c.b>c.g+12)){
     V slip=limit82(tr.edge*4.26f,4.77f);
     F dx=.94f*z,dy=.94f*z*si;
     C a0=safeRead(u-dx,v),a1=safeRead(u+dx,v),b0=safeRead(u,v-dy),b1=safeRead(u,v+dy);
     auto load=[](C q){return .68f*amount(q)+.0024f*(q.r-q.b)-.0017f*gray82(q);};
     F gx=load(a1)-load(a0),gy=load(b1)-load(b0);
     edge=sat(hypotf(gx,gy));
     V tan=limit82({-gy,gx},.65f);
     F strain=tan.x*slip.x+tan.y*slip.y;
     V pull=slip+tan*(strain*.71f);
     V lag=limit82(tr.tail*5.2f,5.13f);
     V trace=lag+tan*(.87f*(lag.x*tan.x+lag.y*tan.y));
     F stretched=S(.045f,.41f,tr.stress);
     F fine=sat(.67f*(1-tr.density)+.19f*facets+.10f*fracture+.22f*edge);
     F place=(.086f+.32f*fine+.072f*warm)*carry*cross;
     auto draw=[&](F q){
       F delay=S(.018f,1.46f,q)*(.63f+.35f*stretched);
       V leg=pull*(1-delay)+trace*delay;
       return safeRead(u-z*q*leg.x,v-z*si*q*leg.y);
     };
     C vein=draw(place),tip=draw(place+.76f*carry*cross),neck=draw(place+.39f*carry*cross);
     F deposit=sat(.28f*edge+.27f*(1-mass)+.11f*fine)*cross*carry;
     F join=amount(neck)*amount(tip);
     C trail=mix(neck,tip,.32f);
     F split=(.13f+.45f*join+.22f*amount(neck))*deposit;
     F contactLine=G((load(vein)-.34f-.19f*wind)/.36f)*edge;
     F thread=(.26f+.74f*stretched)*S(.061f,.56f,amount(neck))*contactLine;
     C wisp=draw(place+carry*(.96f+.79f*thread));
     C side=safeRead(u-z*carry*(.81f*trace.x+.29f*pull.x),v-z*si*carry*(.81f*trace.y+.29f*pull.y));
     trail=mix(trail,mix(wisp,side,.31f),thread*.65f);
     split+=.28f*thread*carry*cross;
     c=mix(vein,trail,split);
     mass=amount(c);
     lip=(.77f*gy-.36f*gx)*(.91f+.35f*tr.squeeze);
     F ridge=sat(mass*(.18f+.78f*edge));
     F compression=clamp(tr.squeeze*2.1f+tr.pressure*1.9f,-.59f,.59f);
     C mean=(a0+a1+b0+b1)*.25f;
     c=c+(c-mean)*(.096f*strength*(1-.52f*edge)*mass);
     c=c+C{.92f,.99f,1.f}*(strength*cross*(ridge*(8.2f*lip-6.f*compression)-mass*(2.9f+6.25f*compression)));
   }
   F level=gray82(c);
   F metal=S(23,90,c.r-c.b)*S(82,161,c.g);
   F red=S(28,149,c.r-c.g);
   F phase=(.41f+.27f*surf+.17f*cross)*(1-.32f*S(664,715,i))*(.56f+.44f*S(80,148,i));
   F coverage=(.44f+.56f*S(14,105,level))*(1-.45f*script);
   F dim=S(251,166,level);
   F flux=(17*light+11*slope+7*high+40*glint)*fire+64*ny+27*nx+3.43f*h-4.28f-7.65f*shadow;
   C tint=mix({163,217,229},{255,242,196},sat(.21f+.63f*pool+.18f*metal+.105f*h));
   F oil=(.12f+.88f*gate)*G((ny+.29f*nx+.047f+.031f*lip-.018f*facets)/.019f)*G((nx-.004f)/.068f);
   F facing=G((crest+.043f*lip-.03f+.035f*tr.squeeze)/.021f);
   F bulge=sat(.18f+.46f*tr.edge.length()+.4f*tr.tail.length()+.23f*tr.stress+.63f*tr.pressure);
   F surface=(.012f+.041f*wet+.055f*oil+.028f*glint*fire+.197f*edge*facing+.091f*facing*bulge)*mass;
   // A grazing reflection collects on a curled lip and vanishes where the film recedes.
   F fillet=G((ny-.13f*lip+.19f*nx+.027f-.035f*tr.squeeze)/.021f);
   F line=fillet*edge*sat(.57f+.79f*lip)*(.36f+.72f*gate);
   surface+=.23f*line;
   F inkRoll=G((.7f*ny+.17f*nx+.022f-.033f*tr.edge.y+.018f*facets)/.031f);
   surface+=.102f*inkRoll*script*bulge*mass;
   c=c+C{.78f,.93f,1.f}*(strength*mass*(6.f*tr.core.y+14.f*tr.squeeze+4.f*facets));
   surface*=1-.013f*script-.22f*red;
   F beam=(.26f+.45f*gate+.29f*glancing)*(.036f*oil+.042f*light+.019f*high+.066f*glint*fire);
   c=mix(c,tint,(surface+beam*(1-.79f*mass))*phase*strength*(.44f+.56f*dim));
   c=c+C{.95f,.99f,1}*(phase*strength*(flux*(.61f+.018f*mass)*coverage*(flux>0?.33f+.67f*dim:1.f)+lip*(6+14*oil)+metal*(21*wet-6)));
   auto byte=[](F x){return U(clamp(x+.5f,0.f,255.f));};
   dst[j*W+l]={byte(c.r),byte(c.g),byte(c.b)};
  }
 }
 };
 thread th[6];for(int j=0;j<6;j++)th[j]=thread(job,j+1);job(0);for(auto& a:th)a.join();
}
