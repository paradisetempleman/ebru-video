// Smooth substeps of applied pressure, including release, to avoid a stamped
// dimple on each contact. Tracking velocity includes the previous direction.
static F load=0,loadRate=0,turning=0;
static V tangent{1,0},speedVec{},anchor{};
static F dragging=0;
static void stressAtTip(int k){
 auto a=path[k-1],b=path[k];
 V dl=b.pos-a.pos;
 F t=k*step;
 F l=dl.norm();
 F writing=S(18.17f,18.48f,t);
 F p=b.contact*(1-.55f*writing);
 F dp=p-load;
 loadRate=.56f*loadRate+.17f*dp;
 load=clamp(load+loadRate,0.f,1.06f);
 if(load<.001f&&p<.001f){dragging*=.91f;speedVec=speedVec*.89f;return;}
 if(b.contact>.05f)anchor=b.pos;
 V old=tangent;
 V capped=dl*(1/(1+.12f*l));
 speedVec=speedVec*.64f+capped*.36f;
 F speed=speedVec.norm();
 if(speed>.026f)tangent=speedVec*(1/speed);
 turning=.81f*turning+.19f*(old.x*tangent.y-old.y*tangent.x);
 dragging=sat(speed*.39f);
 V pin=anchor*.5f+V{40,30};
 F speedWeight=sat(speed*.62f);
 F transit=1.f/(1+.14f*max(0.f,l-4));
 int x0=max(2,int(pin.x)-24),x1=min(W-2,int(pin.x)+25);
 int y0=max(2,int(pin.y)-24),y1=min(H-2,int(pin.y)+25);
 for(int j=y0;j<y1;j++)for(int i=x0;i<x1;i++){
   V q=V{F(i),F(j)}-pin;
   F u=q.x*tangent.x+q.y*tangent.y;
   F side=q.y*tangent.x-q.x*tangent.y;
   F r2=u*u+side*side;
   F slip=1-.41f*oil[j][i];
   F nose=expf(-sq((u-2.3f)/3.7f)-sq(side/4.9f));
   F wake=expf(-sq((u+3.4f)/5.8f)-sq(side/3.3f));
   F push=.052f*speedWeight*(nose-.96f*wake);
   F lateral=.012f*tanhf(4*turning)*side*expf(-r2*.029f);
   F release=1-S(-.13f,.0f,loadRate);
   F press=-(.36f+.25f*release)*loadRate*(expf(-r2*.136f)-.19f*expf(-r2*.026f));
   F delayed=release*expf(-sq((u+3.4f)/4.6f)-sq(side/3.65f));
   press-=.145f*loadRate*delayed;
   tmp[j][i]+=(press+load*(push+lateral))*transit*slip;
   // A viscous, nearly divergence-free shear pair. Neighbouring pigment
   // is accelerated by the exact same moving pressure patch as the wake.
   F m=1.f/(42.f+r2);
   F su=42*m*(1-2*side*side*m),sv=84*u*side*m*m;
   V turn=V{tangent.x*su-tangent.y*sv,tangent.y*su+tangent.x*sv};
   current[j][i]=current[j][i]+turn*(.047f*speed*load*transit*slip*expf(-.0039f*r2));
 }
}
inline F meniscus(F x,F y){
 F sx=x-anchor.x,sy=y-anchor.y;
 F d=sx*sx+sy*sy;
 if(d>3900 || load<.0001f)return 0;
 F a=sx*tangent.x+sy*tangent.y,b=sy*tangent.x-sx*tangent.y;
 F g=expf(-d/36);
 F front=expf(-sq((a-5.2f)/5.2f)-sq(b/7.1f));
 F bank=expf(-sq((a+3)/11)-sq((abs(b)-6)/4.74f));
 F tail=G((a+5.8f)/10.4f)*G(b/4.7f);
 return load*(-1.71f*g+.52f*front+.43f*bank*(.29f+dragging)-.58f*dragging*tail);
}
