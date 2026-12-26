// Source radiance is attenuated before scattering. The same obscured sun
// illuminates the lake, the haze, and the lens. No circular halo mask.
constexpr int TW=2064,TH=326;
static C rays[TW*TH];
static F beam[TW*TH],blurx[TW*TH],glare[TW*TH];
static F sx;
inline void opticalDepth(F x,F y,F a,F& solar,F& radius,F& cloud){
 F d=x-sx;
 F dx=.17f*noise(d*.066f+.027f*a,y*.67f-a*.79f);
 F dy=y-center;
 F l=dy*(1.025f+.031f*S(90,156,y));
 radius=hypotf(d,l)+dx;
 F u=x-11.3f*a;
 F slow=fbm(.014f*u+.16f*noise(.03f*u,y*.067f),.081f*y-.037f*a,4);
 F filament=fbm(.051f*u,.32f*y+.94f*slow,3);
 F line=y-124.f+5.9f*noise(.014f*u,7)+3.8f*slow-.065f*(d-4*a);
 F veil=G((u-675.f)/39)*sat(.33f+.92f*slow+.32f*filament);
 F bank=G((line+3.4f*filament)/5.1f)*.93f+.43f*G((line-5.7f+1.63f*filament)/1.72f);
 cloud=1.09f*streamer(x,y,a)+.46f*cirrus(x,y,a)+.62f*bank*veil+highfog(x,y,a)*.74f;
 F limb=1-.36f*(1-sqrtf(sat(1-sq(radius/R))));
 F opacity=.18f+.0053f*(y-94)+.065f*slow+.037f*filament;
 F surface=S(-1.7f,1.59f,crest(x)-y);
 F fraction=S(R+1.65f,R-1.49f,radius);
 solar=fraction*surface*limb*expf(-cloud-opacity);
}
// Integrate the direct radiance into a multi-scale point spread function.
// The broad lobe is the humid atmosphere; the narrow one is optical glare.
static void diffuse(int reach,F sigma,F strength){
 F kernel[201],sum=0;int start=int(sx*1.5f+72);
 for(int i=-reach;i<=reach;i++){F v=G(i/(1.4142136f*sigma));kernel[i+reach]=v;sum+=v;}
 for(int i=0;i<=2*reach;i++)kernel[i]/=sum;
 for(int j=0;j<TH;j++){
  auto b=j*TW;
  for(int i=start-55-reach;i<start+56+reach;i++){
   F v=0;
   for(int k=-reach;k<=reach;k++)v+=kernel[k+reach]*beam[b+i+k];
   blurx[b+i]=v;
  }
 }
 for(int j=0;j<TH;j++){
  for(int k=max(-reach,-j);k<=min(reach,TH-1-j);k++){
   F w=kernel[k+reach]*strength;
   for(int i=start-55-reach;i<start+56+reach;i++)glare[j*TW+i]+=blurx[(j+k)*TW+i]*w;
  }
 }
}
inline void illuminate(F t){
 F a=t-33.625f;
 center=151.f-37.7f*sat((t-31.45f)/7.97f);
 sx=dawn::X-3.32f+.97f*a;
 fill_n(beam,TW*TH,0.f);fill_n(glare,TW*TH,0.f);
 F flux=0;
 for(int j=0;j<TH;j++)for(int i=1040;i<1220;i++){
  F x=(i-72)/1.5f,y=(j-11)/1.5f;
  if(abs(y-center)>R+3 || abs(x-sx)>R+3)continue;
  F r,cloud,radiance;
  opticalDepth(x,y,a,radiance,r,cloud);
  beam[j*TW+i]=radiance;flux+=radiance;
 }
 irradiance=sat(flux/(3.14159f*R*R*2.25f*.60f));
 diffuse(7,2.7f,.18f);diffuse(24,10.f,.26f);diffuse(66,28.f,.39f);diffuse(98,47.f,.32f);
}
