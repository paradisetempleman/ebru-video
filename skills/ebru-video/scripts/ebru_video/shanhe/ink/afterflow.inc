// Wet film in material coordinates. Displacements respond to the local
// velocity relative to the middle of the pool, not to camera motion.
struct WetTip {V move,vel;};
constexpr int R=96;
static WetTip slips[R][R],future[R][R];
static void slipStep(F t){
 const V centerFlow=redCurrent(center);
 F h=t-27.96f;
 for(int j=1;j<R-1;j++)for(int i=1;i<R-1;i++){
  V p{F(i-48),F(j-48)};
  V local=redCurrent(center+p)-centerFlow;
  auto &m=slips[j][i];
  V lap=slips[j][i+1].move+slips[j][i-1].move+slips[j+1][i].move+slips[j-1][i].move-m.move*4.f;
  // Retain the tail of the two original vortices in the water.
  V a=p-V{-8,6},b=p-V{13,-12};
  F eddy=G((h-.42f)/.39f)-.51f*G((h-.99f)/.36f);
  V flow=local*1.45f+(V{-a.y,a.x}*G(a.norm()/18)-V{-b.y,b.x}*G(b.norm()/14))*(.145f*eddy);
  V v=m.vel+(flow*33.f-m.move*28.f-m.vel*6.7f+lap*46.f)*(1.f/24);
  future[j][i]={m.move+v*(1.f/24),v};
 }
 copy_n(&future[0][0],R*R,&slips[0][0]);
}
inline V floatAt(V p){
 F x=clamp(p.x+48,1.f,93.99f),y=clamp(p.y+48,1.f,93.99f);
 int i=x,j=y;F u=x-i,v=y-j;
 return (slips[j][i].move*(1-u)+slips[j][i+1].move*u)*(1-v)
       +(slips[j+1][i].move*(1-u)+slips[j+1][i+1].move*u)*v;
}
static double branched,adhesion,span,spill;
extern "C" void silkStats(double *out){
 out[0]=branched;out[1]=adhesion;out[2]=span;out[3]=spill;
}
