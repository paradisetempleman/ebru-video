#include <algorithm>
#include <cmath>
#include <thread>
using namespace std;
using U=unsigned char;
inline float S(float a,float b,float v){v=clamp((v-a)/(b-a),0.f,1.f);return v*v*(3-2*v);}
inline int y(U*p){return (77*p[0]+150*p[1]+29*p[2]+128)>>8;}
extern "C" void polish(U*a,U*b,U*c,U*f,U*g,int w,int h,int frame){
 float t=frame/24.f;
 auto job=[&](int k){
 for(int i=k*h/8*w;i<(k+1)*h/8*w;i++){
  U*p=b+3*i;int z=y(p),x=y(a+3*i),q=y(c+3*i);
  float l=clamp(z,min(x,q),max(x,q))-z;
  float shock=S(10,67,abs(l));
  float gain=.38f*S(6.1f,4.25f,t)+.24f*S(4.25f,6.1f,t)*S(167,239,z);
  if(frame>=782)gain=.19f*S(166,223,max({x,q,z}));
  float first=z-f[i],second=f[i]-g[i];
  float dark=S(7,48,z)*S(254,222,z);
  float strength=(.72f+.22f*S(4,7,t))*(1-.58f*shock);
  float dye=S(14,65,abs(int(p[0])-p[2]));
  float correction=(first*(.42f+.14f*dye)*S(41,12,abs(first))+second*(.15f+.07f*dye)*S(51,22,abs(second)))*dark*strength;
  correction=clamp(correction,-6.6f,7.f)+l*gain*shock;
  for(int j=0;j<3;j++)p[j]=clamp(p[j]+correction+.5f,0.f,255.f);
 }};
 thread jobs[7];for(int i=0;i<7;i++)jobs[i]=thread(job,i);job(7);for(auto&j:jobs)j.join();
}
