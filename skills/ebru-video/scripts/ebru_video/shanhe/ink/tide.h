static F *airside=nullptr;
extern "C" void linkwater(F *p){airside=p;}
inline C seaFilm(C water,V xy,Cam cam,F &wx,F &wy){
 F t=cam.t;
 F x=640+(xy.x-cam.focus.x)*cam.scale, y=360+(xy.y-cam.focus.y)*cam.scale*cam.si;
 F X=clamp(1.5f*x,0.f,1918.999f),Y=clamp(1.5f*y,0.f,1078.999f);
 int i=int(X),j=int(Y);
 F* p=airside+5*(j*1920+i);
 auto channel=[&](int k){
  F sx=X-i,sy=Y-j;
  return ((1-sx)*p[k]+sx*p[5+k])*(1-sy)+((1-sx)*p[9600+k]+sx*p[9605+k])*sy;
 };
 C a{channel(0),channel(1),channel(2)};wx=channel(3);wy=channel(4);
 // Vary depth across the curved banks. The surface stays blue above the deep part.
 F slow=S(5.8f,12.1f,t), shoal=S(3.92f,9.75f,t);
 F depth=sat(.22f+.46f*y/720+.18f*wx+.16f*wy);
 F light=shoal*(1-depth*.63f)+slow*depth*.63f;
 F amount=1-light;
 amount*=S(26.95f,22.7f,t);
 F shadow=G((xy.x-144)/113)*G((xy.y-570)/88);
 F reflect=G((t-2.14f)/1.44f);
 F grade=.03f+.185f*S(3.52,7.31,t);
 C mist=mix(a,C{143,195,191},grade);
 return mix(water,mist,amount);
}
// Advect the original pigment through the same moving wave normals as the open water.
struct DyeEdge{F u,v,rho;};
inline DyeEdge edgeAt(V d,F R,F age){
 F x=d.x/R,y=d.y/R;
 F spread=S(1.04f,3.4f,age);
 F a=noise(120+83*x+11*age,530+66*y);
 F b=noise(203+54*x-7*age,730+82*y+12*a);
 F rot=(.81f+.26f*age)*G(len(x+.31f,y-.02f)/.61f)-.82f*G(len(x-.59f,y+.13f)/.41f);
 F u=x*cosf(rot)-y*sinf(rot)+.14f*a+.066f*b;
 F v=y*cosf(rot)+x*sinf(rot)+.16f*b+.049f*a;
 F rho=len(u,v)+.075f*noise(228*u+31*b,186*v+19*a-8*age)+.023f*noise(528*u,516*v);
 return {u,v,rho+.083f-.115f*spread+.057f*b};
}
inline F channelSpeed(V p,F t,F &bank){
 F y=548-49*sinf(.009f*(p.x-270))-.19f*(p.x-144);
 F dy=p.y-y;
 F rock=G((p.x-314)/52)*G((dy+24)/31);
 F width=32+17*sinf(.021f*p.x)+14*rock;
 bank=(dy-22*rock)/width;
 return (57-36*rock+20*G((p.x-272)/66))*(1-.59f*sat(abs(bank)));
}
