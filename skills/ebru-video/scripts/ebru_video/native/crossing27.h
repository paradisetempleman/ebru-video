// A top-down optical thickness volume built from the same 3D parcels
// that are integrated by the underwater eye. A ray crossing the surface
// visits each slice at its own refracted coordinate.
namespace crossing {
constexpr int N=384,K=5;
static F fog[K][N][N],tmp[N][N];
static void reset(){fill_n(&fog[0][0][0],K*N*N,0.f);}
static inline void feed(F X,F Y,F z,F m){
 F u=X*.5f+192,v=Y*.5f+192,w=clamp(z/88-.45f,.0f,3.999f);
 if(u<3||u>N-4||v<3||v>N-4)return;
 int i=u,j=v,k=w;u-=i;v-=j;w-=k;
 auto add=[&](int n,F d){
  fog[n][j][i]+=d*(1-u)*(1-v);fog[n][j][i+1]+=d*u*(1-v);
  fog[n][j+1][i]+=d*(1-u)*v;fog[n][j+1][i+1]+=d*u*v;
 };
 add(k,m*(1-w)*.25f);add(k+1,m*w*.25f);
}
static void integrate(){
 for(int k=0;k<K;k++)for(int step:{1,2,3,4}){
  auto &f=fog[k];
  for(int j=0;j<N;j++)for(int i=step;i<N-step;i++)tmp[j][i]=(f[j][i-step]+f[j][i+step]+2*f[j][i])*.25f;
  for(int j=step;j<N-step;j++)for(int i=step;i<N-step;i++)f[j][i]=(tmp[j-step][i]+tmp[j+step][i]+2*tmp[j][i])*.25f;
 }
}
inline F depth(F x,F y,F ax,F ay){
 F result=0;
 for(int k=0;k<K;k++){
  F z=(k+.45f)*88;
  F u=192+.5f*(x+z*ax),v=192+.5f*(y+z*ay);
  if(u<4||u>N-5||v<4||v>N-5)continue;
  int i=u,j=v;u-=i;v-=j;
  auto &f=fog[k];
  F m=(f[j][i]*(1-u)+f[j][i+1]*u)*(1-v)+(f[j+1][i]*(1-u)+f[j+1][i+1]*u)*v;
  result+=m/(1+.0019f*z);
 }
 return result;
}
}
