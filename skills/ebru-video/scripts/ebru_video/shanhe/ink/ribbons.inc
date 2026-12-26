// Connected cross-sections of floating paint. Integrate at needle time,
// sample the existing water solver, and retain adjacent wet neighbours.
struct Strip {V p,u,normal; F width,load,shear,swirl,travel; int birth;};
constexpr int history=202;
static Strip film[history];
static inline void advectStrip(int k){
 if(k<381||k>2376)return;
 Key tip=path[k],old=path[k-1];
 V ds=tip.pos-old.pos;
 F length=ds.norm(),t=k*step;
 V tangent=ds*(1.f/(length+.00001f));
 Strip &s=film[k%history];
 s={tip.pos,ds*.31f,V{-tangent.y,tangent.x},.76f,tip.contact,0,0,length,k};
 if(length<.009f||tip.contact<.036f||k>2150)s.load=0;
 for(int j=k-1;j>k-history+1&&j>=381;j--){
  Strip &p=film[j%history];
  if(p.load<.007f||j!=p.birth)continue;
  F age=(k-j)*step;
  V n=p.normal;
  V grad=sampleVector(current,p.p);
  V v1=sampleVector(current,p.p+n*4.6f);
  V v2=sampleVector(current,p.p-n*4.6f);
  F oily=inkAt(p.p);
  V e=v1-v2;
  F shear=(n.y*e.x-n.x*e.y)/9.2f;
  F ext=(n.x*e.x+n.y*e.y)/9.2f;
  p.shear=p.shear*.967f+.68f*shear;
  p.swirl=.962f*p.swirl+ext;
  F w=.36f+.48f*oily;
  // Deposit flares at the outside of the bend. Release relaxes the wet bridge.
  V v=grad*(.81f-.23f*oily);
  V separation=tip.pos-p.p;
  F len=separation.norm();
  F grip=tip.contact*G(len/17.f)*S(.256f,.011f,age);
  v=v*(1-.47f*grip)+ds*(.41f*grip);
  Strip &prev=film[(j-1)%history];
  Strip &next=film[(j+1)%history];
  if(prev.birth==j-1 && prev.load>.04f){
    if(next.birth==j+1 && next.load>.04f){
     V ca=(prev.p+next.p)*.5f-p.p;
     v=v+ca*(.21f/(1+ca.norm()*.45f));
    }else{
     V r=prev.p-p.p;
     v=v+r*(.26f*S(.30f,.024f,age)/(1+.28f*r.norm()));
    }
  }
  p.u=p.u*(.76f+.09f*oily)+v*(.24f-.09f*oily);
  p.p=p.p+p.u;
  F expansion=(.32f+.058f*sat(p.travel))*(1-.42f*oily);
  p.width=sqrtf(p.width*p.width+expansion)+.11f*tanhf(3*p.swirl)*S(.0f,.13f,age);
  p.width=clamp(p.width,.65f,13.f);
 }
}
static inline void drawStrips(int frame){
 int k=frame*6;
 for(int y=0;y<::H;y++)fill_n(tension[y],::W,0);
 if(k<382||k>2352)return;
 for(int j=k;j>k-history+2&&j>=381;j--){
  Strip &p=film[j%history],&prev=film[(j-1)%history];
  if(p.birth!=j||p.load<.01f||prev.birth!=j-1||prev.load<.01f)continue;
  F age=step*(k-j);
  V dir=p.p-prev.p;
  F L=dir.norm();if(L<.04f||L>20)continue;
  V along=dir*(1/L),perp{-along.y,along.x};
  F w=1.07f+1.66f*p.width;
  F strength=p.load*expf(-age*1.96f)*S(1.30f,.85f,age);
  strength*=.41f+.59f*S(4.41f,5.04f,j*step);
  int r=ceilf(w*1.36f+L+2),cx=int(p.p.x)+OX,cy=int(p.p.y)+OY;
  for(int y=max(0,cy-r);y<=min(::H-1,cy+r);y++)
   for(int x=max(0,cx-r);x<=min(::W-1,cx+r);x++){
    V d=V{F(x-OX),F(y-OY)}-p.p;
    F sa=d.x*along.x+d.y*along.y,sd=d.x*perp.x+d.y*perp.y;
    F alongGap=sa-clamp(sa,-L,0.f);
    F u=sd/w;
    F drift=.17f*tanhf(p.shear*3.1f)*S(.0f,.21f,age);
    F fan=sat(abs(p.shear)*4.f+.19f*abs(p.swirl)+.27f);
    F seam=.28f+.32f*fan;
    F wet=.84f*G((u-drift)*2.08f);
    wet+=S(.017f,.166f,age)*(.37f*G((u-seam-drift)*5.2f)+.28f*G((u+.34f+seam*.4f)*7.8f));
    F density=wet*strength*G(alongGap/(.65f+w*.23f));
    if(density>tension[y][x]){
     tension[y][x]=density;strand[y][x]=u-drift;life[y][x]=j*step;
    }
   }
 }
}
