#include "film.cpp"
// Bicubic sampling in material space, with monotone bounds at dry borders.
// Only settled material is inspected from the second camera.
static Acc cubicLayer(float x,float y){
 F i=x*1.5f,j=y*1.5f;
 if(i<1||j<1||i>=1917||j>=1077)return {};
 int a=i,b=j;
 auto basis=[](F s,F*o){
  F v=s*s,w=v*s;
  o[0]=v-.5f*(w+s);o[1]=1-2.5f*v+1.5f*w;
  o[2]=.5f*s+2*v-1.5f*w;o[3]=.5f*(w-v);
 };
 F u[4],v[4];basis(i-a,u);basis(j-b,v);
 C c{};F m=0;
 auto*p=painting+(b-1)*1920+a-1;
 for(int r=0;r<4;r++)for(int s=0;s<4;s++){
   F w=u[s]*v[r];Acc q=p[r*1920+s];m+=q.mass*w;c=c+q.pigment*w;
 }
 if(m<.012f)return {};
 return {c*(1/m),m};
}
extern "C" void paintUHD(float*dst,int frame){
 F t=frame/24.f;
 Cam camera{t,1,1,0,{640,360},path[frame*6]};
 auto run=[&](int k){
 for(int j=k;j<2160;j+=9)for(int i=0;i<3840;i++){
  V xy{i/3.f,j/3.f};V q=xy+ripplebed::shift(xy,camera);
  F n=noise(q.x*.42f-4*t,q.y*.49f),g=noise(q.x*3.2f,q.y*3.3f);
  C dark{},pale{245,245,245};
  if(q.x<765){
   V drift=localOffset(q,t);
   F x=q.x+.42f*drift.x,y=q.y+.42f*drift.y;
   dark=material(dark,x,y,t,n,g);pale=material(pale,x,y,t,n,g);
   if(x>3&&x<710&&y>12&&y<705){
    Acc src=cubicLayer(x,y);
    if(src.mass>.045f){
     C p=src.pigment;
     F blue=S(14,70,p.b-p.r);
     F leaf=S(18,71,p.r-p.b)*S(62,175,p.g);
     F tower=G((x-177)/54)*G((y-362)/64);
     F face=sat(.23f+.44f*blue+.72f*leaf+.79f*tower);
     F coverage=S(.045f,.35f,src.mass);
     // The reflected film remains aligned to the moving ink, including at arch tips.
     F stress=noise(.37f*x+.062f*y+.38f*n,.89f*y+.58f*g);
     F tangent=noise(.29f*x+.22f*y+1.43f*stress,.118f*y+.46f*n);
     F mineral=noise(1.35f*x+.22f*tangent,1.07f*y+.11f*x);
     F mica=G((tangent+.21f*stress-.27f)/.098f);
     C local=C{1,.92f,.79f}*((5.58f*stress+3.13f*mineral+3.8f*tangent)*face)
            +C{22,17,6}*(leaf*mica)+C{-7,-2,4}*(blue*(1-.66f*tower));
     F amount=coverage*face*S(30.43f,32.13f,t);
     C delta=local*amount;
     dark=dark+delta;pale=pale+delta;
    }
   }
  }
  if(q.x>628){
   dark=writeInk(dark,q,t,n,g);pale=writeInk(pale,q,t,n,g);
  }
  F a=sat(1-(pale.r+pale.g+pale.b-dark.r-dark.g-dark.b)/735.f);
  F d=sat((xy.y-614)/93)*S(736,301,xy.x);
  F w=S(0,66.f+10*g,xy.x)*S(-2,28+8*g,xy.y)*S(-3,26+43*d+11*g,720-xy.y);
  float*o=dst+(j*3840+i)*4;
  o[0]=clamp(dark.r,0.f,255.f)*w;o[1]=clamp(dark.g,0.f,255.f)*w;
  o[2]=clamp(dark.b,0.f,255.f)*w;o[3]=a*w;
 }};
 thread threads[8];for(int n=0;n<8;n++)threads[n]=thread(run,n);run(8);for(auto&th:threads)th.join();
}
extern "C" void bath38(float* dst,float* trace,int i){
 F t=i/24.f;
 F si=sat(.594f+.058f*S(.8,3.5,t)+.101f*S(4.38,7.5,t)+.055f*S(10.1,13.6,t)+.066f*S(18.9,23.8,t)+.126f*S(24.9,27.88,t));
 auto q=curves[4*i];Key needle=path[i*6];needle.z=liftOff(needle.contact);
 Cam c{t,q.zoom,si,sqrtf(sat(1-si*si)),q.cam,needle};
 F h=t>2.36f?heightAt(needle.pos,(needle.pos-origin).norm(),c):0;
 auto p=projection(needle.pos,h+needle.z,c);
 F values[]={p.x,p.y,q.cam.x,q.cam.y,q.zoom,si,needle.contact,h,needle.pos.x,needle.pos.y};
 copy_n(values,10,trace);
 for(int j=0;j<420;j++)for(int x=0;x<720;x++){
  int off=(j*720+x)*4;
  V n=ripplebed::slopes[j][x];
  dst[off]=n.x;dst[off+1]=n.y;dst[off+2]=ripplebed::calm[j][x];dst[off+3]=ripplebed::oil[j][x];
 }
}
