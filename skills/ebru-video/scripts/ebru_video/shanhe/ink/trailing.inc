  // Transfer, not duplicate, the palest part of a stroke into two
  // neighbouring lanes. Their necks are thinner than the stroke.
  F x=s.home.x,y=s.home.y;
  F open=S(27.69f+.14f*s.lag,28.38f+.28f*s.lag,t);
  V drift=floatAt(s.home);
  F phase=s.lag-.5f;
  F h2=t-28.22f-.29f*phase;
  V out=s.feed*(-1.f/max(.48f,s.feed.norm()));
  V along={-out.y,out.x};
  // Spatially varying wetting of the boundary. The core keeps more mass.
  F edge=S(.31f,-.45f,s.shade);
  F lip=G((x-18.6f)/5.2f)*G((y+15.1f)/3.9f);
  F peak=G((x+19.3f)/4.7f)*G((y+17.1f)/7.7f);
  F toe=G((x+13.2f)/5.9f)*G((y-20.4f)/4.1f);
  F right=G((x-17.6f)/4.2f)*G((y-18.2f)/6.6f);
  F eye=G((x+9)/5.4f)*G((y-.5f)/4.1f);
  F active=sat(lip+peak+toe+right+eye);
  F grain=noise(.43f*x+.072f*y+31,.36f*y+18);
  F cap=sat(.56f+.38f*grain+.15f*s.shade);
  F load=sat(.06f+.14f*edge+.53f*active+.085f*s.lane);

  F wake=G((h2-.24f)/.27f)-.57f*G((h2-.65f)/.24f)+.24f*G((h2-1.19f)/.32f);
  F recoil=G((h2-.51f)/.35f)-.42f*G((h2-1.05f)/.31f);
  #include "threads25.inc"
  m-=stream;
  F tail=m*load*open*(.48f+.26f*cap);
  F mist=tail*(.27f+.18f*cap);
  F main=m-tail;
  V jet=V{10.9f,-2.5f}*(lip*(.90f+.24f*wake))
       +V{-8.3f,-7.2f}*(peak*(.78f+.37f*recoil))
       +V{-7.8f,5.7f}*(toe*(.79f+.35f*wake))
       +V{7.5f,7.9f}*(right*(.85f+.32f*recoil))
       +V{3.1f,-4.1f}*(eye*(.83f+.23f*wake));
  V bend={-jet.y,jet.x};
  F slide=.47f*grain+.28f*s.shade+.12f*s.lane;
  V inner=p+(drift*.65f+out*(.31f*cap)+jet*.13f+along*(.29f*slide))*open;
  V side=p+(drift*.91f+jet*(.57f+.24f*cap)+out*(.59f+.73f*edge)
      +bend*(.31f*cosf(.23f*x+.28f*y+1.07f*h2)+.16f*wake)+along*(.81f*slide))*open;
  V outer=p+(drift*1.35f+jet*.84f+out*(1.12f+.73f*cap)
      +bend*(.49f*sinf(.31f*x-.23f*y-.96f*h2)+.27f*recoil))*open;
  F energy=sat(a.vel.norm()*.027f+.14f*drift.norm());
  deposit(whiteFilm,inner,{main,main*striation,main*energy,main*residual});
  if(tail>0){
   F sub=tail-mist;
   deposit(whiteFilm,side,{sub,sub*(.48f+.47f*striation),sub*energy,sub*.28f});
   deposit(whiteFilm,outer,{mist,mist*.78f,mist*energy,mist*.61f});
   F ext=(outer-inner).norm();
   branched+=tail;adhesion+=sub;span+=mist*ext;
   if(ext>4.f)spill+=mist;
  }
  // Relative movement before applying the whole surface's optical drift.
  transport+=main*(a.pos-s.home+inner-p).norm()+(tail-mist)*(a.pos-s.home+side-p).norm()+mist*(a.pos-s.home+outer-p).norm();
