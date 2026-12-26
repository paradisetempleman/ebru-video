// Accumulate sunlight through the actual pigment volume. Coordinates follow
// the mean refracted direction of the broad source instead of the view ray.
namespace sunlight {
constexpr int W=192,H=176,K=52;
static F path[K][H][W],ping[H][W];
struct Parcel {F x,y,bright,amount,nd,shell,X,Y,z;};
static vector<Parcel> suspend;
inline void begin(){
 suspend.clear();suspend.reserve(1140000);
 fill_n(&path[0][0][0],K*H*W,0.f);
}
inline void add(F x,F y,F z,F amount){
 F u=x*.204f+109,v=y*.204f+91,k=clamp(z*.086f+3,0.f,K-1.01f);
 if(u<2||v<2||u>W-3||v>H-3)return;
 int i=u,j=v,l=k;
 u-=i;v-=j;k-=l;
 auto write=[&](int b,F a){
  path[b][j][i]+=a*(1-u)*(1-v);path[b][j+1][i]+=a*(1-u)*v;
  path[b][j][i+1]+=a*u*(1-v);path[b][j+1][i+1]+=a*u*v;
 };
 write(l,amount*(1-k));write(l+1,amount*k);
}
inline void integrate(){
 for(int k=0;k<K;k++){
  auto &slice=path[k];
  for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++)
   ping[j][i]=(slice[j][i-2]+slice[j][i+2]+4*(slice[j][i-1]+slice[j][i+1])+6*slice[j][i])*(1.f/16.f);
  for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++){
   F a=(ping[j-2][i]+ping[j+2][i]+4*(ping[j-1][i]+ping[j+1][i])+6*ping[j][i])*(1.f/16.f);
   slice[j][i]=a*.041616f+(k?path[k-1][j][i]:0);
  }
 }
}
inline F through(const Parcel &p){
 F u=p.X*.204f+109,v=p.Y*.204f+91,k=clamp(p.z*.086f+2.25f,0.f,K-1.01f);
 if(u<3||v<3||u>W-4||v>H-4)return 1;
 int i=u,j=v,l=k;
 u-=i;v-=j;k-=l;
 auto sample=[&](int b){
  auto &s=path[b];
  return (1-v)*(s[j][i]*(1-u)+s[j][i+1]*u)+v*(s[j+1][i]*(1-u)+s[j+1][i+1]*u);
 };
 return expf(-2.14f*((1-k)*sample(l)+k*sample(l+1)));
}
}
