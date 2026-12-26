#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
using namespace std;
using F=float;using B=uint8_t;
constexpr F PI=3.14159265f;
inline F sat(F x){return min(1.f,max(x,0.f));}
inline F ss(F a,F b,F x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline F sq(F x){return x*x;}
inline F gauss(F x){return expf(-x*x);}
inline F len(F x,F y){return sqrtf(x*x+y*y);}
struct RGB{F r,g,b;
 RGB operator+(RGB q)const{return {r+q.r,g+q.g,b+q.b};}
 RGB operator*(F k)const{return {r*k,g*k,b*k};}};
inline RGB mix(RGB a,RGB b,F u){return a*(1-u)+b*u;}
inline F salt(uint32_t u){
 u^=u>>16;u*=0x7feb352du;u^=u>>15;u*=0x846ca68bu;u^=u>>16;return (u&0xffffff)/16777216.f;
}
static F*tex;
inline F noise(F x,F y){
 x+=8192;y+=8192;int i=x,j=y;
 F u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 auto k=[](int a,int b){return tex[(b&511)*512+(a&511)];};
 return (k(i,j)*(1-u)+k(i+1,j)*u)*(1-v)+(k(i,j+1)*(1-u)+k(i+1,j+1)*u)*v;
}
inline F water(F x,F y,F t){
 F a=.54f*noise(x*.010f+1.1f*t,y*.014f+.7f*t);
 F b=.24f*noise(x*.024f-.6f*t,a+y*.033f-.75f*t);
 F c=.10f*noise(x*.061f+1.4f*t,y*.09f+.65f*t);
 F d=.043f*noise(x*.135f-t,y*.193f-.5f*t);
 return a+b+c+d;
}
constexpr RGB wht{255,249,223},sun{255,207,119},aqua{52,194,189},navy{3,26,52};
#include "facet.h"
#include "flux24.h"
#include "scattering.inc"
struct Camera{
 F t,scale,cy,cx,tilt,roll,lift,dist,tc;
};
Camera camera(F t){
 F lift=ss(1.04,2.06,t),p=ss(.05,1.65,t);
 // Camera advances below the transparent surface, passes through it, then turns down.
 return {t,1.77f-.38f*p+.83f*lift,237-176*p+268*lift,602+70*p, .40f+.13f*ss(.2,1.07,t)-.57f*lift,-.068f+.116f*p-.048f*lift,lift,1320-480*lift,t*.82f};
}
constexpr int tw=1920,th=1080;
static F mass[th][tw],light[th][tw],foam[th][tw];
// Project density and source radiance to depth bins in the moving
// camera. Clouds in front attenuate rear layers before the eye sees them.
struct Band23{F qty,light;};
static Band23 bins[4][th][tw];
extern "C" void* strata23(){return &bins[0][0][0];}
#include "opticaldepth.h"
#include "crossing27.h"
static F lastCloud=-10;
void pigment(Camera c){
 if(abs(c.t-lastCloud)<.00001f)return;
 lastCloud=c.t;
 sunlight::begin();
 crossing::reset();
 fill_n(&bins[0][0][0],4*th*tw,Band23{});
 fill_n(&mass[0][0],th*tw,0.f);fill_n(&light[0][0],th*tw,0.f);
 fill_n(&foam[0][0],th*tw,0.f);
 F t=c.t+.236f;
 F launch=ss(0,.24,t),drop=225*(1-expf(-2.05f*t))+42*t;
 F size=42+170*ss(.035,1.07,t),turn=5.4f*(1-expf(-1.67f*t));
 F sn=c.tilt,co=sqrtf(1-sn*sn);
 // A continuous source of suspended dye rolls round the core of an expanding vortex ring.
 for(int i=0;i<1140000;i++){
  F h=salt(i*319+26),phase=salt(i*9751+7)*2*PI,core=salt(i*4567+695);
  F q=salt(7715*i+96);
  F u=cosf(phase),v=sinf(phase);
  F age=t*(1-.81f*sq(h)),theta=phase+.19f*age+.07f*sin(phase*5+age*3);
  F rough=sin(phase*7+age*3)+.52f*cos(phase*13-2*age)+.25f*sinf(phase*27+3*t);
  F w=.45f*sinf(phase*5+1.86f*age)+.29f*sinf(phase*11+age*2.3f)+.15f*cosf(phase*23-2.7f*age);
  F spread=ss(0,.68,t);
  F turnLocal=turn*(1+.135f*w)+.4f*rough*spread;
  F D=(.067f+.43f*spread)*(1+.22f*rough);
  F R=size*(.737f+.103f*w);
  F angle=turnLocal-(.09f+1.88f*turnLocal)*powf(h,1.4f);
  F torus=R*D*(.21f+.92f*sq(core)+.12f*q);
  F s=ss(.91,.22,h);
  F r=(R+torus*cosf(angle))*s+(1-s)*(24+.34f*R*(1-h));
  F z=drop*(.75f+.12f*w)+1.36f*torus*sinf(angle)+17*rough*spread;
  if(i%6==0){
   // Curved translucent curtains and thin secondary vortices under the leading roll.
   r*=.51f+.35f*core;
   z+=drop*(.19f+.31f*core)*spread;
   z+=sin(phase*9+core*18)*spread*15;
  }
  z*=1-.98f*powf(h,3.2f);
  r+=((q+salt(i*955+7)-1)*(.1f+.9f*sq(core))*.124f*R+5.7f*rough)*(.34f+.66f*spread);
  r*=.73f+.27f*launch;
  F X=r*cosf(theta),Y=r*sinf(theta);
  F E=ss(.05,.8,t);
  for(int j=0;j<3;j++){
   F freq=(j==0?.018f:j==1?.042f:.09f);
   F gain=E*(j==0?14.1f:j==1?4.73f:1.64f);
   // Rotate the turbulence basis per scale. No common x/z lattice.
   F a=(j==0?.798f:j==1?-.421f:.31f),b=(j==0?.603f:j==1?.907f:-.951f);
   F U=(a*X+b*z+.38f*Y)*freq+23-.77f*t;
   F V=(-b*X+a*z-.49f*Y)*freq-12+.84f*t;
   F dx=.74f*noise(U,V)+.43f*noise(.81f*U-.56f*V,.56f*U+.81f*V);
   F dz=.71f*noise(.57f*U+.82f*V,.82f*U-.57f*V)+.39f*noise(U-.43f*t,V+87);
   X+=gain*dx;z+=gain*dz;
  }
  X+=(29*sinf(z*.013f+t*2)-17)*E;
  // Surface tension folds a narrow translucent lip downwind of
  // the denser centre. A sparse outer layer remains in filament bundles.
  F lace=ss(.55f,.95f,core)*spread;
  X+=lace*(9.8f*sinf(phase*4.f+age*2.2f)+5.1f*rough);
  Y+=lace*(13.2f*cosf(phase*3.f-age*1.46f));
  F zcam=Y*co+z*sn;
  F zoom=c.scale*c.dist/(c.dist+zcam);
  F x=c.cx+(X+.02f*Y)*zoom;
  F y=c.cy+(z*co-Y*sn)*zoom+(x-c.cx)*c.roll;

  F key=incident(604+X,232+Y,max(z,0.f),t);
  F rad=gauss((X+54)/173)*gauss(Y/243);
  F bright=sat(.385f-.236f*u-.138f*v+.152f*w+.169f*cosf(angle)+.163f*core+
    .42f*key-.061f*rad-.132f*ss(134,310,z)+.059f*gauss((X+.44f*z+39)/86));
  F energy=flux::light(604+X,232+Y,z);
  bright=sat(bright+.164f*energy*(.45f+.55f*key));
  F amount=.045f*sq(R/105)*(.32f+.8f*s+.11f*q)*(i%5==0?.56f:1.f);
  F nd=clamp(1.39f+(zcam-.27f*drop)*.0098f,.001f,2.9999f);
  F sx=X-.302f*z,sy=Y-.172f*z;
  sunlight::add(sx,sy,z,amount);
  if(c.t>=1.29f)crossing::feed(X,Y,z,amount);
  if(x>1&&y>1&&x<1278&&y<718)
   sunlight::suspend.push_back({x,y,bright,amount,nd,ss(.69f,1.f,core),sx,sy,z});
 }
 sunlight::integrate();
 if(c.t>=1.29f)crossing::integrate();
 for(auto &p:sunlight::suspend){
  F attenuation=sunlight::through(p);
  F x=p.x*1.5f,y=p.y*1.5f,amount=p.amount*2.25f,nd=p.nd;
  int ix=floorf(x),iy=floorf(y);
  F bright=sat(p.bright*(.68f+.43f*attenuation)+.113f*attenuation-.047f);
  int layer=int(nd);F upper=nd-layer;
  auto splat=[&](int a,int b,F wt){
   auto& lo=bins[layer][b][a];auto& hi=bins[layer+1][b][a];
   lo.qty+=wt*(1-upper);lo.light+=wt*(1-upper)*bright;
   hi.qty+=wt*upper;hi.light+=wt*upper*bright;
   mass[b][a]+=wt;light[b][a]+=wt*bright;foam[b][a]+=wt*p.shell;
  };
  F fx=x-ix,fy=y-iy;
  splat(ix,iy,amount*(1-fx)*(1-fy));splat(ix+1,iy,amount*fx*(1-fy));splat(ix,iy+1,amount*fy*(1-fx));splat(ix+1,iy+1,amount*fx*fy);
 }
}
inline RGB under(F x,F y,Camera c){
 F t=c.t,X=x-c.cx,Y=y-c.cy-c.roll*X;
 F rot=.1f*t;
 F r=len(X,Y/(.33f+.09f*c.tilt));
 F jet=ss(-.24f,.025f,t)*expf(-1.35f*t);
 F pulse=jet*cosf(.037f*r-16*t)*gauss((r-239*t-108)/191);
 F sy=Y+17*pulse;
 Normal skin=facet(x+12*pulse,232+sy*2.34f+17*pulse);
 F wave=skin.sy*2.4f+skin.sx*.66f+.059f*skin.h+.13f*water(x,sy*2.1f,t);
 F n=1.67f*skin.sx+.49f*water(x+39*wave,sy*2.61f+11*wave,t+.11f);
 F eye=ss(169,-94,sy+43*n+15*wave);
 F sunX=353+192*ss(0,1.44,t);
 F sunY=c.cy-129;
 F dx=x-sunX,dy=y-sunY;
 F cloud=.64f*noise(.0023f*x+.0016f*sy+.21f*t,3+sy*.0025f-x*.0014f);
 // Integrate radiance along the underwater ray. Each depth sees a
 // different part of the surface, and the water absorbs warm wavelengths.
 F depth=max(0.f,sy+94.f);
 // Broad source, seen through a finite aperture. With depth the
 // short-wave shadows lose contrast. No equally spaced light shafts.
 F entry=x-.319f*depth+57*c.lift+16*cloud;
 F spread=depth*.13f;
 F rays=0;
 for(int j=0;j<7;j++){
  constexpr F sx[]={-.83f,.44f,.56f,-.24f,.06f,-.68f,.22f};
  constexpr F sy2[]={.16f,-.32f,.55f,-.77f,.08f,.59f,.87f};
  F h=ss(-1,1,sy2[j]);
  F u=entry+sx[j]*(spread+58)+depth*.208f;
  F v=215+sy*.267f+sy2[j]*(spread+123)+.11f*dx;
  rays+=incident(u,v,depth*(.53f+.3f*h),t);
 }
 F shaft=gauss((entry-383-.052f*depth)/351)*expf(-depth*.00132f);
 F feather=noise(.003f*entry+.0016f*depth+.08f*t,.0025f*depth-.0018f*entry);
 F opening=.86f+.078f*feather+.069f*cloud;
 F f=.079f+.074f*expf(-depth*.005f);
 rays=rays*(f/7.f)+(1-f)*(.58f*shaft*opening+.08f*gauss((entry-276)/623)*expf(-depth*.00223f));
 F gateBelow=ss(-93,83,sy);
 F haze=gauss((dx-.26f*depth)/479)*expf(-depth/517);
 F openWater=ss(650,-88,sy)*(.57f+.35f*haze+.08f*cloud);
 // A broad patch of sky transmitted through the moving surface.
 // Integrate two oblique chords of the patch. Penumbra widens with depth.
 F chord=(entry-311.f-.032f*depth)/(192.f+.19f*depth);
 F keySky=gauss(chord)*expf(-depth*.00181f);
 F cove=gauss((entry-128.f+.06f*depth)/(120+.145f*depth));
 F shelf=gauss((dx-396+.34f*depth)/186)*expf(-depth*.0028f);
 Normal farSide=facet(237+.186f*entry+21*t,95+.052f*sy);
 F refracted=ss(-.32f,.37f,.41f*farSide.sx-.62f*farSide.sy+.088f*cloud);
 F beam=keySky*(.73f+.24f*feather+.21f*refracted)+.43f*cove*expf(-.0027f*depth);
 RGB col=mix(RGB{1,33,58},RGB{2,137,158},openWater);
 col=col+RGB{76,116,108}*(gateBelow*beam*.86f)+RGB{7,54,65}*(gateBelow*shelf*.61f);
 col=col+RGB{99,165,149}*(gateBelow*(.52f*rays+.025f*haze));
 // The highlight is small above the crest. At depth it spreads along
 // the direction of the refracted sun and is modulated by broad facets.
 F chordBlur=152+.23f*depth;
 F rayPath=gauss((entry-316+.09f*depth-26*feather)/chordBlur);
 F bounce=ss(-.42f,.47f,.16f*cloud-.54f*farSide.sy+.43f*farSide.sx+.22f*feather);
 col=col+RGB{101,131,108}*(gateBelow*rayPath*(.123f+.27f*bounce)*expf(-.00162f*depth));
 // A wide angular aperture: high frequencies only focus on suspended
 // matter near the surface, never as a screen on the open water.
 F diffuse=.42f*flux::at(x+91,164+.39f*sy,2)+.35f*flux::at(x+42,305+.28f*sy,2)
           +.23f*flux::at(x+.22f*depth,246+.4f*sy,1);
 F energy=tanhf(2.6f*(diffuse-1));
 col=col+RGB{49,92,82}*(gateBelow*rayPath*.29f*energy*expf(-depth*.0035f));
 F reflection=ss(-.65f,.92f,.96f*wave+.68f*n+.45f*pulse);
 F bright=gauss((dx+wave*113)/434)*gauss((dy+101*n)/196);
 RGB sky=mix(RGB{2,54,82},RGB{74,198,207},reflection);
 F shine=ss(.2f,1.14f,n+wave*.26f+.37f*pulse);
 sky=sky+RGB{165,143,99}*(.35f*bright+.157f*shine);
 F streak=gauss((dy+105*wave+66*n+35*pulse)/44)*gauss((dx+68*n)/370);
 sky=sky+sun*(.36f*streak+.41f*shine*bright);
 F ring=gauss((r-258*t-151+17*n)/8)*jet*(.37f+.27f*wave);
 sky=sky+wht*(ring*(.61f+.42f*n)+.08f*gauss((wave+.59f*n-.45f)/.089f));
 F ax=(x-585)*.00051f, ay=.906f+.00089f*sy;
 F rayZ=1/sqrtf(1+ax*ax+ay*ay);
 F eyeRay=(1-skin.sx*ax-skin.sy*ay)*rayZ/sqrtf(1+sq(skin.sx)+sq(skin.sy));
 Normal chop=facet(2.9f*x+6*skin.h,232+sy*5.7f-17*wave);
 // Critical-angle transmission averaged over the footprint of a small
 // lens aperture. Nearby slopes exchange sky and internal reflection.
 auto window=[](F incident){
  F ci=sat(incident);
  F k=1-1.333f*1.333f*(1-ci*ci);
  if(k<=0)return 0.f;
  F ct=sqrtf(k);
  F rs=(1.333f*ci-ct)/(1.333f*ci+ct);
  F rp=(ci-1.333f*ct)/(ci+1.333f*ct);
  return (1-.5f*(rs*rs+rp*rp))*ss(0.f,.102f,k);
 };
 F cosine=eyeRay+.031f*chop.sy;
 F transmit=.23f*window(cosine-.021f)+.54f*window(cosine)+.23f*window(cosine+.021f);
 // Refract the camera ray through each facet to sample a broad
 // luminous opening. The reflected lobe takes over at the critical angle.
 F invNormal=1/sqrtf(1+sq(skin.sx)+sq(skin.sy));
 F ct=sqrtf(max(0.f,1-1.333f*1.333f*(1-cosine*cosine)));
 F slopeRay=(1.333f*cosine-ct)*invNormal;
 F airx=1.333f*ax*rayZ+slopeRay*(skin.sx+.034f*chop.sx);
 F airy=1.333f*ay*rayZ+slopeRay*(skin.sy+.041f*chop.sy);
 F airz=1.333f*rayZ-slopeRay;
 F glint=gauss((airx+.115f)/.107f)*gauss((airz-.575f+.19f*airx)/.069f);
 F port=gauss((airx+.15f)/.34f)*gauss((airy-.788f)/.168f);
 F alignment=gauss((dx+49)/436)*gauss((dy+14)/192);
 sky=sky+RGB{144,156,134}*(alignment*(.36f*port+.92f*glint));
 F spot=gauss((dx+500*skin.sx+126*chop.sx)/95)*gauss((dy+490*skin.sy+49*chop.sy)/32);
 sky=sky+RGB{255,238,194}*(.26f*spot+.09f*spot*wave);
 RGB internal=mix(RGB{1,33,55},RGB{32,159,178},sat(.43f+.55f*wave));
 sky=mix(internal,sky,transmit)+RGB{152,204,197}*(.057f*gauss((eyeRay-.658f)/.031f));
 col=mix(col,sky,eye*.96f);
 F lens=gauss((dx+26*n)/78)*gauss((dy+33*wave)/48);
 col=col+sun*(.039f*gauss(dx/234)*gauss(dy/137)+lens*.19f);
 F halo=gauss((r-(103+136*t))/34)*expf(-1.67f*t);
 col=col+RGB{54,174,193}*(.088f*halo);
 F gate=ss(1.04f,2.11f,t);
 F surf=.55f+.4f*wave;
 if(sy<300&&r<700&&t<1.65f){
  F d=r/(103+327*ss(-.23f,1.21f,t));
  F veins=sat(.43f+.39f*wave+.17f*n+.26f*reflection);
  F coverage=ss(1.1f,.49f,d+.16f*n+.05f*wave)*ss(93,-5,sy);
  RGB pigment=mix(RGB{5,39,117},RGB{12,185,219},veins*.78f+.28f*reflection);
  col=mix(col,pigment,.66f*coverage*ss(1.54,.91,t));
  col=col+sun*(gauss((d-.95f+.135f*n)/.019f)*(.34f+.35f*wave)*ss(1.52,.92,t)*ss(70,0,sy));
 }
 return col*(1-.19f*sq((x-640)/677)-.087f*sq((y-322)/399));
}
extern "C" void sky(B*dst,int width,int height,F*map,F t){
 tex=map;flux::trace(t);Camera c=camera(t);
 pigment(c);
 auto part=[&](int k){
 for(int i=k*height/9;i<(k+1)*height/9;i++)for(int j=0;j<width;j++){
  RGB color=under(j*1280.f/width,i*720.f/height,c);
  auto shoulder=[](F v){return v>194?194+61*(1-expf((194-v)/94)):v;};
  color={shoulder(color.r),shoulder(color.g),shoulder(color.b)};
  B*p=dst+(i*width+j)*3;
  p[0]=clamp(color.r,0.f,255.f);p[1]=clamp(color.g,0.f,255.f);p[2]=clamp(color.b,0.f,255.f);
 }};
 thread threads[8];for(int j=1;j<9;j++)threads[j-1]=thread(part,j);part(0);for(auto&th:threads)th.join();
}
extern "C" void volume(F*dst){
 for(int j=0;j<th;j++)for(int i=0;i<tw;i++){
  int off=3*(tw*j+i);
  dst[off]=mass[j][i];dst[off+1]=light[j][i];dst[off+2]=foam[j][i];
 }
}
// Air-side projection of the same field used in under(). The two sides share
// the wave table, moving highlight, and the optical caustic receiver.
extern "C" void surface(float*dst,int width,int height,F*map,F t,F cx,F cy,F scale,F si,F*caustics){
 tex=map;flux::trace(t);
 if(t<3.52f)pigment(camera(t));

 auto run=[&](int k){
  for(int i=k*height/9;i<(k+1)*height/9;i++)for(int j=0;j<width;j++){
   F x=j*1280.f/width,y=(i-(height>1080?1320:0))*(2.f/3);
   F lift=ss(1.31f,2.66f,t);
   F u=(x-640)*3.14f/scale+640+3.14f*(cx-148);
   F v=(y-360)*2.12f/(si*scale)+232+2.12f*(cy-560);
   F dx=u-610,dy=v-251;
   F r=len(dx,dy*1.56f);
   F perturb=ss(4.5f,2.1f,t);
   #include "reflect.inc"
   auto shoulder=[](F v){return v>209?209+46*(1-expf((209-v)/62)):v;};
   F*o=dst+(i*width+j)*5;
   o[0]=shoulder(c.r);o[1]=shoulder(c.g);o[2]=shoulder(c.b);o[3]=wx;o[4]=wy;
  }
 };
 thread workers[8];for(int i=1;i<9;i++)workers[i-1]=thread(run,i);run(0);for(auto&z:workers)z.join();
}
