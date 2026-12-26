// A portion of the free pigment has a reflective skin. Each island is
// attached to a moving parcel of dye, inherits its stretch and entrains
// its neighbours. A short meniscus jolt raises a few beads out of plane.
namespace leaf {
inline void glint(U*data,int W,int H,V centre,V axis,F a,F b,F strength,C ink,F glint){
 int l=int(centre.x-a*2-1),r=int(centre.x+a*2+1),u=int(centre.y-a*2-1),d=int(centre.y+a*2+1);
 if(r<0||l>=W||d<0||u>=H)return;
 for(int y=max(0,u);y<=min(H-1,d);y++)for(int x=max(0,l);x<=min(W-1,r);x++){
   V offset{x+.5f-centre.x,y+.5f-centre.y};
   F h=dot(offset,axis)/(a+.001f),v=(offset.y*axis.x-offset.x*axis.y)/(b+.001f);
   F q=h*h+v*v;
   if(q>3.9f)continue;
   U*pix=data+3*(y*W+x);
   C under{F(pix[0]),F(pix[1]),F(pix[2])};
   F w=sat(strength*S(1.68f,.11f,q));
   C metal=ink*(.92f-.21f*v)+C{53,69,74}*(G((v+.29f)/.46f)*glint);
   C c=mix(under,metal,w)+C{61,47,18}*(glint*strength*expf(-q*.81f));
   pix[0]=min(255.f,c.r);pix[1]=min(255.f,c.g);pix[2]=min(255.f,c.b);
 }
}
void draw(U*data,int W,int H,Camera c,F t){
 if(t<34.25f)return;
 F z=W/1280.f,zoom=z*c.z;
 int id=0;
 for(const auto&d:foil::bath){
  int j=id++;
  if(abs(d.span)>58)continue;
  if(d.dye.pearl+d.dye.amber<.042f)continue;
  F mark=rnd(j,411);
  F u=S(.08f,.49f,d.free);
  if(mark<.991f-.073f*u)continue;
  F age=d.detach>0?t-d.detach:0;
  F age2=t-35.292f;
  F k=sat((mark-.941f)/.059f);
  F weight=G(d.span/44.f)*S(34.41f,35.19f,t);
  F open=S(.0f,.158f+.08f*rnd(j,11),age);
  F amt=weight*(.18f+.64f*open)*S(2.06f,.39f,age);
  if(amt<.008f)continue;
  Wave w=slopes(d.p);
  V p=d.p+V{w.h*1.03f+7.25f*w.x,1.96f*w.h+10.1f*w.y};
  F height=0;
  F launch=age2-(.046f+.051f*rnd(j,57));
  if(u>.21f&&rnd(j,15)>.65f&&launch>0){
    F lift=14.f+11.f*rnd(j,493);
    height=max(0.f,lift*launch-73.f*launch*launch);
  }
  V screen=c.project(p,height)*z;
  V dir=unit(d.v+foil::drift(p,t)*.24f);
  V axis=unit(c.project(p+dir,height)*z-screen);
  F light=G((w.y-.031f-.037f*rnd(j,6)+w.x*.4f)/.044f);
  F rad=zoom*(.127f+.249f*sq(k))*(1+.6f*rnd(j,2));
  F len=rad*(1.25f+min(3.45f,d.v.length()*.034f)+.52f*abs(rnd(j,19)));
  F op=amt*sat(rad/.87f)*(.67f+.39f*light);
  if(height>.16f){
   op=sat(op*1.39f);rad*=1.18f;len=rad*1.36f;
   glint(data,W,H,c.project(p,0)*z,axis,len*1.23f,rad*.8f,.36f*op,{48,50,45},0);
  }
  C foil=mix({203,131,37},{255,222,132},sat(.55f+light*.36f+.22f*rnd(j,24)));
  glint(data,W,H,screen,axis,max(.84f,len),max(.64f,rad),op,foil,light);
 }
}
}
