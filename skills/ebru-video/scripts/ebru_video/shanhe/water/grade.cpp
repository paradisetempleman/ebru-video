#include <cmath>
#include <algorithm>
#include <thread>
using namespace std;
using F=float;
using U=unsigned char;
F S(F a,F b,F t){t=clamp((t-a)/(b-a),0.f,1.f);return t*t*(3-2*t);}
F g(F t){return expf(-t*t);}
U limit(F p){return clamp(p>229?229+26*(1-expf(-(p-229)/30)):p,1.f,255.f)+.49f;}
extern "C" void grade(U* src,U* dest,U* low,U* wide,int W,int H,int frame){
 auto run=[&](int k){
 F t=frame/24.f;
 F close=S(2.15f,3.51f,t)*S(30.83f,27.11f,t);
 F under=S(2.3f,1.1f,t);
 F dawn=S(30.76f,32.9f,t);
 F lake=S(32.96f,34.18f,t)*S(36.92f,35.43f,t);
 for(int y=k;y<H;y+=4)for(int x=0;x<W;x++){
  int index=y*W+x;
  U*p=src+3*index;
  F r=p[0],v=p[1],b=p[2];
  F l=.249f*r+.657f*v+.094f*b;
  F sky=S(137,231,l),floor=S(86,12,l),ink=S(111,48,l)*S(63,18,abs(r-b));
  F water=S(9,64,b-r)*S(213,102,r)*S(-17,8,v-r);
  F blue=S(21,63,b-v)*S(80,143,b);
  F cinnabar=S(29,91,r-v)*S(29,101,r-b);
  F gold=S(32,112,r-b)*S(87,160,v)*(1-.72f*cinnabar);
  F micro=clamp(l-low[index],-13.f,13.f);
  F broad=clamp(l-wide[index],-31.f,31.f);
  F contrast=(l-111.f)*(.048f+.026f*close)*g((l-111.f)/96.f);
  F halation=max(0.f,wide[index]-164.f)*g(broad/34.f)*.051f;
  F detail=micro*(.24f+.072f*gold+.121f*lake-.085f*under)+broad*(.093f+.046f*blue+.065f*ink-.046f*sky);
  F d=contrast+detail;
  F sat=.976f+.043f*water+.086f*blue-.028f*cinnabar-.067f*gold;
  F R=l+sat*(r-l)+d+halation;
  F G=l+sat*(v-l)+d+.69f*halation;
  F B=l+sat*(b-l)+d+.37f*halation;
  R+=1.7f*floor-1.8f*water+1.42f*sky+2.65f*gold-1.7f*cinnabar;
  G+=2.8f*floor+1.86f*under*water+1.85f*blue-4.5f*cinnabar;
  B+=4.72f*floor-3.3f*water+.57f*sky+2.78f*cinnabar-1.9f*gold;
  R-=ink*2.37f; G-=ink*.7f;
  F u=(x-W*.5f)/W,w=(y-H*.5f)/H;
  F vig=1-.063f*S(.135f,.52f,u*u+w*w);
  U*d0=dest+3*index;
  d0[0]=limit(R*vig);d0[1]=limit(G*vig);d0[2]=limit(B*vig);
 }
 };
 thread a(run,0),b(run,1),c(run,2);run(3);a.join();b.join();c.join();
}
