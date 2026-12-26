namespace ligature{
// Trace wet contact continuously at the same 120 Hz as the wake.
// Adjacent parcels share momentum until a neck loses its carrying area.
struct Node{V p,v;F neck;};
constexpr int N=41;
static Node a[3][N];static int last=-1;
static int cut[3];
static F released[3];
inline void step(F t){
 if(t<35.002f||t>36.49f)return;
 V pin=poleWorld(min(35.357f,t));
 F dt=1.f/120;
 for(int k=0;k<3;k++){
  auto s=a[k];Node b[N];
  F offset=k==0?-1.45f:k==1?.03f:1.32f;
  V anchor=poleWorld(35.27f)+V{-26.5f-2.42f*k,-17.8f+offset};
  V axis=unit(pin-anchor);
  if(last<0){
   cut[k]=N;released[k]=0;
   for(int i=0;i<N;i++){
    F u=i/(N-1.f);V p=anchor*(1-u)+pin*u;
    s[i]={p+V{-axis.y,axis.x}*(offset*4*u*(1-u)),{},1};
   }
  }
  F most=1e6;int thin=25;
  for(int i=0;i<N;i++){
   F u=i/(N-1.f);auto n=s[i];
   V d=n.p;
   V across={-axis.y,axis.x};
   V wake=pool::at(d).v*.83f+foil::drift(d,t)*1.16f;
   V flow=foil::shared(d,wake);
   Wave w=slopes(d);
   V through=flow*.42f+wake*.58f+V{7*w.x,11*w.y};
   V accel=(through-n.v)*8.4f;
   F stretch=0;
   for(int j:{i-1,i+1}){
    if(j<0||j>=N||max(i,j)==cut[k])continue;
    V q=s[j].p-d;F len=q.length();
    F strain=len-(.48f+.051f*k);
    accel=accel+unit(q)*(max(-.08f,strain)*970)+(s[j].v-n.v)*18.f;
    stretch+=max(strain,0.f);
   }
   F fibre=noise(.12f*i+6.6f*k,.14f*k+.6f);
   F rest=sat(1.06f-.31f*stretch+.32f*fibre-.17f*S(35.17f,35.31f,t)*u);
   n.neck+=(rest-n.neck)*.19f;
   if(i>18&&i<35&&n.neck<most){most=n.neck;thin=i;}
   if(cut[k]>=N){
    V guide=anchor*(1-u)+pin*u+across*((offset*.8f+fibre*.43f)*4*u*(1-u));
    accel=accel+(guide-d)*(146.f+190.f*u*u);
   }else{
    F age=t-released[k];F side=i>=cut[k]?1.f:-1.f;
    F tension=G((i-cut[k]+.5f)/9.f)*expf(-age*11);
    accel=accel+axis*(side*tension*(640.f+92*k))+across*(offset*71.f*tension);
   }
   n.v=n.v+accel*dt;
   n.p=d+n.v*dt;
   if(i==N-1&&t<35.36f&&cut[k]==N)n.p=pin;
   b[i]=n;
  }
  if(cut[k]==N&&t>=35.276f+(k==1?.073f:k==2?.115f:0.f)+.025f*most){
    cut[k]=thin;released[k]=t;
  }
  copy_n(b,N,s);
 }
 last=1;
}

// Transfer the stretched pigment into the amber/pearl bath before the light calculation.
void settle(F t){
 if(t<35.03f||t>36.37f)return;
 for(int k=0;k<3;k++){
  F age=released[k]?t-released[k]:0;
  auto s=a[k];
  for(int i=1;i<N;i++){
   if(i==cut[k])continue;
   V d=s[i].p-s[i-1].p;F length=d.length(),u=i/40.f;
   F jitter=noise(.167f*i+.5f*k,1.4f*k+.1f);
   F wt=S(35.046f,35.24f,t)*S(.471f+.067f*k+.186f*jitter,.035f,age)*S(2.85f,1.06f,length);
   F attachment=S(0,13,i)*(.62f+.31f*jitter+.08f*k);
   if(wt<.004f)continue;
   F area=(.11f+.92f*s[i].neck)/sqrtf(.53f+length);
   V normal=unit(V{-d.y,d.x});
   int count=clamp(int(ceilf(length*4)),1,25);
   for(int j=0;j<count;j++){
    V p=s[i-1].p+d*((j+.5f)/count);
    V v=foil::drift(p,t)+pool::at(p).v;
    V q=p+normal*(jitter*.67f)+v*(.024f+.24f*age);
    F x=(q.x+16)*3,y=(q.y-586)*3;
    int l=x,h=y;if(l<6||l>1341||h<6||h>480)continue;
    F radius=1.06f+.99f*area+.84f*abs(jitter);
    F mass=.093f*area*wt*attachment*(.62f+.55f*u);
    for(int yy=h-5;yy<=h+5;yy++)for(int xx=l-5;xx<=l+5;xx++){
     V dist{xx-x,yy-y};
     F side=dot(dist,normal);
     F a=mass*G(dist.length()/radius);
     F cream=(.29f+.52f*G((side+.54f*radius)/.72f))*(.84f+.31f*jitter);
     auto &ink=foil::plate[yy][xx];
     ink=ink+foil::Cell{a,a*cream,.024f*a,a*.34f};
    }
   }
  }
 }
}
}
