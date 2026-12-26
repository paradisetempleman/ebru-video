// A finite-difference bath driven by the recorded needle in world coordinates.
// Soft contact produces an outward compression and a trailing depression.
namespace ripplebed {
constexpr int W=720,H=420;
static F z[H][W],v[H][W],tmp[H][W],calm[H][W];
// The returned coordinate identifies the parcel at a fixed water location.
// Standing contact with the needle pins only a very small part of the film.
struct Field{F h,x,y,focus;};
static Field *waves;
static V displacement[H][W];
static F focus[H][W];
extern "C" void bindWaves(float *data){ waves=(Field*)data; }
inline V returnFlow(V q);
inline V shift(V q,Cam c){
 if(c.t<1.98f)return {};
 F x=q.x*.5f+40,y=q.y*.5f+30;
 if(x<1||y<1||x>W-2||y>H-2)return {};
 int i=x,j=y;F u=x-i,v=y-j;
 V move=(displacement[j][i]*(1-u)+displacement[j][i+1]*u)*(1-v)
       +(displacement[j+1][i]*(1-u)+displacement[j+1][i+1]*u)*v;
 V ro=q-c.pin.pos;
 F grip=1-sat(c.pin.contact*1.14f)*expf(-.00345f*(ro.x*ro.x+ro.y*ro.y));
 return (move+returnFlow(q))*grip;
}
inline F illumination(V q){
 F x=.5f*q.x+40,y=.5f*q.y+30;
 if(x<1||y<1||x>W-2||y>H-2)return 0;
 int i=x,j=y;F a=x-i,b=y-j;
 return (focus[j][i]*(1-a)+focus[j][i+1]*a)*(1-b)+(focus[j+1][i]*(1-a)+focus[j+1][i+1]*a)*b;
}

#include "refraction.inc"
#include "advection.inc"
#include "pinch.inc"
#include "contact17.inc"
#include "raft17.inc"
#include "veil.inc"
#include "ribbons.inc"
#include "marble.inc"
static int done=368;
void integrate(int k){
 // Courant number is .48 at 144 Hz. Dissipate waves at the image boundaries.
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  F lap=z[j][i-1]+z[j][i+1]+z[j-1][i]+z[j+1][i]-4*z[j][i];
  F visc=v[j][i-1]+v[j][i+1]+v[j-1][i]+v[j+1][i]-4*v[j][i];
  F edge=S(0,20,min(min(i,W-i),min(j,H-j)));
  tmp[j][i]=(v[j][i]*(.9825f-.0115f*oil[j][i])+.207f*lap+(.087f+.046f*oil[j][i])*visc)*(.82f+.18f*edge);
 }
 stressAtTip(k);releaseFilm(k);
 if(k>960&&k<1290){
   F a=k*step-6.66f;
   F f=.014f*(G((a-.29f)/.117f)-.88f*G((a-.51f)/.16f));
   F pull=.009f*(G((a-.84f)/.16f)-.85f*G((a-1.14f)/.21f));
   for(int j=176;j<254;j++)for(int i=82;i<172;i++){
    F dx=i-128.f,dy=j-224+12*a;
    F d=sq(.085f*dx)+sq(.126f*dy+.025f*dx);
    F l=sq((dx-12)/10)+sq((dy+1+.29f*dx)/6.4f);
    tmp[j][i]+=f*(expf(-d)-.24f*expf(-.24f*d))+pull*(expf(-l)-.34f*expf(-.34f*l));
   }
 }
 if(k>1788&&k<2232){
   F rise=k*step;
   F charge=windowed(12.42f,12.51f,13.65f,14.92f,rise);
   F radius=11+37*S(12.43f,13.63f,rise)+10*S(13.34f,14.27f,rise);
   for(int j=155;j<275;j++)for(int i=429;i<579;i++){
    F dx=i-501,dy=(j-210)*1.34f;
    F dist=len(dx,dy)+.98f*sinf(.18f*dx+.153f*dy);
    F gap=dist-radius;
    tmp[j][i]+=.0033f*charge*(G(gap/3.2f)-.54f*G((gap-4.6f)/5.8f));
   }
 }
 if(k>3885&&k<4025){
  F a=k*step-27.154f;
  F rising=.034f*(G(a/.073f)-.78f*G((a-.14f)/.107f));
  for(int j=328;j<=377;j++)for(int i=497;i<=547;i++) {
   F dx=i-522,dy=j-352.5f;
   F r2=sq(dx+.1f*dy)+sq(.94f*dy);
   tmp[j][i]+=rising*(expf(-r2/23.f)-.225f*expf(-r2/103));
  }
 }
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  V gradient{z[j][i+1]-z[j][i-1],z[j+1][i]-z[j-1][i]};
  V prior=current[j][i];
  V flow=prior*(.981f-.023f*oil[j][i])-gradient*.040f;
  current[j][i]=flow;
  memory[j][i]=memory[j][i]*.989f+flow*.402f;
  v[j][i]=tmp[j][i];
  z[j][i]=.998f*z[j][i]+v[j][i];
 }
}
void prepare(int frame){
 if(frame<47)return;
 while(done<min(frame*6,5900)){integrate(++done);advectStrip(done);}
 drawStrips(frame);
 F t=frame/24.f;
 F amp=S(1.98f,3.74f,t)*(1-.18f*S(19.1f,23.f,t)-.13f*S(25.6f,28,t));
 coverage(t);
 collectTone(t);trail(frame*6);carryPigment(frame);cohesionPass();
 F mounted=0;
 F penFade=S(29.65f,28.84f,t);
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
  F x=i*2-80,y=j*2-60;
  Field f=waves[j*W+i];
  F frameEdge=min(min(x,1280-x),min(y,720-y));
  F border=(1-mounted)+mounted*S(1,31,frameEdge);
  F mask=amp*S(0,28,min(min(i,W-i),min(j,H-j)))*border;
  // Growing dye displaces a little water, the outer surface takes the returning flow.
  if(i>0&&j>0&&i<W-1&&j<H-1 && frame>64){
    F balance=4*change[j][i]-change[j-1][i]-change[j+1][i]-change[j][i-1]-change[j][i+1];
    v[j][i]+=balance*.042f*penFade;
  }
  F wake=2.29f*tanhf(z[j][i]*.84f)*penFade;
  F vx=0,vy=0;
  if(i>0&&j>0&&i<W-1&&j<H-1){
   vx=(z[j][i+1]-z[j][i-1])*.25f;
   vy=(z[j+1][i]-z[j-1][i])*.25f;
  }
  // Viscous colour rafts move with long waves but suppress micro-ripples.
  F cover=oil[j][i];
  F rafts=S(773,650,x)*S(3.13f,5.34f,t)*border;
  F veil=sat(fringe[j][i].amount);
  F wetEdge=cover*(1.f-cover)*4.f;
  F wave=1-.69f*cover+.36f*cover*rafts;
  F force=tanhf(wake*1.34f);
  F chop=f.focus*(.81f*wave+.48f*abs(force));
  F energy=1-.21f*S(14.3f,18.4f,t);
  F base=mask*(.73f*f.h+.79f*chop*energy);
  F squeeze=meniscus(x,y)*penFade;
  F loadMask=S(2.56f,2.725f,t)*S(0,24,min(min(i,W-i),min(j,H-j)))*border;
  F surfaceEdge=(.46f-.23f*rafts)*cover*(1.f-cover);
  F recently=sampleField(tension,x+OX,y+OY);
  F filmPressure=penFade*(.24f*cover+.31f*tanhf(3*change[j][i])+.24f*recently);
  calm[j][i]=base+vermilion::relief({x,y},t)+loadMask*(wake*.83f+squeeze+surfaceEdge+filmPressure);
  V wakeDrift{1.4f*tanhf(3*vx),1.4f*tanhf(3*vy)};
  V m=memory[j][i];
  V trail=V{tanhf(.29f*m.x),tanhf(.29f*m.y)}*4.8f;
  // Carry floating colour sideways as the angled pressure front passes it.
  V sideflow{0,0};
  if(i>0&&j>0&&i<W-1&&j<H-1){
    V ridge{(oil[j][i+1]-oil[j][i-1]),(oil[j+1][i]-oil[j-1][i])};
    F lift=tanhf(2.8f*z[j][i]+1.2f*f.h);
    sideflow=ridge*(1.32f*lift);
  }
  F screen=G((x-176)/57)*G((y-354)/88);
  F swell=rafts*(.16f+.18f*S(345,570,y))*(1-.52f*screen);
  F flowScale=rafts*S(0,21,min(min(i,W-i),min(j,H-j)))*(.73f+.27f*mask);
  V carried=fatty[j][i]*(1-.11f*screen);
  displacement[j][i]=V{f.x,f.y}*((1.14f+.08f*cover+swell)*mask)
                       +(wakeDrift*.62f-trail+sideflow)*(penFade*loadMask)
                       +(carried+sideflow*.24f+V{vx,vy}*(.86f*wetEdge))*flowScale;
  F script=S(657,771,x)*S(18.20f,19.25f,t)*mask*(1+.58f*G(len(x-964,y-645)/62.f));
  V sweep{f.x*.81f+.22f*f.h,f.y*.78f+.25f*f.h};
  displacement[j][i]=displacement[j][i]+sweep*script;
 }
 optics(t);
}
inline F sample(V p){
 F x=.5f*p.x+40,y=.5f*p.y+30;
 if(x<1||y<1||x>W-2||y>H-2)return 0;
 int i=x,j=y;F a=x-i,b=y-j;
 return (calm[j][i]*(1-a)+calm[j][i+1]*a)*(1-b)+(calm[j+1][i]*(1-a)+calm[j+1][i+1]*a)*b;
}
}

// Spatially filtered orbital current in bath units.
inline V redCurrent(V q){
 F x=.5f*q.x+40,y=.5f*q.y+30;
 int i=x,j=y;F u=x-i,v=y-j;
 auto get=[](int a,int b){auto &f=ripplebed::waves[b*720+a];return V{f.x,f.y};};
 return ((get(i,j)*(1-u)+get(i+1,j)*u)*(1-v)+(get(i,j+1)*(1-u)+get(i+1,j+1)*u)*v)*.42f;
}
