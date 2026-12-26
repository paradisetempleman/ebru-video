// Surface pigment is a 2D cloud of material parcels with two independent
// concentrations (ochre and pale mica). Deposition conserves optical mass.
namespace foil {
struct Cell{
 F amber,pearl,blue,depth;
 Cell operator+(Cell b)const{return {amber+b.amber,pearl+b.pearl,blue+b.blue,depth+b.depth};}
 Cell operator*(F x)const{return {amber*x,pearl*x,blue*x,depth*x};}
};
struct Drop{V p,home,v;Cell dye; F span,slip,free,cut,link,stretch=0,detach=0,grain=0;};
static vector<Drop> bath;
static constexpr int W=1350,H=488;
static constexpr float res=3;
static Cell plate[H][W],tmp[H][W];
static F stats[12];
inline F bell(F y,F center,F r){return G((y-center)/r);}
static void begin(){
 if(!bath.empty()){
  for(auto&d:bath){d.p=d.home;d.v={};d.free=0;d.stretch=d.detach=0;}
  return;
 }
 for(int i=0;i<1040;i++){
  F x=i*.39f;
  F width=1.2f+2.16f*bell(x,174,46)+5.2f*bell(x,89,35)+13.5f*bell(x,147,35)+4.6f*bell(x,189,20)+5*bell(x,262,49)+7*bell(x,318,34);
  F angle=sin(.062f*x+.81f)+.63f*cos(.088f*x);
  F center=seamY(x)+1.65f*angle;
  for(int j=-73;j<=73;j++){
   F y=j*.39f;
   F q=x+.083f*rnd(i,j),s=y+.09f*rnd(i+33,j);
   F curl=bell(q,121,23)*bell(s,-3,13)*1.29f-bell(q,277,28)*bell(s,1,14)*1.18f;
   F norm=s/width;
   F n=noise(q*.037f+.041f*s,.094f*s)+.21f*noise(.093f*q,.23f*s);
   F f=norm+.07f*sin(.24f*x+.12f*s)+.16f*sin(.074f*q+norm*2+angle)+.105f*n+.052f*sin(.172f*q+norm*2.78f);
   f+=curl*(.42f*sin(.064f*q+.19f*s)+.32f*cos(.091f*q-.26f*s));
   F fold=bell(x,151,49)*(.29f*sinf(.105f*x+.04f*y+norm*3.7f)+.091f*noise(x*.13f,3.4f*norm));
   f+=fold;
   F weave=sinf(20*f+.032f*q+1.34f*n);
   F comb=sin(36*f+.06f*q-.38f*angle);
   F mask=S(8,88,q)*S(406,304,q)*S(1.69f,.67f,abs(norm));
   F oil=.37f+.3f*cos(9*f+.028f*q+.64f*angle)+.17f*sin(15.4f*f+.012f*q);
   F a=.74f*G(f/.79f)+.39f*G((f+.52f)/.25f);
   F foldlight=bell(f,.14f*sin(.056f*x)-.29f,.122f)*G((q-158)/64);
   a*=1-.66f*foldlight;
   F pearl=.83f*foldlight+bell(f,-.81f+.11f*angle,.092f)+.63f*bell(f,.47f+.14f*sin(.037f*q),.127f)+.6f*bell(f,-.21f+.11f*n,.065f);
   F blue=G((f-.95f)/.31f)+.65f*bell(f,-.57f+.26f*cos(.047f*q),.095f);
   F shimmer=.19f*noise(x*.24f,y*.42f)+.21f*noise(.14f*x+.32f*s,.36f*s);
   F mass=mask*(.2f+sat(.71f+shimmer))*.6084f;
   Cell color{mass*a*(.58f+oil)*sat(.61f+.47f*weave+.15f*comb),mass*(pearl+.36f*S(.75f,1,comb)*a),mass*(blue*.86f+.37f*S(-.1f,-.88f,weave)*a),mass*(oil+.35f)*a};
   if(color.amber+color.pearl+color.blue<.006f)continue;
   V p={q,center+s};
   F split=177.6f+3.42f*sin(y*.37f+n*.34f)+.47f*y;
   F b=q-split;
   F phase=sat(.47f+.31f*f+.154f*sin(f*6+.9f)+.113f*n);
   F capillary=sat(.27f+.4f*weave+.18f*n+.31f*cosf(6*f));
   F viscosity=sat(.29f+.56f*color.amber+.34f*color.pearl+.15f*n);
   F limit=.774f+.229f*phase+.047f*n+.083f*capillary+.088f*viscosity;
   F stay=G(b/(b<0?28.f:18.f))*G(norm*.85f);
   bath.push_back({p,p,{},color,b,phase,0,limit,stay,0,0,capillary});
  }
 }
}
// Advect the small surface scales in the direction of the measured
// bath velocity. Curl of a scalar potential adds lateral shear without
// injecting volume into the lake.
inline V drift(V p,F t){
 F h=t-35;
 F x=p.x-6.5f*h,y=p.y+2.1f*h;
 F a=.067f*x+.033f*y+.24f*h,b=.039f*x-.089f*y+.61f*h;
 V base{4.1f+3.3f*cosf(a)-5.34f*cosf(b),-1.45f-6.7f*cosf(a)-2.34f*cosf(b)};
 V d=p-V{189+7*h,688-3.5f*h},e=p-V{158-4*h,676+3*h};
 return base+V{d.y,-d.x}*(1.15f*G(d.length()/23))+V{-e.y,e.x}*(.76f*G(e.length()/21));
}
// Exchange momentum in a sparse area around the pole, using
// bilinear scatter/gather only between droplets still sharing a film.
struct Bin {V momentum; F weight;};
static Bin bins[92][135];
inline V cell(V p){return (p-V{50,585})*.49f;}
inline void exchange(V p,V v,F mass){
 V q=cell(p);int i=q.x,j=q.y;if(i<1||j<1||i>=133||j>=90)return;
 F x=q.x-i,y=q.y-j;
 auto give=[&](int a,int b,F f){
  auto &n=bins[b][a];n.weight+=f*mass;n.momentum=n.momentum+v*(f*mass);
 };
 give(i,j,(1-x)*(1-y));give(i+1,j,x*(1-y));give(i,j+1,(1-x)*y);give(i+1,j+1,x*y);
}
inline V shared(V p,V v){
 V q=cell(p);int i=q.x,j=q.y;if(i<1||j<1||i>=133||j>=90)return v;
 F x=q.x-i,y=q.y-j;
 auto a=[&](int k,int l){auto &n=bins[l][k];return (n.momentum+v*.23f)*(1/(n.weight+.23f));};
 return (a(i,j)*(1-x)+a(i+1,j)*x)*(1-y)+(a(i,j+1)*(1-x)+a(i+1,j+1)*x)*y;
}
// Resolve film pressure from the deposited mass field. Compressing
// the film against the pole spreads it along the free meniscus.
static V transfer[92][135];
void pressure(){
 for(int j=3;j<89;j++)for(int i=3;i<132;i++){
  auto rho=[&](int u,int v){return bins[j+v][i+u].weight;};
  F w=rho(0,0);
  V grad{rho(1,0)-rho(-1,0),rho(0,1)-rho(0,-1)};
  V longgrad{rho(2,0)-rho(-2,0),rho(0,2)-rho(0,-2)};
  F k=(.20f-S(4.4f,17.f,w)*1.3f)/(.47f*w+3.44f);
  transfer[j][i]=grad*k+longgrad*(.065f/(2+w));
 }
}
V capillary(V p){
 V q=cell(p);int i=q.x,j=q.y;
 if(i<3||j<3||i>=131||j>=88)return {};
 F x=q.x-i,y=q.y-j;
 return (transfer[j][i]*(1-x)+transfer[j][i+1]*x)*(1-y)+(transfer[j+1][i]*(1-x)+transfer[j+1][i+1]*x)*y;
}
static void step(F t){
 constexpr F dt=1.f/120;
 if(t<32.5f)return;
 F age=t-34.15f;
 V tip=poleWorld(t),change=tip-poleWorld(34.15f);
 F engage=S(-.017f,.143f,age);
 if(age>-.2f){
  fill_n(&bins[0][0],135*92,Bin{});
  for(auto&d:bath)if(abs(d.span)<91)exchange(d.p,d.v,.065f+d.dye.amber+d.dye.pearl);
  pressure();
 }
 V poleV=(tip-poleWorld(t-.0083333f))*120;
 for(auto&d:bath){
  F r=d.span;
  if(abs(r)>130)continue;
  V motion=pool::at(d.p).v;
  V vel=drift(d.p,t)*.74f+motion*.85f;
  V cap=age>-.19f?capillary(d.p):V{};
  F g=G(r/65);
  F factor=G(r/(2.57f+3.27f*d.grain+1.9f*d.slip));
  F distance=(d.p-d.home).length();
  F tension=(d.p-tip).length();
  F load=sat((distance+.29f*tension)/(18.f+.63f*abs(r)));
  d.stretch+=dt*load*engage;
  F phase=.065f*noise(.073f*d.home.x,.263f*d.home.y)+.182f*d.link*(-tanhf(r/4));
  F neck=sat(.039f*distance)*S(11,1,abs(r));
  F speed=abs(dot(unit(tip-d.home),poleV-d.v));
  F lipid=G((d.slip-.67f)/.086f);
  F filament=G((d.slip-.28f+.026f*noise(.13f*d.home.x,d.home.y*.33f))/.073f)*G(r/23.f);
  F flowStress=sat((d.v-shared(d.p,d.v)).length()*.137f);
  F yield=min(1.072f,d.cut+phase-.165f*d.stretch+.035f*d.link-.061f*neck*S(5,43,speed)+.132f*lipid+.043f*filament-.069f*flowStress+.025f*noise(d.home.x*.37f,d.home.y*.82f));

  // Neighbouring layers unzip according to their local adhesion. The
  // final two narrow seams carry tension while the rest slides past.
  F tail=G(r/27);
  F bridge=G((d.slip-.54f-.036f*noise(.12f*d.home.x,d.home.y*.16f))/.102f);
  F leader=max(lipid*.83f,max(bridge,filament*.86f));
  F hold=tail*S(.29f,.72f,leader);
  yield=lerp(yield,1.050f+.023f*d.grain-.029f*flowStress,hold);
  if(!d.detach && age>yield)d.detach=t;
  F dropTime=d.detach?t-d.detach:-1.f;
  F s=r<0?-1:1;
  F recoil=S(-.018f,(s>0?.142f:.209f)+.092f*d.grain+.103f*d.slip,dropTime);
  F cling=engage*(1-S(.0f,.071f+.065f*d.slip+.014f*lipid+.025f*filament,dropTime));
  F reach=(s<0?34.f:20.f)+d.grain*9.4f-3.1f+lipid*6.14f;
  F ribbon=sin(10*d.slip+.045f*r+.35f*d.grain);
  F keep=G(r/reach)*(.64f+.31f*d.slip+.186f*ribbon+.12f*d.grain+.272f*lipid);
  F finger=G((d.slip-.375f)/.095f);
  keep*=1-.55f*finger*G((r+14)/21);
  keep*=.95f+.18f*bridge;
  F strands=S(.08f,.86f,age);
  keep=lerp(keep,1.f,sat(.88f*hold));
  if(age>-.2f&&abs(r)<86){
   V avg=shared(d.p,d.v);
   d.v=d.v+(avg-d.v)*(.17f+.067f*d.link);
  }
  V shear{-.83f*change.y,.47f*change.x};
  V goal=d.home+(change+shear*(.67f*d.slip-.34f-.116f*filament))*(keep*cling);
  // Draw the narrow floating skins from their undisturbed positions
  // into a stretched map, anchored at the actual meniscus.
  V edge0=tip-d.home;
  F arc=sat(1-abs(r)/(s<0?55:36));
  F veil=S(.15f,.78f,leader)*arc*strands;
  V crossSlip={-.58f*edge0.y,.67f*edge0.x};
  V ligament=d.home+(change+crossSlip*((.5f-d.slip)*1.02f+.04f*ribbon))*(arc*arc*cling);
  ligament=ligament+(tip-ligament)*(G(r/10)*cling);
  goal=goal+(ligament-goal)*veil;
  F ad=1;
  if(dropTime>0){
   F f=G(r/54.f);
   F curl=expf(-dropTime*1.53f);
   F film=sat(.396f+.44f*noise(.12f*d.home.x,.24f*d.home.y)+.19f*d.grain+.18f*ribbon);
   if(!d.free){
    d.free=G(r/(5.36f+film*6.7f))*(.22f+.77f*film+.24f*filament)*(1-.43f*hold);
    d.v=d.v+(unit(d.home-d.p)*(20+21*d.grain)+cap*3.2f)*G(r/18.f);
   }
   F residual=S(.075f,.46f,d.free);
   F skew=sin(d.slip*8.46f+.086f*r);
   F pressure=((s<0?36:40)+11.26f*curl+4.8f*d.grain-5.21f*lipid)*f;
   V part={s*pressure,(s<0?2.7f:12.f)*f};
   V tongue{4.36f*ribbon+6*skew,5*skew+9*ribbon+2*noise(d.home.x*.07f,d.home.y*.17f)};
   V flow=vel*(.4f+.7f*d.grain);
   goal=goal+(part+(tongue+flow)*G(r/28.f))*recoil;
   ad=(1-residual)*(1-.87f*S(.22f,.82f,dropTime)*S(.012f,.41f,residual));
   if(residual>.005f){
    // Once released, use the local film, its neighbouring velocity and
    // the water moving away from both faces of the pole.
    // The released film samples the bath current and wake. Respect its
    // velocity at separation instead of animating a trail between endpoints.
    V micro{noise(.11f*d.p.x-.35f*t,.078f*d.p.y+.29f*t),noise(.069f*d.p.x+.42f*t,.11f*d.p.y-.17f*t)};
    V delta=tip-d.p;
    V shear=V{delta.y,-delta.x}*(G(delta.length()/15)*.63f*poleWet(t));
    V curlFlow=V{delta.y,-delta.x}*(G(delta.length()/29)*1.57f*S(.83f,.04f,dropTime));
    Wave ww=slopes(d.p);
    V pullWave={36*ww.x+ww.h*1.89f,38*ww.y-.36f*ww.h};
    V carry=vel*(1.15f+.41f*d.slip)+micro*3.71f+shear+cap*2.39f+pullWave+curlFlow+
      V{poleV.x*.24f, -3.62f}*(G(delta.length()/20)*poleWet(t))+
      V{2.87f*s,-1.8f}*(.14f+curl);
    // When the thread leaves the pole, separate motion normal and
    // tangent to the material, and advect detached flecks with the lake.
    F driftWeight=S(.055f,.48f,dropTime);
    V driftAxis=unit(drift(d.p,t)+motion*.87f+pullWave*.26f);
    V neighbour=shared(d.p,d.v);
    V stream=drift(d.p,t)*1.62f+motion*.87f+pullWave*.47f+neighbour*.21f+cap*1.09f;
    V slide=driftAxis*dot(d.v-stream,driftAxis);
    carry=carry*(1-driftWeight)+(stream+slide*.43f)*driftWeight;
    d.v=d.v+(carry-d.v)*(residual*(.029f+.044f*film));
   }
  }
  F force=age<0?18:33.f+8.36f*d.grain;
  // Rupture. Release tension along the elongated direction in response
  // to rapid unloading. A moving tear propagates back through both lobes.
  F back=t-35.208f-abs(r)*.0021f;
  F stress=G(r/32)*S(.858f,1.074f,age);
  if(back>0.f&&stress>.002f){
    F release=S(.0f,.087f+.043f*d.slip,back);
    F spring=G((back-.038f-.024f*d.slip)/(.058f+.011f*d.grain));
    V dir=unit(V{(s<0?-1.f:.887f)+.16f*ribbon,(s<0?-.39f:-.19f)+.44f*sinf(7.25f*d.slip+.073f*r)});
    d.v=d.v+dir*((.53f+.46f*d.grain)*stress*spring*(8.6f+5.1f*leader));
    force+=stress*(34.f*release+45.f*spring);
    cling*=1-release;
    ad=lerp(ad,max(ad,.84f),hold*spring);
  }
  V accel=cap*17.5f+(goal-d.p)*force-d.v*(7.3f+1.36f*d.slip+3.8f*stress*S(0,.17f,back))+vel*(1.56f*g+.21f);
  d.v=d.v+accel*(dt*ad)+cap*(.151f*(1-ad));
  d.p=d.p+d.v*dt;
  // Two retained filaments, one detaching earlier across the wake.
  if(veil>.012f&&age>.03f&&back<0){
   F anchor=G(r/13)*hold*cling;
   d.p=d.p+(ligament-d.p)*(.169f*veil*cling);
   d.p=d.p+(tip-d.p)*(.18f*anchor);
  }
  if(cling>.001f){
   F weight=sat(factor*cling*(.088f+.113f*d.link+.093f*hold));
   d.v=d.v+(poleV-d.v)*(weight*.54f);
   V edge=tip+V{1.23f*s,1.33f*(d.slip-.5f)}*S(.12f,.9f,age);
   d.p=d.p+(edge-d.p)*weight;
  }
 }
}
static void deposit(F t){
 fill_n(&plate[0][0],W*H,Cell{});
 F age=t-34.15f;
 V at=poleWorld(t);
 fill_n(stats,12,0.f);stats[0]=at.x;stats[1]=at.y;
 for(auto&d:bath){
  F a=S(.075f,.43f,d.free);
  F stay=(1-a*S(.43f,2.62f,t-d.detach)*.81f)*(1-.39f*S(.06f,.33f,d.detach?t-d.detach:0)*G(d.span/5.f));
  F x=(d.p.x+16)*res,y=(d.p.y-586)*res;
  int i=x,j=y;if(i<1||i>W-3||j<1||j>H-3)continue;
  F mica=1+a*S(.065f,.34f,t-d.detach)*(1.37f+2.08f*sq(d.grain));
  Cell k=d.dye*(stay*mica);
  F pull=S(.28f,1.06f,age)*G(d.span/48);
  // Thinning is local to the still tethered end. The last elongated rim
  // releases from the wet edge as its centre retracts into the reservoir.
  V rel=d.p-at; F last=S(.85f,1.095f,age)*G(rel.length()/16);
  F core=G((rel.y-.39f*rel.x-.47f*noise(.27f*d.p.x,.4f*d.p.y))/1.36f);
  k=k*(1-.77f*last*(1-core));
  k.pearl+=a*.39f*k.amber;
  k=k*(1+.12f*pull);
  k.amber*=1+.23f*pull;
  if(a>.05f){
   F flicker=noise(.63f*d.home.x,.57f*d.home.y);
   k.pearl+=a*.61f*k.amber*S(-.3f,.65f,flicker);
   k.amber*=1+a*.6f;
  } F u=x-i,v=y-j;
  auto put=[&](int col,int row,F weight){auto&b=plate[row][col];b=b+k*weight;};
  // Deposit a mobile parcel along its local characteristic. Integrate
  // thickness over the footprint instead of adding point sprites.
  if(a<.008f||i<12||i>W-13||j<12||j>H-13){
    put(i,j,(1-u)*(1-v));put(i+1,j,u*(1-v));put(i,j+1,(1-u)*v);put(i+1,j+1,u*v);
  }else{
    V slip=unit(d.v)*(min(9.3f,1.7f+d.v.length()*.32f)*a*S(.016f,.24f,t-d.detach));
    for(int m=-4;m<=4;m++){
     V s=slip*(m*.25f);
     V across={-slip.y,slip.x};
     s=s+across*(.011f*m*m*(d.slip-.4f)*S(.09f,.5f,t-d.detach));
     F xx=x+s.x,yy=y+s.y;int I=xx,J=yy;F A=xx-I,B=yy-J;
     F wt=(5-abs(m))*.04f;
     put(I,J,(1-A)*(1-B)*wt);put(I+1,J,A*(1-B)*wt);
     put(I,J+1,(1-A)*B*wt);put(I+1,J+1,A*B*wt);
    }
  }
  if(abs(d.span)<5){
   stats[2]+=1;
   stats[3]+=(d.p-at).length()<3.1f;
   stats[4]+=(d.detach>0);
   stats[5]+=a*d.v.length();
   stats[6]+=a;stats[7]+=a*d.p.x;stats[8]+=a*d.p.y;stats[9]+=a*sq(d.p.x);stats[10]+=a*sq(d.p.y);stats[11]+=d.stretch;
  }
 }
 for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++){
  Cell*o=plate[j]+i;
  tmp[j][i]=(*o*2+(o[1]+o[-1]))*.25f;
 }
 for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++)
  plate[j][i]=(tmp[j][i]*3+(tmp[j-1][i]+tmp[j+1][i]))*.2f;
}
inline Cell get(F x,F y){
 x=(x+16)*res;y=(y-586)*res;
 int i=x,j=y;if(i<2||j<2||i>W-4||j>H-4)return {};
 F a=x-i,b=y-j;
 return (plate[j][i]*(1-a)+plate[j][i+1]*a)*(1-b)+(plate[j+1][i]*(1-a)+plate[j+1][i+1]*a)*b;
}
inline C over(C col,V p,Wave w,F t){
 if(p.x< -8||p.x>417||p.y<591||p.y>744||t<31.37f)return col;
 F t0=t-34.15f;
 F hold=G((p-poleWorld(t)).length()/14)*poleWet(t);
 F split=G((p.x-190)/54)*S(.73f,1.37f,t0);
 V q=p-V{w.h*1.03f+7.25f*w.x,1.96f*w.h+10.1f*w.y}*(1-hold);
 q=q+V{1.22f*noise(.10f*p.x+.047f*p.y,.082f*p.y+.4f*t),1.72f*noise(.060f*p.x-.3f*t,.071f*p.y)}*split;
 Cell oil=get(q.x,q.y);
 if(split>.008f){
  V v=unit(drift(q,t)+pool::at(q).v*.72f);
  Cell fine=(get(q.x+.63f*v.x,q.y+.63f*v.y)+get(q.x-.63f*v.x,q.y-.63f*v.y))*.5f;
  Cell soft=(get(q.x+1.63f*v.x,q.y+1.63f*v.y)+get(q.x-1.63f*v.x,q.y-1.63f*v.y))*.5f;
  V n{-v.y,v.x};
  F spread=.32f+.55f*S(.59f,.02f,oil.amber+oil.pearl);
  Cell haze=(get(q.x+n.x*spread,q.y+n.y*spread)+get(q.x-n.x*spread,q.y-n.y*spread))*.5f;
  Cell diagonal=(get(q.x+v.x*.87f+n.x*.49f,q.y+v.y*.87f+n.y*.49f)+get(q.x-v.x*.87f-n.x*.49f,q.y-v.y*.87f-n.y*.49f))*.5f;
  oil=oil*(1-.72f*split)+fine*(.29f*split)+soft*(.17f*split)+haze*(.14f*split)+diagonal*(.12f*split);
 }
 F r=oil.amber,b=oil.blue,h=oil.pearl;
 F all=r+b+h;if(all<.002f)return col;
 F shine=sat(.59f-3.45f*w.y+.77f*w.x+.21f*noise(q.x*.09f,q.y*.14f));
 F tr=S(.005f,.37f,all)*.17f+.796f*(1-expf(-2.47f*all));
 F dark=oil.depth/(r+.035f);
 C amber=mix(C{116,62,19},C{243,178,80},sat(.25f+shine*.96f-.13f*dark));
 C glaze=mix(amber,C{14,68,98},sat(b/(b+r+.083f)));
 C bright=mix(C{209,146,68},C{255,233,178},shine);
 C wet=mix(glaze,bright,sat(1.24f*h/(all+.027f)));
 F edge=get(q.x-.65f,q.y+.84f).amber-get(q.x+.64f,q.y-.83f).amber;
 F streak=G((w.y+.044f-.067f*edge)/.037f)*G((w.x+.012f)/.088f);
 wet=wet+C{39,36,24}*(streak*.82f+clamp(edge,-.48f,.48f)*.44f);
 // At rupture the curling bright face turns sunward, first at
 // the pole, then along the separating, low density edges of the film.
 F front=abs(q.x-193)-max(0.f,t-35.243f)*112;
 F active=G((t-35.314f)/.15f)*G(front/20)*G((p.y-694)/39);
 F brightEdge=sat(.40f*abs(edge)+.4f*h+streak*.62f+.11f);
 F pearl=sat((h+.42f*r)/(all+.015f));
 F mica=G((w.x-.13f*edge-.018f)/.039f)*G((w.y+.016f+.02f*edge)/.018f);
 wet=wet+C{46,38,24}*(mica*pearl*sat(.68f+.54f*noise(.96f*q.x,.83f*q.y)));
 F contact=G((p-poleWorld(t)).length()/6.7f)*G((t-35.259f)/.052f);
 // Bright facets travel on the exposed rim rather than flaring over the entire vein.
 F dx=get(q.x+.71f,q.y).pearl-get(q.x-.71f,q.y).pearl;
 F dy=get(q.x,q.y+.71f).pearl-get(q.x,q.y-.71f).pearl;
 F contour=clamp(.59f*edge+.17f*dx-.32f*dy,-.8f,.8f);
 F narrow=G((w.y-.057f*contour+.021f)/.014f)*G((w.x-.018f+.056f*contour)/.053f);
 F raised=G((w.x-.103f*contour)/.04f)*S(.02f,.32f,abs(contour));
 F lip=sat(.18f+.51f*abs(edge)+.49f*narrow+.6f*raised);
 wet=wet+C{48,40,29}*(narrow*.59f+raised*.81f+.53f*contour)+C{-17,-13,-9}*(1-lip);
 F draw=S(34.21f,34.94f,t)*G((p.x-177)/87);
 F ridge=sat(.35f*abs(edge)+narrow*.61f+raised+.31f*streak);
 F glister=G((w.x-.07f*edge-.04f*w.y)/.032f)*G((w.y+.028f*dy+.02f)/.033f);
 wet=wet+C{26,4,-25}*(draw*pearl)+C{109,79,33}*(draw*(.57f*ridge+glister)*pearl);
 wet=wet+C{157,113,59}*(active*(.32f*brightEdge+.94f*lip)*pearl)+C{109,95,58}*contact;
 F amount=sat((tr+.16f*active*S(.04f,.47f,all))*S(31.37f,32.57f,t));
 return mix(col,wet,amount);
}
}
extern "C" void response31(float*out){copy_n(foil::stats,12,out);}
namespace ligature{void step(F t);}
static void history(F t){
 int end=int(roundf(t*120));
 if(!pool::tick||pool::tick>end){
  pool::tick=3720;pool::page=0;
  fill_n(&pool::bath[0][0][0],2*pool::X*pool::Y,pool::Fluid{});
  foil::begin();
 }
 while(pool::tick<end){F h=(++pool::tick)/120.f;pool::advance(h);foil::step(h);ligature::step(h);}
 keel=forwardAt(t);abeam={-keel.y,keel.x};
 if(t>=31.35f)foil::deposit(t);
}
