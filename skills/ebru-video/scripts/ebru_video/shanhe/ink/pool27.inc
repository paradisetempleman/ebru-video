  if(q.mat==1){
    const F t=frame/24.f;
    V center{922,360},z=q.end-center,spot;
    F r=q.guide.x,ang=q.guide.y;
    F skin=floatLamp::lift(t);
    F ww=S(12.432f,13.36f,t);
    F soft=1-S(13.22f+.074f*q.when,14.91f+.13f*abs(z.x)/118,t);
    F heat=S(13.49f,15.25f,t);
    F relax=S(16.51f,15.14f,t);
    C col=q.pigment;
    if(q.id==9){
      F lag=t-12.442f;
      F turn=(2.15f*(1-r)+.154f*sinf(3*ang+4*r)+.087f*q.when+.125f*sinf(6*ang-5*r))*soft;
      turn+=soft*(.19f-.19f*q.when)*S(.94f,.52f,r);
      F radius=r*(1+.052f*soft*sinf(5*ang+4*r)+.049f*soft*q.when);
      F axis=.121f+.567f*ww+.312f*S(13.14f,14.47f,t);
      F start=S(.0f,.145f,age);
      F warp=S(12.41f,12.65f,t);
      V core{cosf(ang+turn)*118*radius*axis,
             sinf(ang+turn)*(72+19*skin)*radius*axis};
      F curl=G((r-.84f)/.23f);
      core=core+V{4.71f*sinf(.093f*core.y+.9f*ang+lag*3.8f),3.61f*cosf(.083f*core.x-2.3f*lag)}*(soft*warp);
      core=core+V{z.x*G((z.y+26)/55)*.106f,-7.32f*G(z.x/71)}*windowed(13.03f,13.67f,14.1f,14.75f,t);
      spot=center+core*soft+z*(1-soft);
      V flow=floatLamp::along(spot);
      V adv=flow*(1.f/(1+.031f*flow.norm()));
      V local=lookup(stress,spot.x+OX,spot.y+OY);
      V motion=adv*(.91f+.24f*curl)+local*(.146f/(1+.032f*local.norm()));
      spot=spot+motion*(relax*(.14f+.86f*soft));
      F knit=S(.935f,1.032f,r);
      spot=spot+(V{cosf(ang+turn),sinf(ang+turn)}*(-9.3f*knit*soft));
      spot=seed+(spot-seed)*start;
      // Follow a material band from a flat vermilion film into a rib.
      F fold=.86f*q.when+.46f*sinf(6*ang+3*r);
      F seam=30*r+fold+1.33f*sinf(3*ang+r*5)+.32f*sinf(9*ang-6*r);
      F tone=sat(.37f+.21f*sinf(1.5f*seam)+.15f*cosf(.68f*seam)+.13f*q.when);
      C liquid=mix(C{133,12,21},C{252,58,23},tone);
      F line=G((sinf(seam)-.976f)/.068f);
      F shell=G((cosf(seam*2.28f+.31f*fold)-.96f)/.087f);
      liquid=mix(liquid,C{255,191,87},sat(.68f*line+.39f*shell+.31f*G((r-.944f)/.035f)));
      F rib=sat((q.pigment.g-77.f)/87)*sat((q.pigment.r-132.f)/70);
      C film=mix(liquid,q.pigment,.19f+.31f*rib);
      F glazed=S(13.36f+.088f*q.when,14.58f+.15f*r,t);
      col=mix(film,q.pigment,glazed);
    }else{
      // The point leaves a liquid tie. Only after contact has travelled
      // down does its cross section separate into individual wet strands.
      F fraction=sat((z.y-93)/72);
      F width=sat((z.x+13)/(18+48*fraction));
      F w=age/(.135f+.17f*fraction);
      F grip=expf(-3.6f*w)*(1+3.6f*w)*cosf(2.58f*w);
      V dest=q.end;
      V flow=floatLamp::along(dest);
      F stretch=sin(pi*fraction);
      F slip=expf(-1.92f*max(.0f,t-14.94f))*S(16.53f,15.88f,t);
      dest.x+=slip*(8.21f*sinf(5.4f*age+1.9f*fraction)*fraction+3.43f*stretch*cosf(5.5f*width+age*3));
      dest.y+=slip*(5.3f*cosf(4.62f*age-3.7f*width)*fraction);
      spot=dest+(seed-dest)*grip+flow*(slip*.28f);
      F glint=G((width-.5f)/.065f)*fraction;
      col=mix(q.pigment,C{255,169,67},glint*.36f*slip);
    }
    F h=(q.id==9?.71f*soft:.36f*expf(-age*4.f));
    F k=q.amount;
    if(q.id==9&&r>.736f&&t<15.45f){
     // Mobile outer film gets thinner as it is drawn away from the pool.
     // Its wash and the two long filaments draw on the same charge.
     F edge=S(.736f,.99f,r);
     F tau=t-12.35f;
     F spreading=windowed(12.48f,12.99f,13.91f,15.36f,t);
     F phase=5.83f*ang+2.4f*tau+q.when;
     F amount=k*edge*spreading*(.26f+.25f*edge+.092f*sinf(phase));
     F lane=sat((r-.736f)/.294f);
     V dir=spot-center;
     dir=dir*(1/(dir.norm()+.07f));
     V shear{-dir.y,dir.x};
     F drift=sin(11*lane+q.when*.97f+tau);
     F lobe=G((dir.x+.91f)/.2f)+.6f*G((dir.y-.91f)/.31f);
     F flow=(3.1f+lane*(7.6f+6.3f*lobe+3.7f*drift+3.2f*q.when))*spreading;
     V run=dir*flow+shear*((11*lane+8*drift)*lobe*spreading);
     V rim=spot+run;
     C glaze=mix(C{208,45,16},gold,.32f+.20f*drift);
     F fine=amount*(.43f+.15f*drift);
     V v=rim+dir*(.91f*spreading);
     deposit(painting,rim.x,rim.y,glaze,fine*.62f);
     deposit(painting,v.x,v.y,mix(glaze,ivory,.51f),fine*.38f);
     V fringe=spot+run*(.42f+.25f*lane);
     deposit(painting,fringe.x,fringe.y,mix(col,gold,.16f),amount-fine);
     k-=amount;
    }
    deposit(painting,spot.x,spot.y,col,k*.48f);
    deposit(painting,spot.x+.94f*h,spot.y-.72f*h,col,k*.18f);
    deposit(painting,spot.x-.94f*h,spot.y-.24f*h,col,k*.17f);
    deposit(painting,spot.x,spot.y+h,col,k*.17f);
    continue;
  }
