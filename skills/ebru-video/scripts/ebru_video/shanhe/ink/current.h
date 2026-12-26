// Discretised free surface over the portion of the bath around the rupture.
// No left/right assignment or hard-coded vortex centres.
namespace bathflow {
constexpr int L=246,H=200;constexpr F cell=2.5f;
struct Grid{V uv;F pressure;};
static Grid g[H][L],next[H][L];
static F st[H][L],rho[H][L],tmp[H][L];
inline V grid(V p){return (p-V{609,168})*(1.f/cell);}
inline V velocity(V q){
 q.x=clamp(q.x,1.f,L-2.01f);q.y=clamp(q.y,1.f,H-2.01f);
 int i=q.x,j=q.y;F a=q.x-i,b=q.y-j;
 return (g[j][i].uv*(1-a)+g[j][i+1].uv*a)*(1-b)+(g[j+1][i].uv*(1-a)+g[j+1][i+1].uv*a)*b;
}
void run(int k){
 F age=k*step-17.58f;
 if(k==2532){
  // Streamfunction initialises the irregular residual surface motion.
  for(int j=0;j<H;j++)for(int i=0;i<L;i++){
   F x=609+i*cell,y=168+j*cell;
   st[j][i]=4360*noise(.56f*x+594,.73f*y+245)+142*noise(1.04f*x+221,1.54f*y+288);
  }
  for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
   V w{(st[j+1][i]-st[j-1][i])*.2f,(st[j][i-1]-st[j][i+1])*.2f};
   V d=V{609+i*cell,168+j*cell}-hole;
   F r=d.norm();
   g[j][i]={w*(1.f/(1+w.norm()/117))+d*(29/(r+1)),.24f*G((r-77)/22)-.1f*G((r-51)/19)};
  }
 }
 // Deposit the unsampled dye onto a coarse density field and smooth pressure,
 // leaving the actual pigment free to retain much smaller filaments.
 if(k%3==0){
  fill_n(&rho[0][0],L*H,0.f);
  for(auto &a:pool)if(a.grip<=0){
   V q=grid(a.free);int i=q.x,j=q.y;
   if(i<1||i>=L-2||j<1||j>=H-2)continue;
   F u=q.x-i,v=q.y-j;
   rho[j][i]+=(1-u)*(1-v);rho[j][i+1]+=u*(1-v);
   rho[j+1][i]+=(1-u)*v;rho[j+1][i+1]+=u*v;
  }
  for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++)rho[j][i]=log1pf(rho[j][i]*.042f);
  for(int a=0;a<9;a++){
   for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++)tmp[j][i]=.25f*(rho[j][i-1]+2*rho[j][i]+rho[j][i+1]);
   for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++)rho[j][i]=.25f*(tmp[j-1][i]+2*tmp[j][i]+tmp[j+1][i]);
  }
 }
 // Advect velocity, evolve the depth perturbation and feed surface-pressure
 // gradients back into the liquid. UV is in world units per second.
 F h=step/cell,decay=expf(-.58f*age);
 for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
  auto a=g[j][i],l=g[j][i-1],r=g[j][i+1],u=g[j-1][i],d=g[j+1][i];
  V back=V{F(i),F(j)}-a.uv*h;
  V vel=velocity(back);
  V grad=V{r.pressure-l.pressure,d.pressure-u.pressure}*.2f;
  V mixVel=(l.uv+r.uv+u.uv+d.uv)*.25f-a.uv;
  F div=.2f*(r.uv.x-l.uv.x+d.uv.y-u.uv.y);
  F dz=(l.pressure+r.pressure+u.pressure+d.pressure)*.25f-a.pressure;
  auto &out=next[j][i];
  out.pressure=clamp(a.pressure*.989f-step*div+.26f*dz,-.66f,.66f);
  out.uv=vel*.987f+mixVel*.36f-grad*(step*10300);
  F edge=S(0,14,min(min(i,L-i),min(j,H-j)));
  out.uv=out.uv*edge;
 }
 copy_n(&next[0][0],L*H,&g[0][0]);
 for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
   V grad=V{rho[j][i+1]-rho[j][i-1],rho[j+1][i]-rho[j-1][i]}*.2f;
   V shift{609+i*cell-921,168+j*cell-408};
   F r=shift.norm();
   V swell=shift*(49.f/(41+r));
   // Oblique shear strengthens where the pressure wave crosses the underlying current.
   F channel=noise(609+i*cell+(age*39),391+1.8f*j*cell-21*age);
   V drift=V{-99.f-.72f*shift.y+12*channel,16.f+.43f*shift.x+14*channel};
   V travel=(swell+drift-grad*112.f)*decay+g[j][i].uv*1.09f*S(-.097f,.136f,age);
   tmp[j][i]=travel.x;st[j][i]=travel.y;
 }
}
inline V current(V p){
 V q=grid(p);
 q.x=clamp(q.x,1.f,L-2.01f);q.y=clamp(q.y,1.f,H-2.01f);
 int x=q.x,y=q.y;F u=q.x-x,v=q.y-y;
 auto v0=[](int j,int i){return V{tmp[j][i],st[j][i]};};
 return (v0(y,x)*(1-u)+v0(y,x+1)*u)*(1-v)+(v0(y+1,x)*(1-u)+v0(y+1,x+1)*u)*v;
}
}
