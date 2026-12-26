#include "烟水.cpp"
extern "C" void clear89(U*buf,Wave*waves,Wave*cap,float*cfg,F t){
 water=waves;shorts=cap;
 F angle=cfg[3];Camera cam{cfg[0],cfg[1],cfg[2],cosf(angle),sinf(angle)};
 if(farCam.project(cam.plane(640,0)).y<325)vapor::bake(t);else vapor::illuminate(t);
 auto row=[&](int k){
  for(int j=k;j<1080;j+=8)for(int i=0;i<1920;i++){
   F u=(i+.5f)/1.5f,v=(j+.5f)/1.5f;
   V plane=cam.plane(u,v);
   V p=hit71(cam,u,v,plane,1.03f*S(173,388,farCam.project(plane).y));
   V ref=farCam.project(p); Wave w=slopes(p);
   Light sun=exposure75(p,ref,w,t);
   C col=morning(p,ref,w,t,angle,sun);
   auto tone=[](F h){return U(clamp(.5f+(h<236?h:236+19*(1-expf((236-h)/22))),0.f,255.f));};
   U*dst=buf+3*(j*1920+i); dst[0]=tone(col.r);dst[1]=tone(col.g);dst[2]=tone(col.b);
  }
 };
 thread jobs[7];for(int i=0;i<7;i++)jobs[i]=thread(row,i+1);row(0);for(auto& a:jobs)a.join();
}
