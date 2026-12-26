// 144 Hz surface transport. The wet sheet and the blue source both sample this field.
// Each jet is a regularised curl plus a small counter-rotating pair at the contact.
struct Key{V pos;F contact,z;};
struct CameraKey{V tip;F pressure;V cam;F zoom;};
struct Cam{F t,scale,si,co; V focus; Key pin;};
static CameraKey *curves;
static Key *path;
static B *lamp,*bloom;
static int tick=0;
constexpr int W=1520,H=1072,OX=120,OY=155;
static V dye[H][W],vel[H][W],stress[H][W],buffer[H][W];
static F reservoir[H][W],energy[H][W];
const V origin{144,568};
constexpr F unit=.355f;
inline V lookup(V a[][W],F x,F y){
 x=clamp(x,0.f,W-1.01f);y=clamp(y,0.f,H-1.01f);int i=x,j=y;F u=x-i,v=y-j;
 return (a[j][i]*(1-u)+a[j][i+1]*u)*(1-v)+(a[j+1][i]*(1-u)+a[j+1][i+1]*u)*v;
}
inline F sampleField(F a[][W],F x,F y){
 x=clamp(x,0.f,W-1.01f);y=clamp(y,0.f,H-1.01f);int i=x,j=y;F u=x-i,v=y-j;
 return (a[j][i]*(1-u)+a[j][i+1]*u)*(1-v)+(a[j+1][i]*(1-u)+a[j+1][i+1]*u)*v;
}
inline F inkRandom(int i,int j){
 unsigned h=unsigned(i)*1237481u+unsigned(j)*664357u;h=(h^(h>>13))*1777451u;return ((h^(h>>16))&65535)/65535.f;
}
extern "C" void init(B*a,B*b,B*c,B*l,B*fl,F*n,F*keys,F*force){
 mat[0]=a;mat[1]=b;mat[2]=c;tex=n;lamp=l;bloom=fl;
 path=(Key*)force;curves=(CameraKey*)keys;tick=0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){dye[y][x]={F(x-OX),F(y-OY)};vel[y][x]=stress[y][x]={0,0};}
}
static constexpr F releaseTimes[]={4.49f,6.18f,6.96f,7.8f,9.01f,10.02f,15.026f,17.37f,18.30f,22.63f,27.01f};
static constexpr F touches[]={2.625f,4.92f,6.56f,8.08f,9.41f,10.36f,12.22f,16.625f,17.39f,18.32f,22.99f};
struct Recoil{V point,normal;F amount,time;};
static Recoil rec;
void advance(int id){
 if(id<370||id>3888)return;
 F t=id*step;
 Key a=path[id-1],b=path[id];
 V delta=b.pos-a.pos;
 if(t>18.2f)delta=delta*(1/(1+delta.norm()*.35f));
 int lift=0;
 for(F l:releaseTimes)if(t>=l)lift=lroundf(l*144);
 F age=(id-lift)*step;
 rec.amount=0;
 if(lift&&age<.69f){
  V tangent=path[lift].pos-path[lift-24].pos;
  F length=max(.001f,tangent.norm());
  rec.normal=tangent*(1/length);rec.point=path[lift].pos;
  F rest=min(9.2f,.33f*length);
  auto recoil=[&](F u){return u<=0?0.f:rest*(1-expf(-7.8f*u)*(cosf(10.4f*u)+.75f*sinf(10.4f*u)));};
  rec.amount=recoil(age)-recoil(age-step);
 }
 rec.time=age;
 V pin=(a.pos+b.pos)*.5f;
 // Local stencil contains wet history for long enough to let the flow reverse at lift.
 int x0=W-1,x1=0,y0=H-1,y1=0;
 for(int j=id;j>=id-130;j-=4){
   if(path[j].contact<=0)continue;
   int x=path[j].pos.x+OX,y=path[j].pos.y+OY;
   x0=min(x0,x-144);x1=max(x1,x+144);y0=min(y0,y-144);y1=max(y1,y+144);
 }
 x0=max(1,x0);y0=max(1,y0);x1=min(W-1,x1);y1=min(H-1,y1);
 if(x1<=x0||y1<=y0)return;
 auto segment=[&](int j0,int j1){
  for(int y=j0;y<j1;y++)for(int x=x0;x<x1;x++){
   V coord{F(x-OX),F(y-OY)},offset=coord-pin;
   F r2=sq(offset.x)+sq(offset.y);
   V forced{0,0};F grip=0;
   if(b.contact>0&&r2<17424){
    auto stream=[&](F R){
     F inv=1.f/(R*R+r2),k=R*R*inv;
     F spin=2*(delta.x*offset.y-delta.y*offset.x)*inv;
     return V{delta.x-offset.y*spin,delta.y+offset.x*spin}*k;
    };
    F speed=delta.norm();
    F radius=(t<4.9f?1.15f:1.f)*(.84f+.16f*b.contact+.072f*min(4.f,speed));
    forced=(stream(9.5f*radius)*.67f+stream(31*radius)*.33f)*(b.contact*S(17424,8000,r2));
    grip=sat(b.contact*1.3f)*expf(-r2/33.f);
    if(r2<2400&&speed>.01f){
     V tangent=delta*(1/speed),perp{-tangent.y,tangent.x};
     F along=offset.x*tangent.x+offset.y*tangent.y,across=offset.x*perp.x+offset.y*perp.y;
     F split=.21f*speed*G((along+9)/14)*G((abs(across)-6)/6);
     forced=forced+perp*(split*(across<0?-1.f:1.f));
    }
   }
   V old=vel[y][x],s=stress[y][x];
   V v=old*.925f+forced*.075f-s*(.00097f+.0083f*windowed(.00,.16,.4,.68,age));
   s=s*.981f+v;
   V dp=(forced*.63f+v*.37f)*(1-grip)+delta*grip;
   if(abs(rec.amount)>.00001f){
    V q=coord-rec.point;
    F along=q.x*rec.normal.x+q.y*rec.normal.y,across=q.x*rec.normal.y-q.y*rec.normal.x;
    F factor=G((along+3)/34.f)*G(across/17.f);
    V elastic=rec.normal*(rec.amount*factor);
    dp=dp-elastic;
    s=s-elastic*.66f;
   }
   vel[y][x]=v;stress[y][x]=s;
   energy[y][x]=energy[y][x]*.94f+.06f*min(dp.norm(),3.f);
   if(abs(dp.x)+abs(dp.y)<.00008f)buffer[y][x]=dye[y][x];
   else buffer[y][x]=lookup(dye,x-dp.x,y-dp.y);
  }
 };
 int mid=(y0+y1)/2;
 thread worker(segment,y0,mid);segment(mid,y1);worker.join();
 for(int y=y0;y<y1;y++)copy(buffer[y]+x0,buffer[y]+x1,dye[y]+x0);
}
inline V localOffset(V xy,F t){
 V rel=lookup(stress,xy.x+OX,xy.y+OY);
 F mag=rel.norm();return rel*(-.69f/(1+mag*.035f)*S(26.4f,25.f,t));
}
inline V projection(V a,F z,Cam c){return{640+(a.x-c.focus.x)*c.scale,360+((a.y-c.focus.y)*c.si-c.co*z)*c.scale};}
