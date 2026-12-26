// Coordinates in the lake plane. A small damped free surface is coupled
// to the moving hull, propeller jet, and pole. Water history travels too.
inline F dot(V a,V b){return a.x*b.x+a.y*b.y;}
inline V unit(V v){return v*(1/max(.001f,v.length()));}
static int raft=0;
static V craft(F t){
 if(raft){F x=-229.f+65.f*(t-28.8f)+6.8f*S(34.51f,35.61f,t)-3.5f*S(35.69f,37.1f,t);
  F coast=max(0.f,t-35.72f);
  x-=34.5f*(coast-(1-expf(-coast*.78f))/.78f);
  return {x,621.f+.141f*x+2.6f*sinf((x+170)*.014f)-25.5f*S(35.28f,37.4f,t)};}
 F x=-165+366*(t-34);
 return {x,605+.146f*x+.00058f*x*x};
}
static V forwardAt(F t){return unit(craft(t+.013f)-craft(t-.013f));}
static V keel,abeam;
inline F seamY(F x){return 696.5f-.121f*x-.000137f*x*x+2.66f*sinf(x*.023f+.7f)+1.62f*cosf(.057f*x);}
inline F poleAge(F t){
 F u=t-34.15f;
 return u<-.59f?u+ceilf((-.59f-u)/2.82f)*2.82f:u;
}
inline F poleWet(F t){F a=poleAge(t);return S(-.062f,.052f,a)*S(1.258f,1.112f,a);}
inline V poleAt(F t){
 F a=poleAge(t);if(a>2.22f){F r=S(2.22f,3.16f,a),relax=S(3.14f,4.71f,a);return {43+10*r-6*relax,20.4f+9*r-1.93f*relax};}
 F drive=S(.014f,1.186f,a),lift=S(1.103f,1.89f,a);
 F reach=S(-.56f,-.025f,a)+S(1.72f,2.22f,a);
 if(a>2.22f)reach=2;
 F load=S(.023f,.953f,a);
 F relax=S(1.71f,2.215f,a);
 return {43+18*reach-51*drive+15*lift+8.5f*G((a-1.66f)/.243f)*S(1.29f,1.64f,a)-3.1f*G((a-.76f)/.24f),20.4f+3.9f*reach+29*load-31.3f*lift+4.95f*S(33.72f,34.08f,t)*S(.39f,1.09f,a)*S(1.61f,1.23f,a)-5.5f*relax};
}
inline V poleWorld(F t){V k=forwardAt(t),a=poleAt(t);return craft(t)+k*a.x+V{-k.y,k.x}*a.y;}
struct Wake{F dx=0,dy=0;V move{};F foam=0,froth=0,shadow=0,scar=0;};
namespace pool {
constexpr int X=408,Y=206;constexpr F dx=2.45f,dt=1.f/120;
struct Fluid {F h;V v;F foam;V uv;
 Fluid operator+(Fluid a)const{return {h+a.h,v+a.v,foam+a.foam,uv+a.uv};}
 Fluid operator*(F x)const{return {h*x,v*x,foam*x,uv*x};}
};
static Fluid bath[2][Y][X];static int page=0,tick=0;
inline V loc(int i,int j){return {i*dx-310,j*dx+343};}
inline Fluid get(F x,F y){
 int i=x,j=y;F u=x-i,v=y-j;
 if(i<0||i>=X-1||j<0||j>=Y-1)return {};
 Fluid *p=bath[page][j]+i;
 return (p[0]*(1-u)+p[1]*u)*(1-v)+(p[X]*(1-u)+p[X+1]*u)*v;
}
inline Fluid at(V p){return get((p.x+310)/dx,(p.y-343)/dx);}
static void advance(F t){
 V pos=craft(t),k=forwardAt(t),n={-k.y,k.x},pole=poleWorld(t);
 auto &r=bath[page];auto &b=bath[1-page];
 F speed=raft?(craft(t+.01f).x-craft(t-.01f).x)*50.f:366;
 F half=raft?68:32,beam=raft?16:10;
 F c=raft?68:112;
 for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++){
  V p=loc(i,j),d=p-pos;
  F l=dot(d,k),v=dot(d,n);
  Fluid f=r[j][i];
  V grad{r[j][i+1].h-r[j][i-1].h,r[j+1][i].h-r[j-1][i].h};
  V visc=r[j][i+1].v+r[j][i-1].v+r[j+1][i].v+r[j-1][i].v-f.v*4;
  V vel=f.v*.989f+visc*.101f-grad*(.5f*dt*c*c/dx);
  F fresh=0;
  if(l>-138&&l<half+31&&abs(v)<72){
   F bow=G((l-half+4+.68f*abs(v))/11)*G(v/beam);
   F rail=G((abs(v)-beam)/4.5f)*G(l/half);
   F stern=G((l+half+6)/10)*G(v/(beam+1));
   F sign=tanhf(v*.37f);
   F wash=G((l+half+23)/34)*G(v/(beam*1.22f));
   F pressure=S(-.09f,.36f,poleAge(t))*S(1.27f,.62f,poleAge(t));
   F source=raft?.225f+.09f*pressure*G((l-19)/29)*S(-3,12,v):1;
   vel=vel+(k*(bow*1.55f+stern*.51f-wash*.69f)+n*(sign*(1.54f*bow+.76f*rail+wash*.84f)))*(speed*.092f*source);
   fresh=source*source*min(1.f,(.29f*bow+.215f*rail+.29f*wash+.27f*stern)*(.76f+.38f*noise(p.x*.112f,p.y*.125f)));
  }
  if(raft&&t>31.75f&&t<35.51f){
   V z=p-pole;
   F hit=G(z.length()/5.4f)*poleWet(t);
   vel=vel+(unit(z)*(2.2f+3.1f*G((poleAge(t)-.07f)/.11f))+n*2.2f+k*1.36f+V{-z.y,z.x}*.224f)*hit;
   fresh+=.024f*hit;
  }
  F edge=S(0,14,min(min(i,X-1-i),min(j,Y-1-j)));
  vel=vel*((.81f+.19f*edge)/(1+sq(vel.length()/234.f)*.1f));
  b[j][i].v=vel;b[j][i].foam=fresh;
 }
 for(int j=1;j<Y-1;j++)for(int i=1;i<X-1;i++){
  F div=(b[j][i+1].v.x-b[j][i-1].v.x+b[j+1][i].v.y-b[j-1][i].v.y)*(.5f/dx);
  Fluid &g=b[j][i];auto f=get(i-g.v.x*(dt/dx),j-g.v.y*(dt/dx));
  F edge=S(0,14,min(min(i,X-1-i),min(j,Y-1-j)));
  F visc=r[j][i+1].h+r[j][i-1].h+r[j+1][i].h+r[j-1][i].h-r[j][i].h*4;
  g.h=(r[j][i].h*.997f-div*dt+.056f*visc)*(.78f+.22f*edge);
  g.foam=min(1.f,f.foam*(raft?.891f:.979f)+g.foam);
  g.uv=(f.uv+g.v*dt)*.996f;
 }
 page=1-page;
}
}
inline Wake surge(V p,F t){
 Wake a;
 if(t<31.4f||p.x>682||p.y<350)return a;
 V d=p-craft(t);F back=-dot(d,keel),side=dot(d,abeam),av=abs(side);
 auto f=pool::at(p);
 F ml=raft?.36f:1;
 F q=fbm(.055f*p.x-.47f*t,p.y*.041f+.66f*t,3);
 F grain=noise(.52f*p.x+1.13f*t,.69f*p.y-.33f*t);
 F swirl=noise(.16f*p.x+q+.41f*t,.19f*p.y-.82f*t);
 F a0=raft?max(24.f,(craft(t+.01f).x-craft(t-.01f).x)*50.f):366.f;
 F age=max(0.f,back/a0);
 F onset=S(raft?-70:-54,raft?-41:-25,back);
 F spread=raft?13+max(back,0.f)*.33f:9+max(back,0.f)*.218f;
 F width=raft?3.f+.025f*max(back,0.f):5.4f+.044f*max(back,0.f);
 F delta=av-spread+.7f*q*width+.5f*grain;
 F center=G((side+width*q*.7f)/(.96f*width+2))*S(24,55,back);
 F front=G((delta+2)/width)*onset;
 F scale=(raft?.25f:1)*expf(-age*(raft?1.52f:1.28f));
 F crest=onset*scale*(.225f*G(delta/(width*2.5f))*sinf(delta*.404f)+.056f*G(delta/(width*4))*sinf(delta*.208f));
 V slope=abeam*(crest*tanhf(.4f*side))+keel*(crest*.48f);
 slope=slope+f.v*(.0032f/(1+.017f*f.v.length()));
 a.dx=slope.x;a.dy=slope.y;
 F spray=sat(.62f+.44f*swirl+.42f*grain+.29f*q);
 F wash=sat(f.foam*(1.32f+.68f*q+.4f*grain)+scale*(.74f*front+center*1.09f)*spray);
 a.foam=wash;a.froth=sat(f.foam+.26f*front*scale)*(.54f+.46f*grain);
 a.shadow=(raft?.66f:.62f)*G((back+2)/(raft?64:38))*G((side-5)/(raft?19:12));
 F coupled=G((p.x-154)/185)*G((p.y-669)/98);
 F split=(raft?6.8f:22.f)*onset*G((av-7)/(raft?14:27))*expf(-age*1.05f);
 V push=abeam*(split*tanhf(side*.29f))+keel*(split*.74f);
 a.move=(f.uv*(-1.19f)-push)*(.36f+.68f*coupled)+slope*7.2f;
 a.scar=G((side+2*swirl)/(raft?9:15))*onset*coupled*(.77f*expf(-age*1.68f)+.14f);
 return a;
}
inline C trail(C col,C bg,V p,Wave w,F t,Wake a){
 col=mix(col,bg,a.scar);
 col=col*(1-a.shadow);
 F b=fbm(.114f*p.x+.52f*t,.174f*p.y+.34f*t,3);
 F x=dot(craft(t)-p,keel);
 F v=dot(p-craft(t),abeam);
 F y=abs(v);
 F r=G((y-(9+.195f*max(x,0.f))+4*b)/(3.8f+.036f*max(x,0.f)));
 F j=G((v+4*b)/8.f)*S(31,48,x);
 F spray=sat(.49f+.62f*b+.3f*noise(p.x*.65f,p.y*.58f+.68f*t));
 F grip=G((y-14)/2.94f)*G((x+6)/48.f);
 F foam=sat(a.foam*.78f+.29f*a.froth);
 if(raft){
   foam*=.07f+.31f*grip+.24f*spray*spray;
   F along=max(0.f,x+42);
   auto fluid=pool::at(p);
   F reach=S(-61,-29,x)*S(82,48,x);
   F wetEdge=19.36f+1.33f*w.h+.36f*fluid.h+.83f*b-.032f*fluid.v.y;
   F rim=y-wetEdge-.076f*max(0.f,x-15);
   F line=G(rim/.94f)*reach;
   F sliver=G((w.y-.047f+.014f*b+.012f*fluid.h)/.052f);
   col=mix(col,bg,sat(.38f*line));
   col=col+C{61,61,48}*(line*(.24f+.76f*sliver));
   F touch=S(-76,-56,x)*expf(-along/102);
   F lip=G(rim/1.83f)-.74f*G((rim-2.65f)/1.63f)+.52f*G((rim-6)/2.05f);
   col=col+C{84,94,83}*(touch*lip*(.36f+.54f*b+.11f*sliver));
   foam+=.31f*grip*spray+.246f*G((y-13.f-.23f*max(0.f,x-57))/3.9f)*G((x-77)/33)*spray;
   F age=poleAge(t);
   if(age>-.06f&&age<1.73f){
    V centre=poleWorld(min(t,t-age+.09f))+V{age*4.2f,age*2.4f};
    F wet=poleWet(t);
    V at=p-poleWorld(t);
    F len=at.length();
    col=col+C{69,77,67}*(wet*(G((len-2.34f)/.84f)-.57f*G((len-4)/1.24f))*(.57f+.41f*at.y/max(.1f,len)));
    F dist=(p-centre).length(),h=dist-2-38*age+.8f*b+.58f*w.h;
    V s=p-poleWorld(t-.131f);
    F u=G((s.length()-6.4f-.71f*b)/1.78f)*S(0,.22f,age)*S(1.6f,.77f,age);
    col=col+C{34,37,24}*(u*(.47f+.71f*b));
    col=col+C{34,41,33}*((G(h/1.44f)-G((h+2.4f)/1.52f))*S(-.06f,.15f,age)*S(1.55f,.23f,age));
   }
 }else{
   foam*=sat(.181f+.48f*spray+.51f*r+.59f*j+.31f*grip-.24f*S(125,307,x));
   col=mix(col,C{31,110,114},.26f*G((y-24)/12)*G((x-96)/88));
 }
 if(foam>0){
  F sparkle=sat(.8f+1.9f*w.y-.8f*w.x);
  C milk=mix(C{117,182,174},C{251,249,218},sat(.28f+foam*.57f+.27f*sparkle));
  col=mix(col,milk,sat(foam*1.018f));
 }
 return col;
}
