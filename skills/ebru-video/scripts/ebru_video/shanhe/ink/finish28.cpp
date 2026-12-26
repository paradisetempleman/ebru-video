#include <cmath>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <array>
using namespace std;
using F=float;using B=unsigned char;
constexpr F pi=3.1415926536f;
struct C{F r,g,b;
 C operator+(C x)const{return {r+x.r,g+x.g,b+x.b};}
 C operator-(C x)const{return {r-x.r,g-x.g,b-x.b};}
 C operator*(F f)const{return {r*f,g*f,b*f};}
};
static inline F sat(F a){return clamp(a,0.f,1.f);}
static inline F sq(F v){return v*v;}
static inline F G(F x){return expf(-x*x);}
static inline F smooth(F x){return x*x*(3-2*x);}
static inline F S(F a,F b,F x){return smooth(sat((x-a)/(b-a)));}
static inline C mix(C a,C b,F t){return a+(b-a)*t;}
static inline F lerp(F a,F b,F t){return a+(b-a)*t;}
static inline F lum(C c){return c.r*.213f+c.g*.715f+c.b*.072f;}
static inline F hashN(int x,int y){
 unsigned h=uint32_t(x)*0x2c1b3c6du+uint32_t(y)*0x297a2d39u+1234567u;
 h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;h^=h>>16;
 return (h&0xffffffu)*(2.f/16777216.f)-1.f;
}
static inline F grain(F x,F y){
 int i=int(floorf(x)),j=int(floorf(y));F a=smooth(x-i),b=smooth(y-j);
 return lerp(lerp(hashN(i,j),hashN(i+1,j),a),lerp(hashN(i,j+1),hashN(i+1,j+1),a),b);
}
static inline C table(C* p,int R,int J,int B,F x,F y,F z){
 p+=R*1089+J*33+B;
 auto pair=[&](int k){return mix(mix(p[k],p[k+1],z),mix(p[k+33],p[k+34],z),y);};
 return mix(pair(0),pair(1089),x);
}
static inline C grade(C* lut,B *p,F a){
 F x=p[0]*(32.f/255.0005f),y=p[1]*(32.f/255.0005f),z=p[2]*(32.f/255.0005f);
 int r=x,g=y,b=z;x-=r;y-=g;z-=b;
 if(a==0)return table(lut,r,g,b,x,y,z);
 C c=table(lut+35937,r,g,b,x,y,z);
 if(a==1)return c;
 return mix(table(lut,r,g,b,x,y,z),c,a);
}

extern "C" void finish(B*data,int W,int H,F t,F cx,F cy,F z,C*lut,int mount){
 F gradeMix=S(3.14f,9.75f,t), zoom=z*W/1280.f;
 F sheet=S(11.8f,26.5f,t),fibre=.45f*S(4.5f,11.f,t)+.55f*S(26.3f,31.2f,t);
 auto strip=[&](int k){
  for(int y=k*H/5;y<(k+1)*H/5;y++)for(int x=0;x<W;x++){
   B*p=data+3*(y*W+x);
   C c=grade(lut,p,gradeMix);
   F u=(x-.5f*W)/zoom+cx,v=(y-.5f*H)/zoom+cy;
   F normx=(x-.5f*W)/W,normy=(y-.5f*H)/H;
   F y709=lum(c);
   // Inside the writing, lift the dry edge but compress the screen-like
   // microcontrast of dense black strokes in the macro shot.
   if(t>18.32f&&u>689.f&&y709<64.f){
     F ink=S(64,28,y709)*S(18.32f,19,t);
     c=mix(c,C{21,30,31}+(c-C{21,30,31})*.65f,ink);
   }
   // Return just a trace of cool transmission to the still-exposed water.
   if(t>5.4f&&t<30.28f){
     F open=S(5.4f,9.6f,t)*S(30.28f,22.7f,t);
     F water=S(141,221,y709)*S(254,226,y709)*S(78,19,c.r-c.b);
     c=c+C{-10,-2,4}*(water*open);
   }
   if(t>26.68f && u>877 && u<1053 && v>560 && v<727){
     F local=G((u-964)/54)*G((v-645)/44);
     F wet=S(13,40,F(p[0])-p[1])*S(130,66,F(p[0])-p[1]);
     c=c+C{8,-3,-2}*(local*wet*S(26.68f,27.32f,t));
   }
   if(t>3.5f){
    F open=S(3.5f,8.1f,t)*S(99.f,192.f,y709)*S(74.f,14.f,c.r-c.b)*S(109.f,29.f,c.b-c.r);
    F north=G((u+.22f*v-727)/577);
    F deep=S(221,149,y709);
    F sky=grain(u*.007f+v*.012f,v*.006f+.09f*t);
    F lobe=grain(.018f*u+.012f*v+.12f*t,.056f*v-.33f*t+.49f*sky);
    F ca=grain(u*.029f-.128f*t+.26f*lobe,v*.166f+.28f*t+1.75f*sky+.67f*lobe);
    F light=13*sky+6.7f*ca+6.8f*lobe+2.73f*grain(.13f*u+ca,.61f*v-.71f*t);
    c=c+C{-74,-26,-9}*(open*(.93f+.24f*deep-.17f*north))
       + C{1,.9f,.73f}*(light*open);
   }
   c=c*(1+.005f*sheet-.045f*(sq(normx+.12f)+sq(normy+.12f)));
   auto an=[](F f){return B(clamp(f+.5f,0.f,255.f));};
   p[0]=an(c.r);p[1]=an(c.g);p[2]=an(c.b);
  }
 };
 thread a(strip,0),b(strip,1),c(strip,2),d(strip,3);strip(4);
 a.join();b.join();c.join();d.join();
}
