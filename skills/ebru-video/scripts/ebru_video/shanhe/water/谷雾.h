namespace vapor{
constexpr int W=2172,H=724,L=2048;
static const C* source;
static F ridges[L],irradiance,center;
static const F R=35.8f;
inline C sample(F x,F y){
 x=clamp(x,.02f,W-1.01f); y=clamp(y,.02f,537.8f);
 int i=x,j=y; const C* p=source+j*W+i;
 return mix(mix(p[0],p[1],x-i),mix(p[W],p[W+1],x-i),y-j);
}
inline F shore(F x){
 return 181.f+6*G((x-40)/257)+6*G((x-1221)/180)+1.78f*noise(.015f*x,81)+.46f*noise(.084f*x,56);
}
inline F tx(F x){return 1190+(x-dawn::X)*1.67f;}
inline F lift(F x){return .38f+.31f*G((x-706)/235)+.24f*G((x-1150)/221);}
inline F crest(F x){
 F u=clamp(x*1.5f,.01f,L-1.01f);int j=u;
 return lerp(ridges[j],ridges[j+1],u-j);
}
inline void init(){
 F trail[L];
 for(int i=0;i<L;i++){
  F x=i/1.5f,px=tx(x),best=-999,py=480;
  for(int j=340;j<=510;j++){
   C a=sample(px,j-2.f),b=sample(px,j+1.f);
   F score=(a.r-b.r)*.8f+(a.g-b.g)*.2f;
   if(score>best && a.r-a.b>19){best=score;py=j;if(score>23)break;}
  }
  // Very pale saddle: exclude the darker mid-distance tree line from skyline fitting.
  static constexpr F anchors[]={459,460,464,470,475,478,480,483,486,488,485,482,479,478,477};
  F k=clamp((px-1050.f)*.05f,0.f,13.999f);int u=k;
  F contour=lerp(anchors[u],anchors[u+1],k-u);
  F valley=S(1050,1101,px)*S(1315,1254,px);
  F saddle=contour+4.1f*G((px-1194)/34.f)-2.6f*G((px-1164)/17.f)+1.38f*noise(.093f*px,31)+.68f*noise(.21f*px,37);
  py=lerp(py,saddle,valley);
  trail[i]=shore(x)-(537.5f-py)*lift(x);
 }
 for(int i=0;i<L;i++){
  F a=0,b=0;
  for(int j=-4;j<=4;j++){F m=G(j/1.74f);a+=m*trail[clamp(i+j,0,L-1)];b+=m;}
  ridges[i]=a/b;
 }
}
// Thin cloud passing in front of the limb; transport in two shearing strata.
inline F cirrus(F x,F y,F a){
 F u=x-21.2f*a-2.2f*noise(.018f*x,.04f*y-.26f*a);
 F broad=fbm(.009f*u,.052f*y+.015f*a,4);
 F filament=fbm(u*.037f,.26f*y+.59f*broad+.09f*a,3);
 F l=y-120.f-8.f*noise(u*.014f,16)-7.3f*broad-.028f*(x-700);
 F cover=G((u-623)/43)*sat(.41f+.61f*broad+.4f*noise(.037f*u,.03f*a));
 cover*=.09f+.91f*sat(.37f+.61f*noise(.065f*u-.014f*a,l*.078f)+.48f*filament);
 return cover*(.9f*G(l/(3.04f+1.88f*broad))+.37f*G((l+6.6f-2.55f*filament)/4.4f))*sat(.63f+.47f*filament+.34f*broad);
}
inline F highfog(F x,F y,F a){
 F u=x-7.19f*a;
 F whorl=fbm(u*.0095f,.075f*y+.19f*noise(.017f*u,.033f*y+.26f*a),4);
 F lace=fbm((u-3.2f*a)*.032f,.162f*y+.83f*whorl-.09f*a,3);
 F h=y-154+12*noise(u*.013f,87)+7*whorl+3*lace;
 return G(h/13.4f)*sat(.51f+.47f*lace+.43f*whorl)+G((h+10+4*lace)/6)*sat(.29f+.37f*lace);
}
// Filaments in a moving sheet of cirrostratus. Altitude and shear vary across the frame.
inline F streamer(F x,F y,F a){
 F u=x-(10.43f+.017f*(y-130))*a;
 F z=0;
 for(int i=0;i<3;i++){
  F w=u-1.76f*a*i+319*i;
  F v=y-132.5f+.062f*(x-dawn::X)+5.56f*noise(.017f*w,5.64f+i)+4.53f*(i-1);
  F eddy=fbm(.011f*w,.071f*v+3.07f*i,4);
  F shear=fbm(.027f*w,.193f*v+.63f*eddy+.04f*a,4);
  F lace=noise(.071f*w+.14f*shear,.48f*v+i+.71f*eddy);
  F q=v+4.8f*eddy-1.63f*shear;
  F mass=sat(.33f+.52f*shear+.24f*lace+.32f*eddy);
  z+=mass*G(q/(5.1f+2.04f*eddy))*G((u-636+46*(i-1))/54);
 }
 return sat(z*.89f);
}
#include "散射.h"
inline C horizon(F x,F y,F t,int index){
 F a=t-33.625f,s=shore(x),rim=crest(x),d=x-sx;
 F px=tx(x),h=y-rim,dy=y-center,rad=hypotf(d,dy);
 F open=G(d/225),limb=G(rad/89);
 C original=sample(px,538-(s-y)/lift(x));
 F rho=sat(.16f+.62f*G((y-133)/139)+.19f*noise(x*.004f,.012f*y-.064f*a));
 C sky=mix({188,216,224},{255,238,208},rho);
 F cloud=fbm((x-5*a)*.005f,.052f*y,4);
 F plume=fbm((x-7*a)*.018f,.176f*y+.51f*cloud,4);
 C cloudPlate=sample(px-6*a,44+1.45f*y+.7f*plume);
 C skyMean=sample(px-6*a,44+1.45f*y+9.f);
 F filigree=clamp(.31f*(cloudPlate.r-skyMean.r)+.44f*(cloudPlate.g-skyMean.g),-10.f,10.f);
 sky=sky+C{1.f,.91f,.82f}*(filigree*.84f);
 F stratus=G((y-59+17*cloud)/14)*sat(.29f+.35f*plume+.28f*cloud);
 sky=mix(sky,{255,245,230},stratus*.56f);
 // Amber backscatter gives a soft negative contrast to the cooler mountains.
 sky=mix(sky,{252,156,109},.48f*open*G(dy/83));
 sky=sky+C{9,8,5}*cloud+C{15,2,-5}*(limb+.43f*G(rad/168));
 F e=rad-R;
 F solar=beam[index],hazeLight=glare[index];
 F density=cirrus(x,y,a)*.41f;
 F lumaCloud=sat(.48f+.31f*cloud+.39f*plume);
 sky=mix(sky,C{252,213,163},.64f*density);
 sky=sky+C{21,7,-6}*(lumaCloud*G(d/120)*G(dy/48));
 // Warm-lit tree crowns and haze between forest planes. Land never moves with the fog.
 F front=streamer(x,y,a);
 F g=original.r*.29f+original.g*.61f+original.b*.10f;
 F dim=S(167,67,g);
 F depth=sat(.26f+.47f*open+.35f*S(56,163,g)+.29f*S(511,0,x));
 C rock=mix({56,105,114},{130,161,163},S(32,174,g))+(original-C{g,g,g})*.23f;
 rock=rock+C{.7f,.81f,.88f}*(g-99)*.44f;
 C haze=mix({220,236,229},{255,204,159},G(d/239)*.93f);
 rock=mix(rock,haze,sat(.068f+.456f*depth-.07f*dim));
 F light=G(rad/107)*(.4f+.66f*irradiance);
 rock=rock+C{13,3,0}*light+C{59,36,5}*(light*G(h/1.8f)*S(11,-4,e));
 F gap=S(-5.f,7.f,crest(x)-center);
 F flare=G((d-.41f*(y-152))/96)*G(h/16)*(.37f+.67f*gap);
 C c=mix(sky,rock,S(-1.04f,1.32f,h));
 c=c+C{18,8,3}*flare;

 // Direct light is screened by terrain; paths open as the sun clears the saddle.
 F forward=0;
 if(y>rim-3 && abs(d)<323){
  for(int j=1;j<=5;j++){
   F u=.16f*j;
   F rise=crest(lerp(x,dawn::X,u))-lerp(y,center,u);
   forward+=S(-6,8,rise)*.2f;
  }
 }
 // Multiple sight lines through the gap average out isolated shafts.
 F radial=0;
 for(int j=-2;j<=2;j++){
   F xx=lerp(x,sx+10*j,.34f);
   F yy=lerp(y,center,.34f);
   radial+=S(-11,7,crest(xx)-yy)*.20f;
 }
 F lo=highfog(x-7,y-2,a);
 c=c+C{60,35,8}*(forward*G(d/157)*sat(.12f+lo)*(.34f+.93f*radial)*irradiance);
 F upper=highfog(x,y,a);
 F eddy=x-19*a-8*cloud;
 F peak=G((eddy-920)/98)+.87f*G((eddy-102)/74);
 F collar=y-131+7*noise(.022f*eddy,43)+5*plume-8*cloud;
 upper+=peak*sat(.54f+.43f*plume+.53f*cloud)*G(collar/15)*1.41f;
 c=mix(c,haze+C{23,16,8}*limb,1-expf(-upper*(.66f+.42f*open)));
 // Separate geometric visibility from colour. Thin portions transmit
 // amber light, opaque clouds retain their own cool reflected sky.
 F cotton=sat(front*.91f+density*.83f+.32f*upper);
 F rimAir=G(rad/82);
 F hazeFactor=1-.39f*cotton;
 c=c+C{83,14,-2}*(hazeLight*hazeFactor)+C{26,-8,-14}*(rimAir*irradiance);
 F veil=sat(1-expf(-1.05f*cotton));
 c=mix(c,mix({240,224,202},{282,193,144},rimAir),veil*.71f);
 if(rad<R+8){
   F yy=dy*(1.018f+.021f*S(100,162,y));
   F dr=hypotf(d,yy)-R+.19f*plume;
   F airEdge=G((rim-y-4.3f+.88f*plume)/8.4f)*sat(.34f+.33f*cloud+.36f*plume);
   F mask=S(2.13f,-2.43f,dr)*S(-.76f,6.1f,rim-y)*(1-.49f*airEdge);
   F atmosphere=sat(.83f*front+.47f*density+.47f*upper);
   F energy=sat(.41f+.485f*irradiance-.13f*yy/R-.28f*atmosphere);
   F limbDark=sqrtf(.42f+.58f*sat(1-sq(rad/R)));
   F daylight=energy*(.85f+.09f*limbDark);
   F scatter=sat(.85f+.097f*cloud+.091f*plume+.009f*filigree);
   F irradiant;
   F arc,airVeil;
   opticalDepth(sx+d*.925f,center+dy*.925f,a,irradiant,arc,airVeil);
   F hot=S(.127f,.73f,irradiant)*scatter*sat(.36f+.66f*irradiance-.58f*atmosphere);
   C disc=mix(C{283,16,8},C{360,144,60},daylight);
   disc=disc+C{58,58,47}*hot;
   disc=disc+C{16,14,8}*(hazeLight*limbDark)+C{13,13,7}*(.42f*plume+.34f*filigree*.12f);
   F ice=G((yy-9.28f+.074f*d+3*cloud+2.3f*plume)/4.6f)*sat(.28f+.52f*plume+.39f*cloud);
   F wisps=G((dy+center-133+.077f*d+6*plume)/7)*sat(.14f+.62f*cloud-.53f*plume);
   c=mix(c,disc,mask*(.98f-.56f*atmosphere));
   c=c+C{14,8,2}*(G(dr/6.51f)*(.26f+.39f*irradiance));
   c=mix(c,{277,193,135},(.56f*ice+.38f*wisps)*S(R+8,R-2,rad));
 }
 // Low sun intersects the trailing edge of a drifting vale of mist.
 F uMist=x-11.8f*a;
 F wMist=fbm(.015f*uMist,.13f*y+.13f*cloud,4);
 F drift=G((uMist-614)/75)*G((y-136+.091f*d+4.9f*wMist+2*cloud)/7.25f);
 F edges=G((y-135+.092f*d+4.3f*wMist)/2.68f)*G((uMist-595)/61);
 F cloudOpacity=(.65f*drift+.25f*edges)*sat(.63f+.45f*wMist+.41f*plume);
 c=mix(c,C{277,207,156}+C{4,9,16}*cloud,cloudOpacity);
 return c;
}
inline C low(C c,F x,F y,F t){
 F d=y-shore(x);if(d< -102||d>108)return c;
 F a=t-33.625f;
 F energy=0;
 for(int j=0;j<3;j++){
  F z=j*.5f;
  F u=x-(10.8f+11*z)*a+452*j;
  F v=d+7-13*z-4.7f*noise(u*.018f,z+.21f*a);
  F n=fbm(.008f*u,.049f*v+z*22+.04f*a,4);
  F m=fbm(.016f*u+.33f*n,.131f*v+.62f*n+z*14-.059f*a,3);
  F axis=v+19*noise(.008f*u,32+j)+10*n+4*m;
  F bunch=sat(.24f+.64f*n+.37f*m+.23f*noise(.016f*u,31+j));
  energy+=bunch*(.99f*G(axis/(7+8*z))+.29f*G((axis-9*m)/(19+6*z)));
 }
 F dX=x-dawn::X;
 F scatter=G(dX/178)*(.43f+.81f*irradiance);
 F ray=G((dX-.38f*d)/(57+max(0.f,d*.4f)));
 C mist=mix({225,239,238},{265,215,168},sat(scatter));
 mist=mist+C{24,21,15}*(ray*irradiance);
 F u=x-6.65f*a;
 F tangle=fbm(.019f*u,.156f*y+.033f*a,4);
 F bank=G((d+41+5*tangle-.081f*dX-6*noise(.026f*u,29))/7.4f)*G(dX/142)*sat(.38f+.47f*tangle+.37f*noise(.021f*u,19));
 return mix(c,mist,1-expf(-.78f*energy-.069f*G(d/18)-.57f*bank));
}
}
extern "C" void terrain(C* a){vapor::source=a;vapor::init();}
namespace vapor {

inline void bake(F t){
 illuminate(t);
 auto pass=[&](int k){
  for(int j=k;j<TH;j+=8)for(int i=0;i<TW;i++){
   F x=(i-72)/1.5f, y=(j-11)/1.5f;
   rays[j*TW+i]=horizon(x,y,t,j*TW+i);
  }
 };
 thread g[7];for(int k=1;k<8;k++)g[k-1]=thread(pass,k);pass(0);for(auto &a:g)a.join();
}
inline C lookup(F x,F y){
 x=clamp(x*1.5f+72,.001f,TW-1.002f);y=clamp(y*1.5f+11,.001f,TH-1.002f);
 int i=x,j=y;auto q=rays+j*TW+i;
 return mix(mix(q[0],q[1],x-i),mix(q[TW],q[TW+1],x-i),y-j);
}
}
