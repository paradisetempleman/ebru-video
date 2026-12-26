struct Parcel{P end;F birth;C pigment;F amount,mat,id;P guide;F when;};
static Parcel *parcels;
static int nparcel,settled=0,previous=-1;
struct Acc{C pigment;F mass;};
constexpr int width=1920,height=1080;
static Acc base[height*width],painting[height*width];
static int last;
extern "C" void bindpaint(F* data,int size){parcels=(Parcel*)data;nparcel=size;}
inline void deposit(Acc* dst,F x,F y,C c,F amount){
 x*=1.5f;y*=1.5f;
 if(x<0||x>=width-1||y<0||y>=height-1)return;
 int i=x,j=y;
 F u=x-i,v=y-j;
 Acc *p=dst+j*width+i;
 auto add=[&](Acc& cell,F w){cell.pigment=cell.pigment+c*(amount*w);cell.mass+=amount*w;};
 add(p[0],(1-u)*(1-v));add(p[1],u*(1-v));add(p[width],(1-u)*v);add(p[width+1],u*v);
}
// Emit only on reached stations. Velocity is integrated in Lagrangian coordinates.
// The entire cross section is carried from a subpixel thread to the outer bank.
#include "pavilion.inc"
#include "lantern27.h"
void stepInk(int frame){
 int k=frame*4;
 if(k<previous||(k>=1664&&previous<1664)){fill_n(base,width*height,Acc{});settled=0;}
 previous=k;
 while(settled<nparcel&&parcels[settled].birth<=k-467){
  Parcel &atom=parcels[settled++];
  if(k>=1664&&atom.mat==1)continue;
  deposit(base,atom.end.x,atom.end.y,atom.pigment,atom.amount);
 }
 copy_n(base,width*height,painting);
 last=settled;
 for(int p=settled;p<nparcel;p++){
  const Parcel &q=parcels[p];
  int b=int(q.birth);
  if(q.birth>k)break;
  if(k>=1664&&q.mat==1)continue;
  last=p+1;
  F age=(k-q.birth)/96.f;
  // The river feed waits for the first lift. Delayed material emerges from
  // the actual pull, gradually filling the underside and the lower curl.
  if(q.id==0){
   F ready=q.when;
   if(frame/24.f<ready)continue;
   age=frame/24.f-ready;
  }
  P seed=curves[b].tip+(curves[b+1].tip-curves[b].tip)*(q.birth-b);
  if(q.id==0){
   seed=q.guide;
   V d=lookup(stress,seed.x+OX,seed.y+OY);seed=seed+d*.12f;
  }
  #include "pool27.inc"
  if(q.id==2){
   F lift;
   P pos=gather(q,seed,age,lift);
   F h=1.64f*lift,k=q.amount;
   deposit(painting,pos.x,pos.y,q.pigment,k*.32f);
   deposit(painting,pos.x+h,pos.y+.37f*h,q.pigment,k*.17f);
   deposit(painting,pos.x-h,pos.y-.37f*h,q.pigment,k*.17f);
   deposit(painting,pos.x-.31f*h,pos.y+h,q.pigment,k*.17f);
   deposit(painting,pos.x+.31f*h,pos.y-h,q.pigment,k*.17f);
   continue;
  }
  P delta=q.end-seed;
  F reach=delta.norm();
  F life=(q.mat==0?.44f:(q.mat==1?.59f:.32f))+min(1.f,reach/(q.mat==0?337:316));
  if(q.id==0)life=.38f+reach*.004f;
  if(q.mat==1)life=.41f+reach*.0026f;
  if(q.mat==2&&q.id<15)life=.265f+reach*.0027f;
  if(q.mat==0&&q.id!=2)life*=.90f;
  F r=sat((age-.045f)/life);
  P pos=q.end;
  if(r<1){
   F curl=sinf(3.14159f*r);
   F s=noise(.18f*q.end.x+30,.18f*q.end.y+40);
   F overshoot=.065f*G((r-.766f)/.138f);
   F ease=r*r*(3-2*r)+overshoot;
   F phi=curl*(.12f*s+.26f*sinf(q.end.y*.036f+q.end.x*.024f)+.23f*(1-r));

   if(q.mat==1)phi=-.38f*curl*(1-r)+phi*.38f;
   F ca=cosf(phi),sa=sinf(phi);
   P speed=(curves[b].tip-curves[b-2].tip)*.5f;
   if(q.id==0)speed=speed*.21f;
   P normal{delta.x*ca-delta.y*sa,delta.y*ca+delta.x*sa};
   pos=seed+normal*ease-speed*(curl*.96f);
   // The plume shares the momentum of the wet neighbours.
   V carried=lookup(stress,pos.x+OX,pos.y+OY);
   V swirl=lookup(vel,pos.x+OX,pos.y+OY);
   F amount=curl*.53f;
   pos=pos+(carried*.31f+swirl*.82f)*(amount/(1+.022f*carried.norm()));
  }
  if(r>.93f || r<.025f) deposit(painting,pos.x,pos.y,q.pigment,q.amount);
  else{
    // Wider reconstruction footprint for the fast stretching filaments.
    F k=q.amount, h=sin(3.1415926f*r);
    F radius=(q.mat==1?.82f:.94f)*h;
    F spread=.20f*h;
    deposit(painting,pos.x,pos.y,q.pigment,k*(1-4*spread));
    deposit(painting,pos.x-radius,pos.y,q.pigment,k*spread);
    deposit(painting,pos.x+radius,pos.y,q.pigment,k*spread);
    deposit(painting,pos.x,pos.y-radius,q.pigment,k*spread);
    deposit(painting,pos.x,pos.y+radius,q.pigment,k*spread);
  }
 }
}
extern "C" int lastStation(){return last?int(parcels[last-1].birth):-1;}
inline C material(C background,F x,F y,F t,F n,F hi,F strength=1){
 x*=1.5f;y*=1.5f;
 if(x<0||x>=1919||y<0||y>=1079)return background;
 int X=x,Y=y;F u=x-X,v=y-Y;
 Acc *p=painting+Y*1920+X;
 F m=(p->mass*(1-u)+p[1].mass*u)*(1-v)+(p[1920].mass*(1-u)+p[1921].mass*u)*v;
 if(m<.004f)return background;
 C pigment=mix(mix(p->pigment,p[1].pigment,u),mix(p[1920].pigment,p[1921].pigment,u),v)*(1/m);
 F spec=S(182,243,pigment.r)*S(178,61,pigment.b)*S(100,164,pigment.g);
 pigment=pigment+white*(spec*.136f*sq(sat(sinf(.028f*x+.019f*y+2*t+n+hi*.62f))));
 if(x>=1148)return mix(background,pigment,sat(m*.97f)*strength);
 #include "coat.inc"
}
