// The red mask supplies material and its eventual address, never the opacity
// of a composited image. Particles pass through volume and film continuously.
inline V redCurrent(V);
namespace vermilion {
constexpr int N=560;
constexpr F scale=3.15f;
constexpr V center{964,645};

struct Grain {V dest;F rho,phi,load,arrival,silk,eddy,drift;};
struct Cell {F mass,hot,silk,depth;
 Cell operator+(Cell q)const{return {mass+q.mass,hot+q.hot,silk+q.silk,depth+q.depth};}
 Cell operator*(F a)const{return {mass*a,hot*a,silk*a,depth*a};}
};
static vector<Grain> red;
static Cell top[N][N],under[N][N],tmp[N][N];
static int surfaced=0,registered=0,passages=0,parted=0;
static double charge=0,visible=0;
#include "redpool.inc"
static void deposit(Cell (*bed)[N],V p,Cell c){
 F x=280+scale*p.x,y=280+scale*p.y;
 if(x<1||y<1||x>N-2||y>N-2)return;
 int a=x,b=y;F u=x-a,v=y-b;
 auto add=[&](int i,int j,F k){bed[j][i]=bed[j][i]+c*k;};
 add(a,b,(1-u)*(1-v));add(a+1,b,u*(1-v));add(a,b+1,(1-u)*v);add(a+1,b+1,u*v);
}
static void smooth(Cell (*bed)[N],int step){
 for(int j=step;j<N-step;j++)for(int i=step;i<N-step;i++)
   tmp[j][i]=(bed[j][i-step]+bed[j][i]*2+bed[j][i+step])*.25f;
 for(int j=step;j<N-step;j++)for(int i=step;i<N-step;i++)
   bed[j][i]=(tmp[j-step][i]+tmp[j][i]*2+tmp[j+step][i])*.25f;
}
#include "pearl.inc"
#include "interfilm.inc"
static void evolve(F t){
 if(t<26.65f)return;
 if(red.empty())seed();
 whiteStep(t);trackRidge();
 fill_n(&top[0][0],N*N,Cell{});fill_n(&under[0][0],N*N,Cell{});
 surfaced=registered=parted=0;charge=visible=0;
 for(const Grain &g:red){
  #include "filmflow.inc"
 }
 if(surfaced<int(red.size())){
  for(int w:{1,2,3,5,8,5})smooth(under,w);
 }
 smooth(top,1);smooth(top,1);smooth(top,1);smooth(top,1);
 if(t<27.47f){
   for(int i=0;i<3;i++)smooth(top,1);
 }
}
inline Cell read(Cell (*bed)[N],V q){
 F x=q.x*scale+280,y=q.y*scale+280;
 if(x<=1||y<=1||x>=N-2||y>=N-2)return {};
 int i=x,j=y;F u=x-i,v=y-j;
 return (bed[j][i]*(1-u)+bed[j][i+1]*u)*(1-v)+(bed[j+1][i]*(1-u)+bed[j+1][i+1]*u)*v;
}
inline F relief(V q,F t){
 if(t<26.9f||t>32.96f)return 0;
 V p=q-center;
 if(abs(p.x)>75||abs(p.y)>75)return 0;
 F core=G(p.norm()/14)*G((t-27.154f)/.114f);
 F m=read(top,p).mass+.69f*read(whiteFilm,p).mass;
 return 3.8f*core+.73f*m/(1+m)*(.53f*S(28.84f,27.78f,t)+.47f*S(32.91f,30.36f,t));
}
inline C print(C c,V q,F t,F n,F grain){
 if(t<26.65f)return c;
 V p=q-center;
 if(abs(p.x)>87||abs(p.y)>87)return c;
 Cell deep=read(under,p);
 if(deep.mass>.0001f){
  F depth=deep.depth/deep.mass;
  F bright=deep.hot/deep.mass;
  C color=mix(C{110,53,62},C{204,60,45},sat(1-depth/52));
  F opacity=(1-expf(-deep.mass*.86f))*expf(-depth/39);
  c=mix(c,color*(.88f+.27f*bright),opacity);
 }
 Cell g=read(top,p);
 if(g.mass>.001f){
  F heat=g.hot/g.mass,silk=g.silk/g.mass;
  F k=S(27.91f,29.12f,t);
  C color=mix(C{121,9,17},C{232,55,21},sat(heat+.08f*grain+.064f*n));
  color=mix(color,C{161,23,17}*(1+.08f*n+.06f*grain),.31f*k);
  color=mix(color,C{255,195,112},sat(silk*.87f));
  F meniscus=G((g.mass-.66f)/.173f)*S(28.55f,27.62f,t);
  F fibre=G((g.mass-.53f)/.30f);
  F pile=S(1.22f,2.47f,g.mass);
  V fc=redCurrent(q);
  F low=G((p.x+.61f*p.y-2.3f*fc.x-8*fc.y+9)/13);
  color=color+C{19,15,8}*(low*(.21f+.78f*silk));
  color=color*(1-.148f*pile)+C{39,22,11}*fibre+C{62,50,27}*meniscus;
  if(g.mass>.95f){
   F inkBack=read(top,p+V{-.46f,-.58f}).mass;
   color=color+C{43,26,9}*(sat((g.mass-inkBack)*.79f)*pile);
  }
  c=mix(c,color,sat((g.mass+.056f*(1-expf(-g.mass*8))*expf(-3*g.mass))*(1.048f+.42f*(1-k))));
 }
 #include "pearl_color.inc"
 return c;
}
}
extern "C" void sealCounts(int* a){a[0]=vermilion::red.size();a[1]=vermilion::surfaced;a[2]=vermilion::registered;}

extern "C" void gateStats(double *p){p[0]=vermilion::passages;p[1]=vermilion::parted;p[2]=vermilion::charge;p[3]=vermilion::visible;}
