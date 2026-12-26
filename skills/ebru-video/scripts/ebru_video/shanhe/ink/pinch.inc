// Preserve surface tension after the film separates from the point. A local
// retreat at the neck pushes dye into the shoulders and leaves a small wave.
static V seam{},heading{};
static F relaxAge=8,seamEnergy=0;
inline void releaseFilm(int k){
 auto a=path[k-1],b=path[k];
 if(a.contact>.66f&&b.contact<=.66f&&k<2160){
  seam=a.pos;heading=path[k-1].pos-path[k-17].pos;
  F length=heading.norm();
  heading=heading*(1/(length+.0001f));
  seamEnergy=sat(length/20)*S(.68f,.95f,path[k-12].contact);
  relaxAge=0;
 }
 relaxAge+=step;
 if(relaxAge>.89f||seamEnergy<.02f)return;
 F collapse=G((relaxAge-.097f)/.044f)-.42f*G((relaxAge-.16f)/.068f);
 F amp=seamEnergy*collapse;
 V root=seam-heading*(6.2f*S(.041f,.213f,relaxAge));
 int cx=int(root.x*.5f)+40,cy=int(root.y*.5f)+30;
 if(abs(amp)<.001f)return;
 for(int j=max(2,cy-14);j<=min(H-3,cy+14);j++)
  for(int i=max(2,cx-14);i<=min(W-3,cx+14);i++){
   V r=V{2.f*i-80,2.f*j-60}-root;
   F u=r.x*heading.x+r.y*heading.y;
   F w=heading.x*r.y-heading.y*r.x;
   F neck=expf(-sq(u/6.5f)-sq(w/4.3f));
   F shoulder=expf(-sq(u/12.6f)-sq(w/8.4f));
   tmp[j][i]+=.074f*amp*(neck-.264f*shoulder);
   V flow=heading*(-.019f*neck)+V{-heading.y,heading.x}*(.0027f*w*shoulder);
   current[j][i]=current[j][i]+flow*amp;
  }
}
inline V returnFlow(V q){
 if(relaxAge>.92f||seamEnergy<.02f)return {};
 V arm=q-seam;
 F along=heading.x*arm.x+heading.y*arm.y,cross=heading.x*arm.y-heading.y*arm.x;
 F bell=expf(-sq((along+6)/19)-sq(cross/10));
 F flex=S(.019f,.195f,relaxAge)*expf(-3.7f*max(0.f,relaxAge-.18f));
 return (heading*5.2f-V{-heading.y,heading.x}*(cross*.48f))*(bell*flex*seamEnergy);
}
