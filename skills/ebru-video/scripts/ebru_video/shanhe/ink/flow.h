struct Dot{V target;F birth;V tip;F amount,group,distance;};
static Dot* inkDots;static int dotCount;static B *redseal;
// Separate the pigment loaded onto the needle from the ink on the bath.
// Each parcel keeps its own tone while travelling on the surface.
namespace lake {
constexpr int NX=1152,NY=1152;
constexpr F res=1.9f;
struct Atom { V p,momentum,offset; F u,v,shade,copper,lag,grip;V free;int slot;F feed,film;V disk;F coat; };
static vector<Atom> pool;
struct Layer {F mass,color,copper;};
static Layer layer[NY][NX],filtered[NY][NX];
// Collect exactly the ink carried by the needle. Assign a destination on
// the opening horizontal to each particle, spilling the outside layer first.
static vector<Atom*> carried;
static int drawn=0;
static void assignCharge(){
 for(auto &q:pool)if(q.grip>0)carried.push_back(&q);
 sort(carried.begin(),carried.end(),[](Atom* a,Atom* b){return a->grip>b->grip;});
 int firstCount=0;
 while(firstCount<dotCount&&inkDots[firstCount].group==0)firstCount++;
 for(int j=0;j<(int)carried.size();j++){
  Atom &q=*carried[j];
  int ix=int((long long)j*firstCount/carried.size());
  q.slot=ix;
  q.feed=inkDots[ix].birth;
  // A dense pool rests behind the metal point. Its circumference supplies the stroke first.
  F theta=2.3999632f*j;
  F rr=sqrtf(1.f-F(j)/carried.size());
  q.disk=V{rr*cosf(theta),rr*sinf(theta)};
  // The filled tip becomes the root of progressively longer veins.
  q.film=inkDots[ix].amount*firstCount/carried.size();
 }
}
extern "C" void chargeCount(int*count){count[0]=(int)carried.size();count[1]=drawn;}
static int now=2410;
static V hole{932,348};
inline F dot(V a,V b){return a.x*b.x+a.y*b.y;}
inline V orth(V p){return {-p.y,p.x};}
inline void seed(){
 for(int j=-330;j<=330;j++)for(int i=-330;i<=330;i++){
  F u=(i+.65f*inkRandom(i,j))/330,v=(j+.65f*inkRandom(j,i))/330;
  F a=atan2f(v,u),r=len(u,v);
  F spout=.045f*sinf(3*a+1.2f)+.015f*cosf(5*a+1.5f)+.004f*noise(114*u,114*v);
  if(r>1+spout)continue;
  // Pigment dosage belongs to the material. The thin places between successive
  // pours transmit the bath, even if neighbouring bands overlap in projection.
  F radius=r/(1+spout);
  F phase=radius+.063f*sinf(3.2f*u+2*v)+.024f*cosf(4*v-3*u)
        +.015f*sin(6*u+8*v)*sinf(4*v-3*u)+.004f*noise(70*u,73*v);
  auto line=[&](F distance,F halfWidth){return G((phase-distance)/halfWidth);};
  F ink=.047f+.39f*line(.093f,.076f)+.77f*line(.268f,.031f)
   +.61f*line(.403f,.018f)+.91f*line(.503f,.036f)+.72f*line(.634f,.024f)
   +.9f*line(.795f,.035f)+.71f*line(.913f,.013f)+.38f*line(1.018f,.012f);
  F silk=.62f*line(.214f,.021f)+.41f*line(.336f,.059f)+.86f*line(.461f,.014f)
   +.64f*line(.575f,.044f)+.59f*line(.711f,.071f)+.82f*line(.865f,.025f)
   +.56f*line(.977f,.039f);
  ink+=.61f*line(.194f,.011f)+.51f*line(.366f,.007f)+.44f*line(.616f,.006f)+.47f*line(.746f,.009f)+.27f*line(.983f,.006f);
  silk+=.64f*line(.158f,.011f)+.56f*line(.295f,.008f)+.49f*line(.531f,.008f)+.73f*line(.777f,.009f);
  F color=sat(silk+.035f+.032f*noise(103*u,115*v));
  F red=.74f*line(.351f,.012f)+.9f*line(.667f,.009f)+.81f*line(.939f,.008f);
  F coat=(.037f+1.01f*ink+.47f*silk+.44f*red)*S(1.01f,.925f,radius);
  pool.push_back({hole+V{u,v}*2.f,{0,0},{0,0},u,v,color,red,0,0,hole+V{u,v}*2.f});
  pool.back().coat=coat;
 }
}
inline V at(F when){
 F f=when*144;int j=f;return path[j].pos+(path[j+1].pos-path[j].pos)*(f-j);
}
#include "current.h"
void march(int k){
 if(k==2532)assignCharge();
 if(k>=2532)bathflow::run(k);
 F t=k*step,e=t-16.743f;
 if(e<0)return;
 V tip=path[k].pos,dp=tip-path[k-1].pos;
 F release=S(.0f,.37f,e),a=S(.12f,.95f,e);
 F e0=max(0.f,e-step);
 F jet=powf(1-expf(-3.9f*e),1.37f)-powf(1-expf(-3.9f*e0),1.37f);
 F extent=16+66*release;
 V center=hole+V{-25,75}*(1-expf(-3.9f*e));
 auto range=[&](int h){
  for(int i=h*pool.size()/4;i<(h+1)*pool.size()/4;i++){
   Atom &q=pool[i];
   V d=q.free-tip;
   F rr=dot(d,d);
   if(k<=2531){
    V dir{q.u,q.v};
    V drive=V{-24+96*q.u-34*q.v+9*q.u*q.v,53+68*q.v-13*q.u*q.v}*jet;
    // Counter-rotating rolls on either shoulder of the jet.
    auto eddy=[&](V p,F w,F strength){
     V r=q.free-p;return orth(r)*(step*strength*expf(-dot(r,r)/(w*w)));
    };
    V vort=eddy(center+V{-33,28}*release,extent*.57f,3.9f)
         +eddy(center+V{36,10}*release,extent*.54f,-4.3f)
         +eddy(center+V{-22,-31}*release,extent*.41f,-2.5f);
    F g=expf(-rr/365.f);
    V along=dp*(.31f*g+.073f*expf(-rr/2410.f));
    V spill=drive+vort*(.53f+.47f*a)+along;
    q.momentum=q.momentum*.72f+spill*.28f;
    q.free=q.free+(spill*.56f+q.momentum*.44f)*(1-.16f*g)+dp*(.16f*g);
    F mixIn=S(.01f,.29f,e+.12f*q.v);
    F shed=1-S(.21f,.55f,e);
    V river=hole+(q.free-hole)*(1-shed*G((q.v+.87f)/.41f));
    // The outer sheet feeds narrow fingers where it slides past the split membrane.
    F w=S(.078f,.64f,e);
    F aft=G((q.v+.76f)/.25f);
    F skirt=G((q.u+.69f)/.21f)*S(.27f,.83f,q.v+.49f);
    F tendril=G((q.u-.74f)/.15f)*S(.32f,.93f,q.v+.61f);
    river=river+V{4.f+8*q.u,-3.f}*(w*aft)+V{-11,10}*(w*skirt)+V{18,13}*(tendril*w);
    river=river+V{9*sinf(4.34f*q.v+2*q.u),6*cosf(3.6f*q.u+5*q.v)}*w;
    V d1=river-V{904,411},d2=river-V{958,371};
    F spin=w*(.41f*G(d1.norm()/65)-.64f*G(d2.norm()/54));
    V roll=d1+(d2-d1)*S(-37,37,d1.norm()-d2.norm());
    river=river+orth(roll)*sinf(spin)+roll*(cosf(spin)-1);
    F h=G(len(q.u-.34f,q.v-.62f)/.368f);
    F vein=G((q.v+.46f+.08f*sin(7*q.u))/.069f)*S(.01f,.62f,q.u);
    river=river+V{21,-13}*(w*vein);
    river=river+V{-6,11}*(w*G((q.u+.71f+.12f*q.v)/.048f)*S(.1f,.62f,q.v));
    F fray=(.34f+.29f*sinf(8*q.u-5*q.v+sin(4*q.v)))*S(.74f,.97f,len(q.u,q.v));
    river=river+V{6*q.u-6*q.v,7*q.v}*(fray*w);
    // Widen along the moving interface while preserving the streak feeding the point.
    F draw=S(.08f,.59f,e);
    V d0=river-V{917,403};
    river=river+V{.24f*d0.x-.43f*d0.y, -.18f*d0.y+7*sinf(d0.x*.043f)}*draw;
    F drag=w*G((q.v-.34f)/.64f);
    river=river+V{10.5f*sinf(4*q.v-1.24f*q.u),11*sinf(3.6f*q.u+1.5f*q.v)}*drag;
    V gripPoint=tip+V{q.u-.34f,q.v-.62f}*(18*mixIn);
    q.p=river+(gripPoint-river)*h;
    q.p=q.p+V{6*q.u,4*q.v}*mixIn;
    q.p=q.p+(tip-q.p)*G(len(q.u-.34f,q.v-.62f)/.089f);
    q.offset=q.p-tip;
    if(k==2531){
      F range=q.offset.norm();
      F tongue=19.4f+2.7f*sinf(6*q.v-3*q.u);
      if(range<tongue){
       q.grip=max(.001f,range/tongue);
      }else{
       q.grip=0;
       q.free=q.p;
       q.lag=.97f*G((range-tongue)/19.f);
       q.offset=V{0,0};
       q.momentum=q.momentum*.55f;
      }
    }
   }else{
    F b=t-17.58f;
    // A finite contact patch. Once a particle is assigned, the advancing
    // needle is not allowed to attract any other part of the water sheet.
    if(q.grip>0){
      if(t>=q.feed)continue;
      F l=q.grip;
      // Delay depends on how far a parcel started from contact, on film
      // concentration and on the local turn. No binary fork or target disk.
      F weight=sat(q.coat*.87f);
      F transverse=q.offset.x*.056f+q.offset.y*.019f;
      F drag=sat(.51f+.33f*transverse+.18f*q.u-.26f*weight);
      F hold=S(.012f,.21f,b);
      F tau=(.011f*l+(.112f+.124f*drag)*l*l*l)*hold;
      F turn=S(18.034f+.049f*drag,18.312f+.055f*drag,t);
      F loaded=S(18.89f,18.44f,t);
      F nearTime=t-tau*(1-.82f*turn);
      V base=at(nearTime);
      V forward=at(nearTime+.021f)-at(nearTime-.021f);
      V tangent=forward*(1.f/(.0001f+forward.norm()));
      V side=orth(tangent);
      F shear=transverse*(.86f-.28f*weight)+.14f*(q.v-q.u);
      F dist=(tip-base).norm();
      F strain=sat(dist/97.f);
      // Local velocity strains the sheet. Adjoining parts move at different
      // speeds but share the same shoulder. A short strand can rejoin it.
      F branch=tanhf((shear+.23f-.47f*q.v)*5.23f);
      F bend=tangent.x*dp.y-tangent.y*dp.x;
      F pressure=tanhf(.26f*bend);
      F span=(1.26f+1.31f*weight)*shear+strain*(branch*(4.35f+1.56f*pressure)+2.1f*shear-1.5f*pressure);
      span+=strain*branch*G((shear-.21f)/.36f)*.92f;
      F sideFlow=span*(.65f+.35f*S(.04,.22,b));
      V attached=base+side*sideFlow+q.offset*(.034f+.946f*G(b/.066f));
      // At the first turn a tapered wet heel runs out behind the needle.
      // The core remains in contact, while outer pigment relaxes into the first stroke.
      F load=.62f+.38f*loaded;
      V axis=at(t+.016f)-at(t-.053f);
      axis=axis*(1.f/(.0001f+axis.norm()));
      F feeder=sat((q.feed-t)/.115f);
      F travel=(.005f+.0475f*l*l*l)*(.94f-.67f*S(18.21,18.49,t));
      V heel=at(t-travel);
      V cross=orth(axis);
      F breadth=(2.9f+3.04f*G((t-18.35f)/.105f))*load;
      F lateral=dot(q.offset,cross)*.026f;
      F lead=S(.11f,.33f,l)*S(1.08f,.62f,l);
      V wet=heel+cross*(breadth*(q.disk.y*.86f+.23f*shear+lateral)*(.53f+.62f*lead))+
            axis*((q.disk.x*3.8f-2.1f)*load);
      V aim=attached+(wet-attached)*turn;
      F grip=G(l/.31f);
      aim=aim+(tip+q.offset*.19f-aim)*grip*S(.008f,.102f,b);
      F tension=.27f+.14f*(1-l);
      F dragLoss=.55f-.22f*grip-.065f*weight;
      q.momentum=q.momentum*dragLoss+(aim-q.p)*tension;
      q.p=q.p+q.momentum;
      q.p=q.p+(aim-q.p)*(.115f+.58f*grip+.16f*turn);
      if(t>18.28f){
       F root=S(18.33f,18.53f,t)*(1-feeder);
       V seat=inkDots[q.slot].tip;
       q.p=q.p+(seat-q.p)*(.065f*root);
      }
    }else{
      V pos=q.free;
      V flow=bathflow::current(pos);
      // Capillary spread occurs in neighbouring packets, with lower mobility in the core.
      F d=S(.036f,.49f,b);
      F shear=noise(287*q.u+44,316*q.v+93);
      F fringe=noise(713*q.v-38,634*q.u+51);
      V slip=V{shear*8.3f+fringe*.83f,fringe*1.46f-shear*1.47f}*(d*expf(-b*.98f));
      F ribbon=sinf(5.2f*q.u-3.8f*q.v+.94f*sinf(4.7f*q.v+1.3f*q.u));
      F strain=windowed(-.07f,.20f,.47f,.96f,b);
      V lateral=V{(q.p.y-428)*.81f+18*ribbon,24*ribbon-13*q.u};
      flow=flow+slip+lateral*strain;
      // Local draw on the wet side of the bridge. On pinch-off the stored
      // displacement returns to zero with a damped, slightly overshooting response.
      F force=q.lag*(.94f+.14f*sinf(q.u*5+q.v*4));
      V stress=q.momentum;
      F lag=.045f*(.5f-q.coat)+.023f*q.v;
      V v=dp*(force*windowed(-.02f,.033f,.21f+lag,.32f+lag,b));
      F stiffness=.0015f+.015f*S(.199f+lag,.318f+lag,b);
      stress=stress*(.882f+.022f*sat(q.coat))+v*.103f-q.offset*stiffness;
      q.offset=q.offset+stress;
      q.momentum=stress;
      q.free=pos+flow*step;
      q.p=q.free+q.offset;
    }
   }
  }
 };
 thread a1(range,0),b1(range,1),c1(range,2);range(3);a1.join();b1.join();c1.join();
}
void evolve(int id){
 if(id<2411||id>3000)return;
 if(pool.empty())seed();
 while(now<id)march(++now);
 fill_n(&layer[0][0],NX*NY,Layer{});
 for(auto&q:pool){
  F X=(q.p.x-630)*res,Y=(q.p.y-12)*res;
  if(X<1||Y<1||X>=NX-2||Y>=NY-2)continue;
  int i=int(X),j=int(Y);F x=X-i,y=Y-j;
  F t=id*step;
  F dilution=(t<17.58f?1.f:q.grip>0?(t>=q.feed?0.f:1.f):
      expf(-1.05f*max(t-18.09f,0.f)*(1+.12f*q.u+.18f*q.v))*S(20.78f,19.28f,t));
  F grip=t>17.58f && q.grip>0 ? S(.02f,.21f,t-17.58f) : 0;
  F w=.465f*dilution*(q.coat*(1-grip)+grip*1.46f);
  if(t>17.58f && q.grip>0)w*=.29f+.71f*S(1.f,.67f,q.grip);
  if(t>17.58f && q.grip==0)w*=1-.28f*S(17.9f,18.73f,t);
  auto add=[&](Layer &a,F m){a.mass+=m;F sheen=G((q.u-.32f+.13f*q.v)/.031f)*.33f+G((q.v-.69f-.16f*q.u)/.022f)*.25f;
   F sideTint=G((q.offset.x*.056f+q.offset.y*.019f+.23f-.47f*q.v)/.12f);
   a.color+=(q.shade*(1-.54f*grip)+grip*(sheen+.41f*sideTint))*m;a.copper+=q.copper*(1-.74f*grip)*m;};
  add(layer[j][i],(1-x)*(1-y)*w);add(layer[j][i+1],x*(1-y)*w);
  add(layer[j+1][i],(1-x)*y*w);add(layer[j+1][i+1],x*y*w);
 }
 // Thin films are reconstructed at subpixel resolution. Cap the mass of
 // overlapping parcels before spreading their colour to adjacent pixels.
 auto cap=[](Layer a){
  F f=3.8f/max(a.mass,3.8f);return Layer{a.mass*f,a.color*f,a.copper*f};
 };
 auto pass=[](Layer a,Layer b,Layer c){
  return Layer{.25f*(a.mass+c.mass)+.5f*b.mass,.25f*(a.color+c.color)+.5f*b.color,.25f*(a.copper+c.copper)+.5f*b.copper};
 };
 for(int y=1;y<NY-1;y++)for(int x=1;x<NX-1;x++)layer[y][x]=cap(layer[y][x]);
 for(int cycle=0;cycle<3;cycle++){
  for(int y=1;y<NY-1;y++)for(int x=1;x<NX-1;x++)filtered[y][x]=pass(layer[y][x-1],layer[y][x],layer[y][x+1]);
  for(int y=1;y<NY-1;y++)for(int x=1;x<NX-1;x++)layer[y][x]=pass(filtered[y-1][x],filtered[y][x],filtered[y+1][x]);
 }
}
inline Layer read(V p){
 F x=(p.x-630)*res,y=(p.y-12)*res;
 if(x<1||y<1||x>=NX-2||y>=NY-2)return {};
 int i=int(x),j=int(y);x-=i;y-=j;
 auto blend=[](Layer a,Layer b,F w){return Layer{a.mass+(b.mass-a.mass)*w,a.color+(b.color-a.color)*w,a.copper+(b.copper-a.copper)*w};};
 return blend(blend(layer[j][i],layer[j][i+1],x),blend(layer[j+1][i],layer[j+1][i+1],x),y);
}
inline F thick(V p,F t){
 if(t<16.75f||t>20.78f)return 0;
 F m=read(p).mass;
 return S(16.75f,16.94f,t)*S(20.5f,18.45f,t)*.44f*m/(.89f+m);
}
inline C liquid(C c,V xy,F t,F n,F fine){
 if(t<16.75f||t>20.78f)return c;
 V at=xy+V{.12f*n,.08f*n};
 Layer s=read(at);
 if(s.mass<.008f)return c;
 F m=s.mass,p=s.color/m,k=s.copper/m;
 F needle=S(333,251,xy.y);
 F ink=sat(.92f*p);
 F outfilm=S(17.56,18.14,t)*S(220,380,xy.y);
 F density=m/(.42f+.73f*m);
 F op=(1-expf(-1.95f*m))*.62f+.38f*S(.065f,1.18f,m);
 op=op*(.94f-.07f*outfilm)+needle*(1-op)*S(.06f,.56f,m)*.83f;
 op*=S(16.75f,16.81f,t)*S(20.76f,20.35f,t)*S(.012f,.08f,m);
 F threadHighlight=needle*G((m-1.38f)/.20f)*S(.11f,.88f,sat(m));
 C lake=mix(C{7,22,34},C{79,135,138},sat(ink*1.35f));
 lake=mix(lake,C{224,234,212},S(.31f,.81f,ink));
 lake=mix(lake,C{222,174,106},sat(k*1.43f));
 lake=lake+C{75,99,95}*(threadHighlight*.51f);
 // A film has a small travelling reflection, not a bevel around every band.
 F front=read(at+V{.68f,1.16f}).mass,back=read(at-V{.68f,1.16f}).mass;
 F shine=G((front-back-.49f)/.15f)*G((m-.63f)/.58f);
 F glimmer=G((p-.42f)/.053f)*sat(.57f+.36f*n);
 F line=G((m-.704f)/.064f)*S(.011f,.52f,abs(front-back));
 F luminosity=(.13f+.046f*n)*shine+.13f*glimmer+.13f*line+.025f*G((m-.34f)/.16f);
 F bath=S(.12f,.53f,m)*(1-needle);
 C substrate=mix(c,C{209,222,204},.63f*bath);
 C wet=mix(substrate,lake,sat(op));
 return wet+white*(luminosity*sat(density*1.4f)+.005f*fine*op);
}
}
extern "C" void poolStats(float*p){
 int total=0,loaded=0,loose=0;double mx=0,my=0,dx=0,dy=0;
 for(auto&q:lake::pool){total++;
 if(q.grip>0)loaded++;
 else{loose++;mx+=q.p.x;my+=q.p.y;dx+=q.p.x*q.p.x;dy+=q.p.y*q.p.y;}}
 p[0]=total;p[1]=loaded;
 if(loose>0){p[2]=mx/loose;p[3]=my/loose;p[4]=sqrt(dx/loose-sq(p[2]));p[5]=sqrt(dy/loose-sq(p[3]));}
}
