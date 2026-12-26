#include "morning29.h"
#include "tones.h"
extern "C" void tint(U*b,int w,int h,int frame){
 if(frame<99)return;
 F t=frame/24.f;
 auto run=[&](int n){
 for(int j=n*h/5;j<(n+1)*h/5;j++)for(int i=0;i<w;i++){
  U*p=b+(j*w+i)*3;
  C z=middle({F(p[0]),F(p[1]),F(p[2])},(i+.5f)/w,(j+.5f)/h,t);
  p[0]=clamp(z.r+.5f,0.f,255.f);p[1]=clamp(z.g+.5f,0.f,255.f);p[2]=clamp(z.b+.5f,0.f,255.f);
 }};
 thread a(run,0),c(run,1),d(run,2),e(run,3);run(4);a.join();c.join();d.join();e.join();
}
