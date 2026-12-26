  // The material coordinates run through two asymmetric vortex cores.
  // A shear parallel to each front keeps neighbouring strands connected.
  F h=t-27.13f;
  F residual=1-S(.035f+s.lag*.36f,.815f+s.lag,h);
  F freeSurface=S(.65f,1.36f,h);
  F wet=(.039f+.091f*s.lane+.013f*s.shade)*(1-.12f*S(30.28f,32.68f,t));
  residual+=freeSurface*wet*(1+.29f*tanhf(floatAt(s.home).y*1.7f));
  F r=s.home.norm()/34.f;
  V z=s.home;
  auto turn=[&](V pivot,F radius,F spin){
   V u=z-pivot;
   F w=spin*expf(-(u.x*u.x+u.y*u.y)/(radius*radius));
   z=pivot+V{u.x*cosf(w)-u.y*sinf(w),u.x*sinf(w)+u.y*cosf(w)};
  };
  F bind=residual;
  F wav=bind*(.78f+.22f*G((age-.44f)/.26f));
  z.x+=wav*(8.2f*sinf(.188f*z.y+.073f*z.x+.78f*age)+3.7f*cosf(.123f*z.y));
  z.y+=wav*(6.7f*cosf(.121f*z.x-.12f*z.y-.34f*age));
  turn({-8,6},19.f,3.26f*wav);
  turn({13,-12},16.f,-2.27f*wav);
  turn({0,0},38.f,1.23f*wav);
  F hat=sin(pi*bind);
  // Integrate the viscous lag, with the outer strand staying attached.
  V stay=floatAt(s.home);
  F inertia=1.24f*S(.72f,1.39f,h)*(.23f+.64f*s.lane);
  V goal=z+V{-s.feed.y,s.feed.x}*(s.lane*hat*1.89f)+stay*inertia;
  if(a.vel.x==0 && a.vel.y==0 && a.pos.x==0 && a.pos.y==0)a.pos=goal;
  for(int k=max(stampTick+1,int(s.birth*144));k<=end;k++){
   F omega=21.4f-3.5f*s.lane-freeSurface*(3.49f+1.6f*s.shade);
   V force=(goal-a.pos)*(omega*omega)-a.vel*(1.24f*omega);
   a.vel=a.vel+force*step;
   a.pos=a.pos+a.vel*step;
  }
  F rise=1-expf(-age*6.23f);
  F roll=S(0,.56f,age);
  V p=a.pos*(.38f+.62f*rise);
  F spiral=(.38f-.25f*r)*roll*S(28.60f,27.48f,t);
  p=V{cosf(spiral)*p.x-sinf(spiral)*p.y,sinf(spiral)*p.x+cosf(spiral)*p.y};
  F fan=.067f*p.x+.105f*p.y+.77f*age;
  V ebb{4.32f*sinf(fan)+1.8f*cosf(.17f*p.y-2.58f*age),
        3.5f*cosf(.121f*p.x-.049f*p.y+1.48f*age)+.92f*sinf(.23f*p.x)};
  p=p+ebb*(roll*residual*.67f);
  V current=redCurrent(center+p)-redCurrent(center);
  p=p+current*(.89f*rise);
  F thread=noise(.68f*z.x+22,.67f*z.y+11);
  p=p+V{.22f*sinf(.21f*z.y+1.43f*t)+.39f*thread,.28f*cosf(.18f*z.x-.85f*t)+.22f*thread};
  F depth=S(.065f,.82f+.36f*s.lag,age);
  F m=s.load*depth;
  whiteAfloat+=m;

  F striation=sat(.49f+.52f*s.shade+.11f*s.lane);
  #include "trailing.inc"
