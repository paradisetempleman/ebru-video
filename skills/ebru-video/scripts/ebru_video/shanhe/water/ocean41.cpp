#include "morning37.h"
namespace optics {
constexpr int W=720,H=420;
struct Surface{float x,y,h,ink;};
struct Ray{float x,y,z,w;
 Ray operator+(Ray b)const{return{x+b.x,y+b.y,z+b.z,w+b.w};}
 Ray operator*(F s)const{return{x*s,y*s,z*s,w*s};}};
struct Track{F x,y,u,v,zoom,si,down,height,px,py;};
static Ray field[H][W];static F flux[H][W],blur[H][W],broad[H][W];
static Track *track;
inline F window(F a,F b,F c,F d,F t){return S(a,b,t)*S(d,c,t);}
inline void add(F x,F y,F m){
 if(x<2||x>W-4||y<2||y>H-4)return;
 int i=int(x),j=int(y);F a=x-i,b=y-j;
 flux[j][i]+=m*(1-a)*(1-b);flux[j][i+1]+=m*a*(1-b);
 flux[j+1][i]+=m*(1-a)*b;flux[j+1][i+1]+=m*a*b;
}
template<class T> inline T bilinear(T a[][W],F x,F y){
 x=clamp(x,.01f,W-1.01f);y=clamp(y,.01f,H-1.01f);
 int i=int(x),j=int(y);F u=x-i,v=y-j;
 return (a[j][i]*(1-u)+a[j][i+1]*u)*(1-v)+(a[j+1][i]*(1-u)+a[j+1][i+1]*u)*v;
}
void prepare(Surface*b,int f){
 F t=f/24.f;
 fill_n(&flux[0][0],W*H,0.f);
 Track tip=track[f];
 F z=tip.zoom;
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  const Surface s=b[j*W+i];
  F x=2*i-80,y=2*j-60;
  F env=fbm(.009f*x+.11f*t,.015f*y-.038f*t,3);
  F u=noise(.018f*x-.027f*y+.16f*t,.043f*y-.33f*t);
  F v=noise(.045f*x+.016f*y-.17f*t,.077f*y+.21f*t+.24f*env);
  F free=1-.62f*sat(s.ink);
  F nx=.81f*s.x+.008f*v*free+.003f*env;
  F ny=.79f*s.y+.012f*u*free-.005f*env;
  // A small translating capillary bowl. Older footprints respond to
  // the measured path; only submerged needle positions emit a wake.
  if(t>2.58f&&t<27.4f && abs(x-tip.px)<405 && abs(y-tip.py)<425){
   for(int d=0;d<16;d+=2){
    auto a=track[f-d];
    if(a.down<.09f)continue;
    V delta{x-a.px,y-a.py};
    F l=delta.length();
    F R=2.32f+2.34f*d+.03f*l*env;
    if(l>R+28)continue;
    F radial=(l-R)/(2.9f+.42f*d);
    F atten=expf(-d*.17f)*S(.07f,.83f,a.down);
    F h=(G(radial)-.51f*G(radial-1.86f))*atten*.093f/(l+.8f);
    nx+=h*delta.x;ny+=h*delta.y;
   }
  }
  F depth=(58+19.6f*env+10.6f*u);
  F eta=.752f, cosi=(.88f+.27f*nx-.17f*ny)/sqrtf(1+nx*nx+ny*ny);
  F bend=sqrtf(1-eta*eta*(1-cosi*cosi))-eta*cosi;
  // Finite aperture projected to a submerged receiver at a second depth.
  F dx=(.304f*nx+.041f*bend)*depth,dy=(.354f*ny-.067f*bend)*depth;
  add(i+dx,j+dy,.51f);add(i+1.46f*dx,j+1.37f*dy,.31f);
  add(i+.68f*dx,j+.66f*dy,.18f);
  field[j][i]={nx,ny,s.h,s.ink};
 }
 // Two receiver widths keep bright folds while avoiding a sharp caustic lattice.
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  F a=0;
  for(int u=-2;u<=2;u++)a+=flux[j][clamp(i+u,0,W-1)]*(u==0?6:abs(u)==1?4:1);
  blur[j][i]=a/16;
 }
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  F a=0;
  for(int u=-2;u<=2;u++)a+=blur[clamp(j+u,0,H-1)][i]*(u==0?6:abs(u)==1?4:1);
  flux[j][i]=a/16;
 }
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  F s=0;for(int k=-5;k<=5;k++)s+=flux[j][clamp(i+k,0,W-1)];
  blur[j][i]=s/11;
 }
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  F s=0;for(int k=-5;k<=5;k++)s+=blur[clamp(j+k,0,H-1)][i];
  broad[j][i]=s/11;
 }
}
struct RGB{U r,g,b;};
inline C raw(RGB b){return {F(b.r),F(b.g),F(b.b)};}
inline F lum(C c){return .225f*c.r+.689f*c.g+.086f*c.b;}
inline C tap(RGB*img,F x,F y){
 x=clamp(x,.01f,1918.99f);y=clamp(y,.01f,1078.99f);int i=x,j=y;
 RGB *p=img+1920*j+i;F a=x-i,b=y-j;
 return mix(mix(raw(p[0]),raw(p[1]),a),mix(raw(p[1920]),raw(p[1921]),a),b);
}
static Ray* sea;
inline Ray swell(F x,F y){
 F a=x*.5f+2817,b=y*.5f+2033;
 int i=floorf(a),j=floorf(b);a-=i;b-=j;
 int x0=i%640,x1=(i+1)%640,y0=(j%640)*640,y1=((j+1)%640)*640;
 return (sea[y0+x0]*(1-a)+sea[y0+x1]*a)*(1-b)+(sea[y1+x0]*(1-a)+sea[y1+x1]*a)*b;
}
// The same shoulder and selective dye transform is used in both cameras.
inline F clip(F x){
 if(x<27.f)return 5.7f+21.3f*expf((x-27.f)/21.3f);
 return x>209.f?209.f+45.7f*(1-expf(-(x-209.f)/45.7f)):x;
}
inline RGB record(C c,F grit){
 F l=lum(c);
 F sea=S(11,62,c.b-c.r)*S(-36,0,c.g-c.b)*S(241,148,l);
 F cobalt=S(12,49,c.b-c.g)*S(24,82,c.b-c.r);
 F red=S(31,99,c.r-c.g)*S(15,72,c.r-c.b);
 F gold=S(36,102,c.r-c.b)*S(76,170,c.g)*(1-.67f*red);
 F hi=S(129,240,l),lo=S(104,18,l);
 c=mix(C{l,l,l},c,.958f-.119f*sea-.063f*gold+.083f*cobalt);
 c=c+C{1.8f,3.6f,5.3f}*lo+C{6.9f,2.75f,-3.4f}*hi;
 c=c+C{-1.5f,2.6f,-2.6f}*sea+C{.4f,-2.8f,1.5f}*cobalt;
 // Separate cinnabar from the copper and gold returns.
 c=c+C{-3,-12,1}*red+C{.8f,.6f,8.5f}*gold;
 c=c*(1.06f-.034f*lo)+C{-6.2f,-6.6f,-6.7f};
 c=c+C{1,1,1}*(grit*.42f);
 return {U(clip(c.r)+.5f),U(clip(c.g)+.5f),U(clip(c.b)+.5f)};
}
inline C opening(C c,F x,F y,F t,Ray ocean){
 // Directional attenuation through the water column, with increasing
 // penumbra as the projected crest moves away from its receiver.
 F l=lum(c),rx=x-498+139*ocean.y+.28f*y;
 F upper=S(559,62,y);
 F a=rx/(785+y*.86f);
 F mask=G(a/.48f)*S(21,162,l);
 F trans=fbm(a*8.9f+1.88f*ocean.y+t*.14f, .0025f*y+.11f*t,4);
 F nearLight=G((rx-28)/291)*G((y-111)/355);
 F wave=sat(.53f+ocean.z*2.14f+.53f*trans);
 F rays=mask*(.28f+.72f*upper)*wave;
 F pearl=G((ocean.z-.041f)/.023f)*G((ocean.y+.006f)/.064f);
 F deep=S(47,675,y)*S(174,43,l);
 c=c+C{37,50,43}*(rays-.21f*mask)+C{14,18,12}*(nearLight*pearl)+C{-7,-8,4}*deep;
 F chroma=S(12,69,c.b-c.r);
 // The attenuated cyan returns from the volume, the source is neutral.
 F shallows=S(45,187,l)*S(246,125,l);
 F column=G((a+.06f*trans)/.39f)*shallows;
 F lower=S(141,517,y);
 c=c+C{9,19,21}*(column*(.58f+.48f*wave))+C{-5,-6,0}*(lower*(1-column));
 return c+C{-2,4,7}*(chroma*(.52f+.48f*upper));
}
static void expose(RGB*in,RGB*out,int f){
 Track a=track[f]; F t=f/24.f;
 F on=window(3.03f,6.19f,27.72f,32.23f,t);
 F words=window(17.43f,19.43f,26.42f,29.33f,t);
 F lamp=window(11.91f,13.76f,16.57f,18.74f,t);
 F peaks=window(4.3f,6.4f,11.26f,12.93f,t);
 F cinnabar=window(26.25f,27.6f,29.55f,31.12f,t);
 F m=.286f+.089f*sinf(.84f*t);
 F rise=S(1.05f,2.67f,t);
 auto job=[&](int k){
 for(int j=k;j<1080;j+=8)for(int i=0;i<1920;i++){
  F x=(i+.5f)/1.5f,y=(j+.5f)/1.5f;
  F dither=rnd(i,j);
  C orig=raw(in[j*1920+i]);
  if(t<4.89f){
    Ray w=swell(x*.61f+93,y*.88f+611);
    C c=opening(orig,x,y,t,w);
    // The first transmitted glints are warm, with red extinguished rapidly at depth.
    F shaft=G((x-435+.32f*y+37*w.y)/(145+.32f*y));
    F depth=S(28,684,y);
    F slit=fbm((x+.36f*y)/(78+.081f*y)+.31f*t,.21f*t+.00086f*y,4);
    F haze=S(18,167,lum(c))*S(232,138,lum(c));
    F direct=shaft*sat(.64f+slit)*haze;
    c=c+C{55,33,11}*(direct*(1-depth)*1.03f)+C{3,6,4}*(depth*haze);
    F warm=G((x-469+.29f*y)/378)*S(78,209,lum(c))*S(436,72,y);
    c=c+C{26,7,-5}*(warm*(.92f+.19f*slit));
    F trapped=G((y-115-.082f*x)/147)*G((x-442)/535);
    c=mix(c,C{7,48,67},.058f*S(141,28,lum(c))*depth);
    c=c+C{1,.9f,.67f}*(trapped*warm*(6*slit+5*w.x));

    F top=S(30,189,lum(orig))*G((y-282)/246);
    F glint=G((w.y+.034f)/.021f)*G((w.z-.026f)/.026f);
    c=c+C{27,24,12}*(rise*top*glint);
    orig=mix(orig,c,S(4.89f,2.54f,t));
  }
  if(on<.0001f){out[j*1920+i]=record(orig,dither);continue;}
  F X=a.u+(x-640)/a.zoom,Y=a.v+(y-360)/(a.zoom*a.si);
  F ax=x-a.x,ay=y-a.y,dist=hypotf(ax,ay);
  F radius=1.15f+10.4f*(1-expf(-max(ax,0.f)/162));
  F metal=S(-1.2f,1.2f,ax)*S(radius+1.9f,radius-.06f,abs(ay+m*ax))*S(27.46f,27.23f,t);
  F ix=X*.5f+40,iy=Y*.5f+30;
  Ray s=bilinear(field,ix,iy);
  F gate=S(5,30,min(min(ix,W-ix),min(iy,H-iy)));
  F u=(x-640)/640,v=(y-360)/360;
  F l=lum(orig),warm=S(13,76,orig.r-orig.b),cool=S(25,94,orig.b-orig.r);
  F ink=S(116,46,l)*S(102,16,abs(orig.b-orig.r));
  F red=warm*S(26,93,orig.r-orig.g),gilt=warm*S(85,155,orig.g);
  F oil=sat(.65f*s.w+.84f*ink+.83f*red+.74f*gilt+.54f*cool);
  F clear=S(86,157,l)*S(89,37,abs(orig.b-orig.r))*S(96,29,abs(orig.g-orig.r));
  F contact=G(dist/65)*a.down;
  F free=S(4,22,dist)*(1-metal);
  Ray sw=swell(X+1.7f*s.z,Y+.47f*s.z);
  F body=.489f+.49f*(1-oil);
  F nx=s.x+sw.y*body,ny=s.y+sw.z*body;
  F wind=noise(.011f*X-.047f*t,.019f*Y+.016f*t);
  F chop=sw.w+.0062f*noise(X*.091f+Y*.011f+.31f*t,Y*.42f-.72f*t);
  F relief=s.z+.76f*sw.x;
  F parallax=(.67f+.48f*clear)*(1-.34f*oil)*on*free;
  // Read subsurface colour on one ray and surface pigment on the shorter one.
  F bX=parallax*a.zoom*(.47f*relief+2.7f*nx);
  F bY=parallax*a.zoom*(.61f*relief+3.2f*ny);
  C sample=tap(in,i+bX,j+bY);
  C paint=mix(orig,sample,sat(.73f+.21f*clear));
  C bottom=tap(in,i+1.92f*bX-.54f*sw.x,j+2.18f*bY+.27f*sw.x);
  F depthMask=clear*free*(1-oil)*S(39,9,abs(l-lum(bottom)));
  paint=mix(paint,bottom,.36f*depthMask);
  // No hard floor. Three samples along the refracted sightline model
  // differently attenuated light in suspension. Deeper red is absorbed first.
  F du=nx*27.f-6.3f+.9f*sw.x,dv=ny*39.f+4.7f-.7f*sw.x;
  F distant=fbm(.0047f*(X+du*2)-.035f*t,.0046f*(Y+dv*2)+.017f*t,4);
  F volume=noise(.013f*(X+du*3)-.026f*t,.0091f*(Y+dv*2)+.08f*t+.54f*distant);
  F transmitted=.44f*bilinear(broad,ix+du*.57f,iy+dv*.61f)+.32f*bilinear(broad,ix+du,iy+dv)+.24f*bilinear(broad,ix+du*1.86f,iy+dv*1.73f);
  F caustic=gate*clamp(.64f*(transmitted-1)+.36f*(bilinear(flux,ix+du*.36f,iy+dv*.4f)-1),-.38f,.52f);
  F channel=0;
  for(int r=1;r<=5;r++){
   F d=r*.54f;
   F near=bilinear(broad,ix+d*du+.43f*r*r,iy+dv*d-r*1.45f);
   channel+=(near-1.f)*(.24f-.024f*r);
  }
  F shade=G((u-.023f)/.71f)*G((v+.08f)/.96f);
  F pool=G((X-932-.2f*(Y-330))/276)*G((Y-359)/386);
  F mid=words*.55f*shade+.4f*lamp*G(u/.75f)+.42f*cinnabar*shade;
  F dim=clamp(.93f+.408f*v+.118f*u+.208f*distant+.14f*volume-.314f*shade-.29f*mid+.018f*sw.x+.052f*wind,.12f,1.73f);
  C through{expf(-1.88f*dim),expf(-.82f*dim),expf(-.64f*dim)};
  C water=C{5,31,45}+C{140*through.r,147*through.g,128*through.b};
  F arc=S(5.4f,11.2f,t)-S(11.3f,16.f,t);
  F solarX=-.382f+.31f*arc+.065f*words+.32f*S(21.4f,30.f,t)+.076f*distant;
  F paperlight=G((X-934-.15f*Y+124)/280)*G((Y-301)/269)*words;
  F zenith=S(3.3f,30.6f,t);
  F key=G((u+.26f*v-solarX)/.81f);
  F grazing=ny-.21f*nx+.082f*v-.015f+chop*.82f;
  F elevation=S(-.13f,.061f,-grazing);
  F cloud=fbm(.008f*(X+241*nx)+.018f*t,.014f*(Y+186*ny)+.09f*t,3);
  F reflection=sat(.208f*elevation+.071f*cloud+.093f*key+.146f*mid-.095f*v+.046f*paperlight);
  C sky=mix({101,155,169},{245,222,185},sat(.65f*key+.28f*mid+.21f*cloud+.147f*zenith));
  water=mix(water,sky,reflection);
  F surface=.73f*(l-183)+3.21f*relief+10*wind+3.7f*volume;
  F open=S(.05f,.84f,dim)*(.7f+.3f*gate);
  F causticRay=gate*clamp((transmitted-1)*1.15f+.67f*channel,-.28f,.44f);
  water=water+C{-11,-4,4}*(open*(1-reflection))+C{17,29,25}*(causticRay*open);
  water=water+C{9,15,12}*(S(.59f,.14f,dim)*S(237,159,l));
  water=water+C{.74f,.92f,1.f}*surface+C{63,82,77}*(caustic*(.51f+.31f*key+.43f*contact)+gate*channel*.28f);
  F warmth=G((X+Y*.24f-920)/176)*G((Y-361)/152)*lamp;
  water=water+C{65,13,-3}*(warmth*(.6f+.135f*sw.x));
  // A distant patch of sky returns only along facets facing the source.
  // Weight the reflection by tilt and varying local roughness.
  F offset=.000265f*(X+.36f*Y-447.f)-.011f*t;
  offset+=.00031f*min(725.f,a.u-187.f);
  F h=nx+.087f*(u-solarX)-.006f+.027f*cloud;
  F p=ny+.043f*v+.024f+chop;
  F zone=G((u-solarX+.17f*v+.24f*distant)/.53f)*G((v+.49f)/1.04f);
  F scatter=G(h/.104f)*G(p/.12f)*zone;
  F facet=G(h/.032f)*G(p/.033f);
  F spark=G((h+.7f*chop)/.015f)*G((p-.013f)/.014f);
  F reflectionPhase=.74f+.21f*S(4.8f,11.7f,t)-.12f*words;
  F sun=zone*(.19f*scatter+.34f*facet+.95f*spark)*reflectionPhase;
  F rim=G((grazing+.024f)/.017f)*G((nx+.082f*u)/.12f);
  F refl=sat(.046f*rim+.073f*scatter+.106f*elevation*(.41f+.45f*cloud));
  water=mix(water,C{207,227,223},refl);
  water=water+C{119,83,39}*sun;
  F base=sat(clear*.94f+.08f*(1-oil));
  F soft=G((v+.1f)/.84f);
  F silkSky=G((grazing-.011f)/.024f)*G((nx+.016f)/.058f);
  F wash=G((u+.08f-.34f*volume)/.54f)*G((v+.28f)/.73f);
  F warmReflect=wash*(.18f+.31f*cloud+.72f*silkSky)*(.42f+.41f*words);
  water=mix(water,C{242,221,183},sat(.103f*wash+.086f*warmReflect+.018f*lamp+.026f*soft+.022f*zenith));
  water=water+C{62,42,17}*(warmReflect*.48f);
  water=mix(water,C{146,187,183},.089f*peaks);
  // Small highlights ride the long swells; no evenly spaced caustic rings.
  F skyclip=G((p+.46f*chop+.018f*volume)/.008f)*G((h-.041f*wind)/.019f);
  water=water+C{64,54,34}*(skyclip*zone);

  C color=mix(paint,water,base);
  // Light follows the gradient on the lip of the actual ink film.
  if(i>1&&j>1&&i<1918&&j<1078){
   RGB *cell=in+j*1920+i;
   F ex=(lum(raw(cell[1]))-lum(raw(cell[-1])))/112;
   F ey=(lum(raw(cell[1920]))-lum(raw(cell[-1920])))/112;
   F lip=clamp(.71f*ey-.34f*ex,-.9f,.9f);
   F g=hypotf(ex,ey);
   F gleam=G((grazing+.12f*lip)/.026f)*S(.06f,.44f,g);
   // Follow several scales of thickness at a colour boundary. Specular
   // lobes point towards the same source as the reflecting bare water.
   F scale=clamp(a.zoom,1.f,3.5f);
   C fore=tap(in,i+bX-.66f*scale,j+bY+scale);
   C back=tap(in,i+bX+.66f*scale,j+bY-scale);
   F slope=clamp((lum(fore)-lum(back))/133.f,-1.f,1.f);
   F contrast=(paint.b-paint.r)-.5f*(fore.b-fore.r+back.b-back.r);
   F film=sat((ink*words+red+gilt+cool*peaks+.36f*s.w)*free);
   F grain=S(.04f,.42f,abs(slope)+g+.004f*abs(contrast));
   F shoulder=G((p+.091f*slope-.038f*ex)/.029f)*G((h-.038f*lip)/.082f);
   F crest=G((p-.066f*slope+.021f*ey+.3f*chop)/.014f)*G((h-.014f)/.049f);
   F thin=S(74,184,l)*S(232,193,l)*S(.12f,.55f,g+abs(slope));
   color=mix(color,water,.084f*film*thin);
   color=color+C{1,.91f,.74f}*(film*grain*(26*shoulder+41*crest-7.2f+5.7f*slope));
   color=color+C{-.17f,-.04f,.16f}*(film*clamp(contrast,-34.f,34.f));
   color=color+C{18,16,10}*(lip*oil)+C{31,31,26}*(gleam*oil);
  }
  // Mica follows the liquid coordinate and the mineral crest. A shift in
  // facet orientation changes the glint without changing the albedo.
  F rough=fbm((X+s.z)*.63f,(Y+.3f*s.z)*.51f,3);
  F hew=noise(.138f*X+.74f*s.z+.37f*rough,.43f*Y-.12f*X+.71f*wind);
  F mica=G((ny-.11f*nx+.011f*rough-.009f*hew-.033f)/.014f);
  F trough=S(-.18f,.33f,hew-.31f*rough);
  F stone=sat(cool*peaks*(1-metal));
  color=color+C{12,16,15}*(stone*(.51f*rough+.45f*hew+.37f*mica));
  color=color+C{37,29,15}*(gilt*(.49f*hew+.78f*mica-.24f*trough));
  F stroke=ink*words;
  F warmInk=S(-.62f,.47f,wind+.53f*volume);
  color=color+mix(C{0,6,12},C{13,7,1},warmInk)*(stroke*(.54f+.39f*rough));
  color=color+C{14,-2,-5}*(red*sat(.41f+.87f*hew+.34f*s.z));
  F band=G((ny+.63f*nx-.028f+.39f*chop)/.019f);
  F mantle=G((grazing+.04f)/.046f)*G((nx+.04f)/.086f);
  F wet=oil*(.173f*sun+.091f*band+.079f*mantle+.014f*elevation)*(1-.53f*red)*(1-.27f*ink);
  C env=mix({159,214,220},{247,221,158},sat(gilt+.57f*key));
  color=mix(color,env,wet);
  color=color+C{12,9,4}*gilt+C{-11,-6,5}*cool;
  F dwell=a.down*G(dist/47.f);
  F angle=(ax*.46f-ay*.87f)/(dist+1);
  F bulge=G((dist-8.3f-1.49f*wind)/2.68f);
  F wake=G((grazing-.075f)/.025f)-.48f*G((grazing+.081f)/.034f);
  color=color+C{91,94,80}*(dwell*(.63f*angle*bulge+.67f*wake));
  F shine=G((ax+1.8f)/3.56f)*G((ay+1.5f)/2.21f)*a.down;
  C z=mix(orig,color,on*(1-metal))+C{71,67,45}*(shine*on);
  out[j*1920+i]=record(z,dither);
 }};
 thread workers[7];for(int i=0;i<7;i++)workers[i]=thread(job,i);job(7);for(auto&th:workers)th.join();
}
}
extern "C" void lens39(optics::RGB*i,optics::RGB*o,float*b,float*path,float*w,int f){
 optics::sea=(optics::Ray*)w;optics::track=(optics::Track*)path;
 if(f>=61&&f<=755)optics::prepare((optics::Surface*)b,f);
 optics::expose(i,o,f);
}
extern "C" void grade39(optics::RGB*b,int count){
 for(int i=0;i<count;i++)b[i]=optics::record(optics::raw(b[i]),rnd(i%1920,i/1920));
}
