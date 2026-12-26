constexpr int DX=1270,DY=1510;
struct Wet{F mass,fresh,trace,grain;};
static Wet bed[DY][DX];
extern "C" void loadText(Dot* points,int count,B*stamp){inkDots=points;dotCount=count;redseal=stamp;}
inline void deliver(V at,F amt,F fresh,F thread,F dye=0){
 F x=(at.x-625)*2.125f,y=at.y*2.125f;
 if(x<1||y<1||x>=DX-2||y>=DY-2)return;
 int i=x,j=y;F u=x-i,v=y-j;
 auto add=[&](Wet &w,F a){w.mass+=a*amt;w.fresh+=a*fresh*amt;w.trace+=a*thread;w.grain+=a*amt*dye;};
 add(bed[j][i],(1-u)*(1-v));add(bed[j][i+1],u*(1-v));
 add(bed[j+1][i],(1-u)*v);add(bed[j+1][i+1],u*v);
}
void stepWriting(int frame){
 static bool dry=false;if(frame<439||dry)return;
 if(frame>=666)dry=true;
 F t=frame/24.f;
 fill(&bed[0][0],&bed[0][0]+DX*DY,Wet{});
 for(int i=0;i<dotCount;i++){
  auto &d=inkDots[i];F a=t-d.birth;if(a<0)break;
  if(d.group==0)continue;
  V p=d.target;
  if(a<.61f){
   V r=d.target-d.tip;
   F stretch=.023f*noise(d.tip.x*.93f,d.tip.y*.63f);
   F u=a/(.067f+stretch+.0108f*d.distance);
   F spring=(1+u*3.4f)*expf(-3.4f*u)*cosf(u*2.84f);
   F curl=.63f*sinf(3.1f*u)*expf(-2.01f*u);
   p=d.tip+r*(1-spring)+V{-r.y,r.x}*curl;
   V s=lookup(stress,p.x+OX,p.y+OY);
   p=p+s*(.31f*S(.55f,.07f,a)*S(0,.032f,a)/(1+.04f*s.norm()));
  }
  // Mineral ribbons travel with the pigment, including on the recoil.
  F grain=0;
  if(d.distance>.1f){
   F bend=noise(.61f*d.tip.x+38,.73f*d.tip.y)+.4f*noise(1.4f*d.target.x,1.3f*d.target.y);
   F sheet=noise(.39f*d.target.x+51,.35f*d.target.y)+.48f*noise(1.3f*d.target.y,1.6f*d.target.x);
   F b=d.distance*(1+.134f*sheet)+2.23f*bend+.38f*sin(d.birth*9.5f)+1.32f*sheet;
   grain=.88f*G((b-2.05f)/.31f)+.51f*G((b-4.9f)/.57f)+.75f*G((b-8.38f)/.48f)+.58f*G((b-9.44f)/.22f);
   grain*=.21f+.93f*S(-.39f,.53f,sheet+.23f*bend);
  }
  deliver(p,.755f*d.amount,S(.54f,.016f,a),0,grain);
 }
 // The same parcels collected at the lamp are now metered into the first stroke.
 lake::drawn=0;
 for(auto atom:lake::carried){
  auto &q=*atom;
  F elapsed=t-q.feed;
  if(elapsed<0)break;
  ++lake::drawn;
  auto &d=inkDots[q.slot];
  V ramp=d.target-d.tip;
  F A=elapsed/(.073f+.0064f*d.distance+.00098f*(d.tip-q.p).norm());
  F swelling=(1+3.7f*A)*expf(-3.7f*A)*cosf(1.69f*A);
  F side=.205f*sinf(2.42f*A)*expf(-2.3f*A);
  V rest=d.target-q.p;
  V p=q.p+rest*(1-swelling)+V{-ramp.y,ramp.x}*side;
  V st=lookup(stress,p.x+OX,p.y+OY);
  p=p+st*(.18f*S(.45f,.04f,elapsed)*S(0,.038f,elapsed)/(1+.033f*st.norm()));
  F across=ramp.y+.25f*ramp.x;
  F flow=across+.65f*sinf((d.target.x-950)*.055f)+q.shade*.31f;
  F vein=.81f*G((flow+3.55f)/.79f)+.44f*G((flow-4.9f)/.44f)+.38f*G((flow-.6f)/1.21f);
  deliver(p,.85f*q.film,S(.59f,.028f,elapsed),0,.24f*q.shade+1.02f*vein+.12f*q.copper);
 }
 #include "smooth.inc"
 // A pair of fine, wet streamers follows the moving point. Lift cuts both.
 for(int i=frame*6;i>frame*6-47;i--){
  auto b=path[i],a=path[i-1];if(i<2640||a.contact<.69f||b.contact<.69f)continue;
  V r=b.pos-a.pos;F L=r.norm();int N=max(1,int(L*3.3f));
  V nor=V{-r.y,r.x}*(1/(L+.001f));
  for(int k=0;k<N;k++){
   F u=F(k)/N,age=(frame*6-i+1-u)*step;
   F strength=b.contact*S(.311f,.006f,age);
   V p=a.pos+r*u;
   F w=2.48f*sinf(15*age)*b.contact*(.81f+.69f*noise(p.x,p.y));
   V delta=lookup(stress,p.x+OX,p.y+OY);
   p=p+delta*(.21f*S(0,.084f,age)/(1+.023f*delta.norm()));
   for(int j=-3;j<4;j++)deliver(p+nor*(.4f*j*strength+w*.55f),0,0,strength*.76f);
   deliver(p-nor*(w*1.64f),0,0,strength*.93f);
  }
 }
}
inline Wet pick(V p){
 F x=(p.x-625)*2.125f,y=p.y*2.125f;
 if(x<1||y<1||x>=DX-2||y>=DY-2)return {};
 int i=x,j=y;F u=x-i,v=y-j;
 auto lerp=[](Wet l,Wet h,F r){return Wet{l.mass+r*(h.mass-l.mass),l.fresh+r*(h.fresh-l.fresh),l.trace+r*(h.trace-l.trace),l.grain+r*(h.grain-l.grain)};};
 return lerp(lerp(bed[j][i],bed[j][i+1],u),lerp(bed[j+1][i],bed[j+1][i+1],u),v);
}
inline F letterHeight(V p){
 Wet a=pick(p);return .34f*sat(a.mass)+.43f*sat(a.fresh)+.3f*sat(a.trace);
}
inline C writeInk(C c,V q,F t,F n,F grain){
 if(t<17.34f||q.x<610)return c;
 V tip=path[int(roundf(t*144))].pos;
 Wet a=pick(q+V{.105f*grain,.083f*grain});
 if(a.mass+a.trace>.001f){
  F warm=sat(a.fresh/(a.mass+.03f)),wet=sat(a.mass*1.067f);
  F marbling=veins(q.x*.029f+.071f*n,q.y*.026f+.036f*grain,n*.68f+warm*.52f);
  F filament=G((marbling+.16f)/.153f);
  F swirl=marbling*3+q.y*.19f+n*.54f+warm*.5f;
  if(q.y<125 && q.x>917){
   F k=q.y+.246f*(q.x-944)-87+.47f*n;
   filament=G((k+1.3f)/.76f)+.63f*G((k-4.1f)/.53f);
   swirl=.54f*k+.46f*n;
  }
  F silk=G((sinf(swirl)-.983f)/.109f);
  C dye=mix(C{7,17,24},C{31,56,58},sat(.33f+.32f*n+.16f*grain+.19f*marbling));
  dye=dye+C{49,91,100}*((.21f+.42f*warm)*filament+.11f*warm+(.09f+.17f*warm)*silk);
  dye=mix(dye,gold,.19f*warm*G((a.mass-.64f)/.18f)*G((marbling-.8f)/.26f));
  F line=sat(a.grain/(a.mass+.017f));
  dye=dye+C{95,142,143}*(line*(.235f+.78f*warm));
  dye=mix(dye,C{150,187,179},warm*.18f*G((a.mass-.53f)/.13f));
  c=mix(c,dye,sat(wet+.91f*sat(a.trace)));
 }
 #include "imprint.inc"
