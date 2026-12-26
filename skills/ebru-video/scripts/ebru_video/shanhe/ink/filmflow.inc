// Material coordinates measured along the surface. The folds unravel from
// the north-east. Pigment at the outer bank is supplied last of all.
  F a=t-g.arrival;
  F r=g.rho,b=g.phi;
  V z=g.dest;
  charge+=g.load;
  F dx=g.dest.x/32,dy=g.dest.y/32;
  F depth=max(0.f,-a)*91.f;
  F buoy=S(26.68f+.081f*g.drift,g.arrival,t);
  F theta=b+.51f*(1-r)+.112f*g.eddy+.49f*buoy;
  F rad=(1+17*r)*(1-.41f*buoy)*(1+.046f*g.eddy);
  V origin=V{cosf(theta),sinf(theta)}*rad+V{-8.f,21.f}*(1-buoy);
  F contact=max(0.f,a);
  F rise=1-expf(-contact*6.41f);
  F roll=1-expf(-contact*3.09f);
  F across=.385f*(dy-dx)+.092f*g.drift+.058f*g.eddy;
  F fringe=S(.73f,1.f,r);
  F finish=28.35f+.23f*across+.19f*r+.31f*fringe+.064f*g.drift;
  F start=27.13f+.16f*r+.17f*across+.065f*g.eddy;
  F release=S(start,finish,t);
  F free=1-release;
  F edge=1+.083f*sinf(2*b+3.6f*r)+.071f*cosf(5*b-.86f*r)+.039f*g.eddy;
  F size=(33.4f+5.6f*roll)*powf(r,1.125f)*edge;
  F spin=b+(.085f*g.eddy+.32f*buoy+roll*(1.37f-1.51f*r+.24f*g.drift)+.47f*(1-r))*free;
  V ray{cosf(spin),sinf(spin)};
  // A clinging rim creeps along the edge while white channels open inside.
  V bank=g.dest-ray*size;
  F capillary=S(start+.045f,finish+.03f,t);
  V p=origin*(1-rise)+(ray*size+bank*capillary)*rise;
  F adrift=roll*S(28.82f+.115f*dy,27.43f,t);
  F fan=.067f*p.x+.105f*p.y+.77f*contact;
  V ebb{4.32f*sinf(fan)+1.8f*cosf(.17f*p.y-2.58f*contact),
        3.5f*cosf(.121f*p.x-.049f*p.y+1.48f*contact)+.92f*sinf(.23f*p.x)};
  p=p+ebb*(adrift*(1-.74f*fringe));
  F trail=1.57f*G((r-.46f)/.41f)*roll;
  p=p+V{sinf(.18f*z.y-.037f*z.x+.92f*contact),cosf(.142f*z.x+.077f*z.y-.65f*contact)}*(trail*(.105f+.895f*free));
  F tension=roll*free;
  V braid{3.27f*sinf(.17f*p.y-.46f*g.drift+1.35f*roll),2.65f*cosf(.162f*p.x+.56f*g.eddy-.58f*roll)};
  p=p+braid*tension;
  F seam=(1-r)*13+.87f*g.eddy;
  F finger=G((dy+.25f-.27f*dx)/.33f)*S(.32f,.91f,abs(dx));
  F toe=G((dx+.31f)/.32f)*S(.24f,.91f,dy);
  F lip=(.63f+.38f*cosf(1.92f*seam+.76f*g.drift));
  V excess=V{dx*10* finger-4*toe,4*dx*finger+8*toe}*(lip*tension);
  p=p+excess;
  // Capillary recoil and residual in-plane currents have different decay times.
  F w=sin(pi*release)*roll;
  p=p+V{dy*1.45f,-dx*1.95f}*w;
  if(a>0){
    // Follow a small part of the integrated surface transport relative to
    // the centre of mass. The renderer carries the whole film with the bath.
    V d=redCurrent(center+p)-redCurrent(center);
    p=p+d*(rise*(.86f+.49f*fringe));
    F softness=G((r-.94f)/.127f);
    p=p+V{.78f*sinf(.173f*z.y+.52f*g.drift+1.22f*contact),
          .69f*cosf(.175f*z.x+1.06f*contact)}*(softness*roll);
  }
  F tone=sat(.42f+.22f*g.eddy+.21f*g.drift+.12f*cosf(27*r+2*b));
  F surface=S(-.031f,.056f,a);
  visible+=surface*g.load;
  if(a>=0)surfaced++;
  if(capillary>.99999f)registered++;
  if(surface<1&&buoy>0){
    F m=g.load*buoy*sq(1-sat(depth/73.f))*(1-surface);
    deposit(under,p+V{-.14f*depth,.22f*depth},{m,m*tone,m*g.silk,m*depth});
  }
  if(surface>0){
    #include "edgestream.inc"
