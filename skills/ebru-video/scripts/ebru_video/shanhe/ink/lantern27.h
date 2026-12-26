// A local 2D surface in bath coordinates. Momentum is transported at 144Hz.
// Pressure relief, viscous diffusion and curvature of the loaded interface
// all influence the paths of the red/gold parcels.
namespace floatLamp {
constexpr int L=172, H=186;
constexpr V origin{750,204};
static V velocity[H][L], temp[H][L], travel[H][L], drift[H][L];
static F ink[H][L],massNext[H][L],pressure[H][L],work[H][L],diver[H][L],mu[H][L];
static int tick=1740;
inline C foldInk(C col,F x,F y,F t){
 if(abs(x)>86||abs(y)>87)return col;
 F d=S(13.73f,15.89f,t)*S(16.86f,16.686f,t);
 F phase=.17f*sin(.093f*y-.71f*t)+.12f*noise(x*.19f+13,y*.14f+2);
 F w=x-11+.22f*y+6.4f*sinf(.086f*y+.84f+.97f*phase+.48f*(t-15))+.92f*sinf(.158f*y+.73f*phase);
 F shadow=G((y+6)/40);
 F fluid=.31f*G(w/2.65f)+.26f*G((w-4.9f-.07f*y)/1.7f)+.32f*G((w+6+phase*7)/.96f);
 F rim=G((w+2.6f)/.72f)*shadow;
 C dye=mix(C{17,25,36},C{66,18,20},S(-25,28,y));
 return mix(col,dye,d*shadow*(fluid+.158f*G(w/17)))+C{68,72,48}*(d*rim);
}
inline V point(int i,int j){return origin+V{2.f*i,2.f*j};}
template<class T> inline T sampleAt(T (&f)[H][L],F u,F v){
 u=clamp(u,0.f,L-1.01f);v=clamp(v,0.f,H-1.01f);
 int x=u,y=v;F a=u-x,b=v-y;
 return (f[y][x]*(1-a)+f[y][x+1]*a)*(1-b)+(f[y+1][x]*(1-a)+f[y+1][x+1]*a)*b;
}
inline V along(V p){
 return sampleAt(travel,(p.x-origin.x)*.5f,(p.y-origin.y)*.5f);
}
static void advancePool(int k){
 F t=k*step;Key key=path[k];V tip=key.pos;
 V push=tip-path[k-1].pos;
 F contact=key.contact*S(12.23f,12.4f,t)*S(15.09f,14.96f,t);
 F spill=windowed(12.398f,12.50f,12.94f,13.35f,t);
 F drag=windowed(14.23f,14.48f,14.94f,15.08f,t);
 for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
   V v=velocity[j][i];
   F u=i-.5f*v.x,w=j-.5f*v.y;
   F a=sampleAt(ink,u,w);
   V pos=point(i,j),delta=pos-tip;
   F d2=sq(delta.x)+sq(delta.y);
   F stick=expf(-d2/154.f)*contact;
   F lap=ink[j][i-1]+ink[j][i+1]+ink[j-1][i]+ink[j+1][i]-4*ink[j][i];
   F source=expf(-d2/380.f)*spill;
   a=sat(.9992f*a+.056f*lap+.23f*source+.068f*drag*stick);
   massNext[j][i]=a;
   mu[j][i]=.48f*a*(1-a)*(1-2*a)-.82f*lap;
   V adv=sampleAt(velocity,u,w);
   V visc=velocity[j][i-1]+velocity[j][i+1]+velocity[j-1][i]+velocity[j+1][i]-v*4;
   V p=pos-V{922,360};F r=sq(p.x/91.f)+sq(p.y/72.f);
   V out=p*(.014f*spill*expf(-r)*.51f);
   V stir=V{-p.y,p.x}*(.0057f*spill*expf(-r));
   V pull=(push-adv)*(.19f*stick);
   V force=adv*.9735f+visc*(.064f+.029f*a)+pull+out+stir;
   temp[j][i]=force*(1/(1+.029f*force.norm()));
 }
 for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
   F d=(temp[j][i+1].x-temp[j][i-1].x+temp[j+1][i].y-temp[j-1][i].y)*.5f;
   diver[j][i]=d;pressure[j][i]*=.66f;
 }
 for(int iter=0;iter<8;iter++){
   for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++)
    work[j][i]=(pressure[j][i-1]+pressure[j][i+1]+pressure[j-1][i]+pressure[j+1][i]-diver[j][i])*.25f;
   swap(pressure,work);
 }
 for(int j=1;j<H-1;j++)for(int i=1;i<L-1;i++){
   V grad{pressure[j][i+1]-pressure[j][i-1],pressure[j+1][i]-pressure[j-1][i]};
   V tension{mu[j][i-1]-mu[j][i+1],mu[j-1][i]-mu[j+1][i]};
   ink[j][i]=massNext[j][i];
   V v=temp[j][i]-grad*.45f+tension*(.16f*ink[j][i]);
   velocity[j][i]=v;
   V rem=sampleAt(travel,i-.5f*v.x,j-.5f*v.y);
   drift[j][i]=rem*(.972f-.014f*S(14.52f,15.19f,t))+v;
 }
 copy_n(&drift[0][0],L*H,&travel[0][0]);
}
inline void prepare(int frame){
 if(frame<291||frame>=399)return;
 while(tick<frame*6)advancePool(++tick);
}
inline F lift(F t){
 return S(13.06f,14.69f,t)+.049f*G((t-14.51f)/.23f)-.022f*G((t-14.91f)/.24f);
}
inline F height(V p,F t){
 V d=p-V{922,360};
 if(abs(d.x)>160||abs(d.y)>125)return 0;
 F rise=lift(t),r2=sq(d.x/117)+sq(d.y/91);
 F bulge=49.6f*rise*powf(sat(1-r2),1.116f);
 F val=sampleAt(ink,.5f*(p.x-origin.x),.5f*(p.y-origin.y));
 F ribs=1.62f*rise*cosf(d.x*.182f*(1+.46f*sq(d.y/94)))*S(1,.64f,r2);
 F soften=S(158,120,abs(d.x))*S(123,85,abs(d.y));
 return bulge+ribs+1.36f*soften*val*(1-rise);
}
}
