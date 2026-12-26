inline F ripple(F r,F age,F speed,F width,F amp){
 if(age<=0)return 0;
 F u=(r-speed*age)/width;
 return amp*S(0,.085,age)*expf(-age*1.55f)*expf(-u*u*.28f)*sinf(u*2.64f-.6f);
}
inline F splash(V xy,F r,F a,Cam c){
 r/=unit; F z=0;
 if(c.t<2.84f){
  F age=c.t-.273f;
  z+=ripple(r,age,499,28,13)+ripple(r,age,328,21,4.2f)+ripple(r,c.t-.877f,395,25,5);
  if(age>0&&age<.81f&&r<224){
   // Capillary crown, central cavity, rebound jet.
   F th=atan2f(xy.y-origin.y,xy.x-origin.x);
   F f=sat(age/.204f),R=36+54*f;
   F cusp=powf(sat(.5f+.5f*cosf(11*th+1.35f*sin(5*th)+.85f*cosf(3*th))),4);
   F k=S(0,.104f,age)*S(.315f,.094f,age);
   F rim=(27+14*cusp+5*sin(5*th))*k;
   z+=rim*G((r-R-5*cos(3*th)*k)/(3.6f+8*(1-k)));
   z-=32*G((age-.118f)/.103f)*G(r/49);
   z+=82*G((age-.334f)/.086f)*expf(-powf(r/17,1.3f))+24*G((age-.41f)/.16f)*G(r/48);
   z-=13*G((age-.64f)/.054f)*G(r/22);
  }
 }
 return z*unit;
}
#include "tide.h"
inline C sourceInk(V xy,V world,F z,F r,Cam c,F n,F m,F &alpha){
 F age=c.t-.273f;
 C water=sample(0,182+xy.x*1.21f+1.7f*n,108+xy.y*1.16f+1.2f*n);
 V viewRay=ripplebed::sampleVector(ripplebed::refracted,world);
 V floor=world+viewRay*S(-77,-29,world.x)*S(-57,-18,world.y)*S(1356,1315,world.x)*S(774,743,world.y);
 water=sample(0,182+floor.x*1.21f,108+floor.y*1.16f);
 F fog=noise(210+xy.x*.087f,163+xy.y*.23f+15*n);
 F softness=sat(.26f+.061f*fog+.41f*G((xy.x-932)/356)*G((xy.y-342)/315));
 C porcelain=mix(C{152,189,184},C{250,248,234},softness);
 F glaze=water.b*.007f-.99f;
 water=mix(porcelain,C{231,240,226},.26f)+C{20,28,24}*(glaze+.18f*m+.084f*n);
 if(c.t>=2.1f){
  F ca=ripplebed::illumination(floor);
  V d=world-c.pin.pos;
  ca*=1-.74f*G(d.norm()/42)*c.pin.contact;
  F open=S(2.22f,6.84f,c.t)*(1-.48f*S(24.7f,27.63f,c.t));
  F depth=sat(.48f+.36f*noise(245+floor.x*.072f,102+floor.y*.093f)+.31f*(xy.y-342)/720);
  // A soft reflected window and its submerged shadow have different parallax.
  F tx=floor.x-.21f*floor.y, ty=floor.y;
  F skylight=G((tx-154)/246)*G((ty-258)/368);
  F offset=G((tx-462)/246)*G((ty-491)/272);
  F reflected=.51f+.49f*tanhf(5*viewRay.y*.027f+1.24f*ca);
  water=water+C{29,29,18}*(open*skylight*(.55f+.65f*reflected))
             +C{19,10,6}*(-open*offset)+C{5,11,14}*(open*reflected);
  V shear=ripplebed::sampleVector(ripplebed::slopes,world);
  F angleBend=tanhf(3.75f*shear.y-1.17f*shear.x);
  V deepView=floor+viewRay*.73f+shear*18.4f;
  F wall=G((deepView.x-.32f*deepView.y-471.f)/401)*G((deepView.y-314)/478);
  F clarity=wall*(.49f-.31f*angleBend)+.13f*angleBend;
  water=water+C{15,19,13}*(open*clarity)+C{-4,-4,0}*open;
  water=water+C{-56,-26,-13}*(open*depth)+C{76,103,92}*(open*ca*.54f);
 }
 if(c.t>4.21f&&c.t<12.6f){
   F bank=0,rate=channelSpeed(xy,c.t,bank);
   F shear=G((abs(bank)-.97f)/.26f)*windowed(4.21f,6.31f,10.88f,12.6f,c.t);
   F whorl=noise((xy.x-rate*(c.t-5))*.68f,bank*218+18*n);
   water=water+white*(shear*(.066f*whorl+.225f*S(.48f,1.1f,whorl+.29f*m)));
 }
 F wx=0,wy=0;
 if(c.t>1.3f&&c.t<12.2f)water=seaFilm(water,world,c,wx,wy);
 if(c.t>2.6f){
   V slope=ripplebed::sampleVector(ripplebed::slopes,world);
   V below=world+viewRay*.14f+slope*5.f;
   F a=ripplebed::inkAt(below);
   if(a>.004f){
    C tone=ripplebed::filmSample(below)*(1/max(.065f,a));
    F ca=ripplebed::illumination(floor);
  V d=world-c.pin.pos;
  ca*=1-.74f*G(d.norm()/42)*c.pin.contact;
    F wash=(.078f+.164f*sat(slope.norm()*5.f))*a*S(2.6f,5.41f,c.t)*(1-.38f*S(25.3f,27.56f,c.t));
    water=mix(water,tone*(.94f+.13f*ca)+C{21,31,35},wash);
   }
 }
 alpha=0;
 if(age<=0)return water;
 F R=24+313*powf(1-expf(-1.53f*age),.79f);
 F choppy=windowed(1.28f,1.7f,2.4f,5.86f,c.t);
 V d=blueSource(xy+V{wx*7.2f,wy*11.6f}*(choppy*(1-c.pin.contact*G((world-c.pin.pos).norm()/19))),c.t);
 F L=d.norm();
 if(L>R*1.73f+25)return water;
 auto front=edgeAt(d,R,age);
 F u=front.u,v=front.v,rho=front.rho;
 F amp=veins(.42f*u,.5f*v,.29f*age);
 F phase=8*amp+6*u-4*v+n*.58f;
 C filaments=sample(1,963+752*u+26*amp,535+392*v+19*amp);
 C fluid=mix(C{4,37,69},C{3,157,162},sat(.4f+.26f*amp+.19f*sinf(phase)+.14f*n));
 C ink=mix(fluid,filaments,.77f-.38f*S(.71f,1.11f,rho));
 ink=mix(ink,C{5,67,82},.22f*G((rho-.88f)/.18f));
 F dust=.71f*noise(d.x*6,d.y*6)+.36f*noise(d.x*18,d.y*19);
 F mineral=sat(.39f+.55f*dust+.3f*amp);
 F leaf=G((rho-.973f)/.018f)+.42f*G((cosf(phase*1.22f)-.994f)*32)*S(.42f,.9f,rho);
 ink=mix(ink,C{243,196,113},sat(leaf*mineral*1.41f));
 ink=ink+white*(.27f*mineral*leaf+.063f*G((rho-.93f)/.012f));
 F wet=S(0,.075f,age)*S(-1,18,xy.x);
 F satellite=S(.22f,.89f,dust+.14f*n)*G((rho-1.04f)/.078f);
 F edgeFlow=.016f*wx*choppy+.012f*wy*choppy;
 F lip=G((rho-1.035f+edgeFlow)/.012f)+.73f*G((rho-1.078f+1.8f*edgeFlow)/.008f);
 F clearGap=S(.68f,.975f,rho)*(.13f+.16f*sat(amp))+.13f*choppy*sat(.52f+.37f*amp+.26f*n)*S(.16f,.64f,rho);
 alpha=wet*sat(S(1.029f,.969f,rho+.014f*dust)*(.99f-clearGap)+.73f*satellite+.47f*lip*S(-.44f,.6f,amp)+.28f*mineral*leaf);
 ink=mix(ink,mix(water,filaments,.68f),S(.87,1.07,rho)*.44f);
 ink=ink+white*(choppy*(.21f*G((wx+.43f*wy-.71f)/.098f)+.067f*wx));
 F thin=sat(.18f+.46f*G((rho-.90f)/.234f)+.10f*n);
 ink=mix(ink,water,choppy*(.055f+.25f*S(135.f,243.f,water.r))+.18f*thin);
 ink=ink+C{188,211,194}*(.105f*choppy*G((wy+.23f*wx-.265f)/.061f)*thin);
 ink=ink+white*(choppy*.08f*S(147,217,water.r));
 // Sunlight seen through thinner channels in the surface bloom.
 F stress=G((rho-.915f)/.123f);
 F response=S(1.52f,1.98f,c.t)*S(5.89f,3.94f,c.t);
 F pore=sat(.41f+.23f*amp-.34f*n+.14f*wx);
 F skywash=response*(.047f+.26f*pore*stress+.17f*sat((water.r-86)/138.f));
 F sheen=response*G((wy-.34f*wx+.032f)/.069f)*S(70,175,water.g);
 ink=mix(ink,water,skywash)+C{229,244,238}*(.102f*sheen*(.28f+.72f*thin));
 return mix(water,ink,alpha*S(10.87f,7.06f,c.t));
}
#include "palette.h"
inline C shade(V xy,F z,F r,F hx,F hy,Cam c){
 F n=noise(xy.x*.42f-4*c.t,xy.y*.49f),m=noise(xy.x*3.2f,xy.y*3.3f);
 F alpha;
 C surface=allInk(xy,xy+ripplebed::shift(xy,c)+V{hx,hy}*(.90f*S(2.42,.71,c.t)),z,r,c,n,m,alpha);
 F inv=1/sqrtf(1+hx*hx+hy*hy),nx=-hx*inv,ny=-hy*inv,nz=inv;
 F facing=abs(ny*c.co+nz*c.si);
 F fres=.023f+.95f*powf(1-sat(facing),5);
 F spec=G((nx+.134f)/.104f)*G((ny+.055f)/.22f);
 F lip=G((nx-.46f)/.16f)*G((ny+.33f)/.33f);
 F sparkle=sat((.62f*m+.2f*n+.28f))*alpha;
 F sun=.46f*spec+.48f*lip+.37f*G((nx-.73f)/.07f);
 F env=sat(.70f+.66f*nx-.45f*ny);
 C refl=mix(C{7,60,85},white,env);
 C out=mix(surface*(1-.42f*(1-nz)-.13f*ny-.05f*nx),refl,fres*.94f);
 out=out+white*((.066f+.39f*sat((1-nz)*7))*sun+.051f*sq(sparkle));
 if(alpha>.2f&&c.t<.78f){
  F front=G((c.t-.405f)/.119f)*S(.14f,.58f,1-nz);
  out=mix(out,C{127,226,240},front*.27f);
  out=out+white*(front*.41f*G((ny-.11f)/.13f)+front*.32f*G((ny+.48f)/.09f));
 }
 F streak=G((xy.x+xy.y*.58f-446-53*cos(1.21f*c.t))/86);
 out=out+white*(.085f*streak*(.07f+alpha)*(.44f+.3f*m)*G((r-239)/182));
 F w=windowed(1.f,3.2f,24.7f,27.7f,c.t);
 F light=.123f*nx-.14f*ny-.18f*(1-nz);
 out=out*(1+w*light)+white*(w*(1-.76f*S(4.2,7.6,c.t))*(.126f*G((nx+.18f)/.065f)*G((ny+.22f)/.15f)+.027f*G((ny+.096f)/.051f)));
 if(c.t>2.35f){
   V slope=ripplebed::sampleVector(ripplebed::slopes,xy);
   F sx=slope.x,sy=slope.y;
   F film=ripplebed::inkAt(xy);
   F absorb=(1-(.74f-.46f*S(765,641,xy.x))*film)*(.26f+.74f*S(34,163,surface.g));
   F window=S(2.35f,5.76f,c.t)*(1-.54f*S(23.94f,28.63f,c.t));
   F frame=min(min(xy.x,1280-xy.x),min(xy.y,720-xy.y));
   window*=1-S(25.2f,27.43f,c.t)*S(12,0,frame);
   // Trace the specular reflection to a stationary, softly lit environment.
   F px=(xy.x-c.focus.x)*c.scale/640, py=(xy.y-c.focus.y)*c.scale/360;
   F vx=-px*.156f,vy=c.co-.113f*py,vz=c.si;
   F inv=1.f/sqrtf(vx*vx+vy*vy+vz*vz);
   vx*=inv;vy*=inv;vz*=inv;
   F nz=1/sqrtf(1+sx*sx+sy*sy),inc=sat(nz*(vz-sx*vx-sy*vy));
   F rx=-vx-2*inc*nz*sx,ry=-vy-2*inc*nz*sy,rz=-vz+2*inc*nz;
   F fr=.0204f+.9796f*powf(1-inc,5);
   F u=rx+.00049f*(xy.x-618),v=ry+.00048f*(xy.y-344);
   F sky=S(-.93f,-.48f,v+.11f*u);
   F plane=v+.692f-.122f*u;
   F aperture=.22f+.78f*S(-.48f,.33f,noise(4.77f*u+.16f,6.9f*v+.6f));
   F key=G((u+.14f)/.216f)*G(plane/.052f)*aperture;
   F glints=G((u+.256f)/.052f)*G((v+.633f)/.027f);
   F secondary=G((u-.207f)/.092f)*G((v+.61f+.25f*u)/.044f);
   F rim=G((plane+.026f)/.017f)*G((u+.21f)/.18f)*aperture;
   F shade=S(.71f,.55f,rz+.17f*rx);
   C env=mix(C{11,38,49},C{167,212,223},sky)+C{252,230,181}*(key*2.95f+rim*6.4f+glints*9.4f+secondary*1.89f);
   // The reflected ridge remains visible over absorbed pigment.
   F skin=S(5.44f,9.68f,c.t)*S(31.3f,30.34f,c.t);
   F crest=G((sy-.46f*sx-.078f)/.021f)*G((sx+.04f)/.095f);
   F leg=G((sy+.55f*sx+.096f)/.035f);
   F dark=S(158,39,surface.g);
   out=out+C{204,232,217}*(skin*(.13f*crest+.044f*leg)*(.18f+.82f*dark));
   F weight=window*absorb;
   F local=G((xy-c.pin.pos).norm()/76.f)*c.pin.contact;
   V hand=ripplebed::sampleVector(ripplebed::drift,xy);
   F shear=sat(hand.norm()*3.24f);
   F bankWet=S(720,523,xy.x)*S(4.99f,6.4f,c.t)*(1-.5f*S(25,29,c.t));
   F run=G((sx-.137f)/.046f)*G((sy+.082f)/.068f);
   F edge=film*(1-film)*4;
   F wetness=(.45f+.27f*edge+.2f*local)*window;
   F lightBend=sat(.5f+3.1f*sy-.8f*sx);
   F scatter=G((sy+.06f)/.023f)*G((sx-.018f)/.079f);
   out=out+C{205,239,245}*(window*(.032f+.163f*local)*scatter*(1-.53f*film));
   out=out+C{208,237,233}*(wetness*(.195f*run+.039f*edge*lightBend));
   // Grazing glints and the transmitted colour share the slope across each bank.
   F glide=G((sx+.46f*sy+.061f)/.026f)*G((sy-.031f)/.093f);
   F shallow=G((sy-.61f*sx-.084f)/.029f);
   F palette=sat((surface.r-surface.b)*.013f);
   F grazing=G((sx*.36f+sy-.071f)/.034f);
   F flash=G((sx+sy*.59f+.073f)/.019f);
   F edgeLight=bankWet*film*(.064f*grazing+.102f*flash)*(.34f+palette);
   out=out+C{236,219,161}*edgeLight;
   F glimmer=(.026f+edge*.067f+.044f*shear)*glide;
   out=out+C{228,239,221}*(bankWet*(glimmer+.032f*shallow*edge));
   F lightUnder=ripplebed::illumination(xy+ripplebed::sampleVector(ripplebed::refracted,xy));
   F submerged=S(776,634,xy.x);
   out=out*(1+window*film*((.114f+.107f*submerged)*lightUnder+(.12f+.11f*submerged)*(lightBend-.5f)));
   F wetEdge=S(.026f,.098f,(sx*sx+sy*sy)*3.1f)*G((v+.61f)/.19f);
   F fleck=G((u+.09f)/.12f)*G((plane+.029f)/.014f)*wetEdge;
   env=env+C{255,241,198}*(4.2f*fleck);
   out=mix(out,env,weight*(fr+.013f));
   F strip=G((v+.528f-.28f*u)/.062f)*G((u+.05f)/.52f);
   out=out+C{233,241,227}*(weight*strip*.036f);
   out=out+C{42,47,45}*(weight*(-.33f*shade-.38f*sy));
 }
 if(c.t>2.55f && c.t<27.15f && c.pin.contact>.04f){
   V needle=xy-c.pin.pos;
   F rr=needle.x*needle.x+needle.y*needle.y;
   if(rr<1900){
    V normal=ripplebed::sampleVector(ripplebed::slopes,xy);
    F glimpse=G((normal.x-.119f)/.066f)*G((normal.y+.181f)/.098f);
    F reverse=G((normal.x+.144f)/.091f)*G((normal.y-.091f)/.11f);
    F weight=expf(-rr/336)*c.pin.contact*(1-.54f*S(17.79f,18.41f,c.t));
    out=out*(1-.129f*reverse*weight)+C{255,249,228}*(glimpse*weight*.54f);
   }
 }
 if(c.t>26.88f&&c.t<31.93f){
   V p=xy-vermilion::center;
   if(p.norm()<175){
    V dir=ripplebed::sampleVector(ripplebed::slopes,xy);
    F rim=G((dir.x-.108f)/.053f)*G((dir.y+.132f)/.067f);
    F cool=G((dir.y-.067f)/.084f)*G((dir.x+.064f)/.046f);
    F wt=(windowed(26.88f,27.26f,27.91f,28.8f,c.t)+.21f*windowed(28.02f,28.79f,30.04f,31.92f,c.t))*G(p.norm()/78);
    out=out*(1-.087f*cool*wt)+C{249,247,204}*(.39f*rim*wt);
   }
 }
 // Coherent short crests over the existing bath. Short-wave energy
 // is lost inside black dye; glints ride on top of the wet meniscus.
 if(c.t>2.09f && c.t<30.4f){
   F softness=S(2.09f,3.9f,c.t)*S(30.4f,28.94f,c.t);
   V vel=ripplebed::sampleVector(ripplebed::slopes,xy);
   V uv=xy+vel*1.63f;
   F x=uv.x,y=uv.y,t=c.t;
   F l=noise(.015f*x+.047f*t,.074f*y-.24f*t);
   F a=noise(.074f*x-.23f*t+l*.46f,.31f*y+.53f*t+.064f*x);
   F b=noise(.19f*x+.14f*t+.12f*y,.73f*y-.81f*t+.43f*a);
   F tilted=vel.y+.19f*vel.x+.029f*a+.012f*b;
   F ca=G((tilted-.042f-.029f*l)/.011f)*S(-.32f,.53f,l+.67f*a);
   F metal=S(16,80,out.r-out.b)*S(106,164,out.g);
   F rock=S(20,98,out.b-out.r)*S(192,141,out.g);
   F dilute=S(66,195,out.g)*(1-metal);
   F facing=G((vel.x+.057f-.04f*l)/.064f);
   F tip=G((xy-c.pin.pos).norm()/48)*c.pin.contact;
   F wet=ca*facing*(.89f+tip);
   F ripple=softness*(.48f+.52f*G((x-634)/478));
   out=out+C{1,.97f,.83f}*(ripple*((4.4f*a+2.7f*b+1.7f*l)*dilute+wet*(15+13*rock+16*metal)));
   out=out+C{7,4,-3}*(metal*softness*(.74f+.64f*b))+C{-6,-4,5}*(rock*softness);
 }
 F X=(xy.x-c.focus.x)*c.scale,Y=(xy.y-c.focus.y)*c.si*c.scale;
 return out*(1-.056f*sq((X+110)/860)-.035f*sq((Y+54)/584));
}
