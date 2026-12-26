// A thin stream takes a share of the same parcel. Conservation at each
// junction allows natural taper and avoids popping a painted line on top.
  F stream=0;
  if(open>.005f){
   auto draw=[&](V at,V axis,F start,F pass,F width,V push,V arc,F ratio,F timing){
    V q=s.home-at;
    F u=(q.x*axis.x+q.y*axis.y-start)/pass,v=q.y*axis.x-q.x*axis.y;
    if(u<0 || u>=1 || abs(v)>width*1.75f)return;
    F distance=S(0,.21f,u)*S(1.02f,.76f,u)*G(v/width);
    F carry=ratio*distance*open;
    if(carry<.001f)return;
    F delay=h2-timing-u*.246f;
    F elastic=G((delay-.15f)/.245f)-.58f*G((delay-.585f)/.22f)+.27f*G((delay-1.17f)/.39f);
    // A tether remains attached after the main crest. It follows the
    // relative drift of the red shelf at the loose end of the strand.
    V late=floatAt(s.home+push)-drift;
    F quiet=S(.45f,1.38f,delay);
    elastic+=.53f*quiet*tanhf((late.x*push.x+late.y*push.y)*.23f);
    F travel=S(.04f,1.f,u);
    F gap=sinf(pi*u);
    F k=travel*(1.f+.246f*elastic);
    F side=sin(3.6f*u-.72f*delay);
    V up=V{-push.y,push.x}*.135f;
    V advance=push*k+arc*(gap*(.64f+side*.48f+.26f*recoil));
    V wash=floatAt(s.home+advance)-drift;
    V pull=advance+wash*((1.60f+.44f*quiet)*travel)+drift*.66f+late*(.54f*gap*quiet);
    V narrow=V{-axis.y,axis.x}*(-v*S(.0f,.71f,u)*.82f);
    V crest=p+(pull+narrow+out*.34f)*open;
    V thread=p+(pull*.88f+narrow*.92f+up*(1.61f*gap+.69f*travel)+drift*.24f)*open;
    F main=carry*m*.68f,branch=carry*m*.32f;
    deposit(whiteFilm,crest,{main,.88f*main,main*sat(.24f+abs(elastic)*.49f),.08f*main});
    deposit(whiteFilm,thread,{branch,.75f*branch,branch*.6f,.29f*branch});
    stream+=carry*m;
    branched+=main+branch;
    span+=branch*(thread-p).norm();
    if((crest-p).norm()>4)spill+=main+branch;
    transport+=(crest-s.home).norm()*main+(thread-s.home).norm()*branch;
   };
   // The last ligature borrows a narrow stream from the lower-left
   // stroke. Traction stretches the centre until the neck loses contact.
   if(x>-15.f && x<-.85f && abs(y)<4.8f){
    F u=(x+15.f)/14.15f;
    F w=S(.07f,.34f,u)*S(1,.85f,u)*G((y+.36f)/1.63f);
    F phase=t-28.41f;
    F join=S(-.42f,.17f,phase)*S(1.42f,.84f,phase);
    F a=.34f*w*join;
    if(a>.001f){
     F strain=.44f*(floatAt({-4.f,1.f}).x-floatAt({5.f,-1.f}).x);
     F recoil=S(.47f,.73f,phase+.076f*strain);
     F split=tanhf(18*(u-.605f));
     F stretch=u+.32f*recoil*split*G((u-.605f)/.228f);
     V origin{-8.f+14.7f*stretch,-1.05f-.83f*sinf(u*pi)+.24f*y+.61f*recoil*split};
     V streamSite=origin+(p-s.home)*.39f+floatAt(origin)*.66f;
     F released=S(.76f,1.19f,phase);
     V pos=streamSite*(1-released)+p*released;
     F transfer=a*m;
     stream+=transfer;branched+=transfer;span+=transfer*(pos-p).norm();
     transport+=transfer*(pos-s.home).norm();
     deposit(whiteFilm,pos,{transfer,.82f*transfer,.71f*transfer,.28f*transfer});
    }
   }
   draw({0,-15.2f},{1,0},8.6f,13.9f,2.2f,{12.1f,2.7f},{2.87f,-3.77f},.55f,.02f);
   draw({-20,0},{0,-1},8,13.4f,2.23f,{-7.5f,2.4f},{1.4f,-3.8f},.46f,-.18f);
   draw({-4.9f,18.3f},{-.912f,.41f},-.4f,9.6f,2.26f,{-6.9f,3.36f},{.15f,3.5f},.57f,.31f);
   draw({-21.3f,0},{-.09f,.996f},2.2f,15.4f,2.1f,{-4.3f,3.1f},{-1.38f,1.4f},.43f,.24f);
   draw({17.6f,0},{0,1},8,15.1f,2.1f,{7.9f,-.44f},{-2.31f,1.7f},.43f,.15f);
   draw({-9.5f,-.5f},{1,0},-4.9f,11.5f,1.64f,{5.32f,-.18f},{-.6f,-2.34f},.34f,.08f);
  }
