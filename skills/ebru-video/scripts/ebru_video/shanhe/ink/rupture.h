 F lx=x-922,ly=y-360;
 if(t>=16.625f&&t<19.21f&&abs(lx)<465&&abs(ly)<386){
  F age=t-16.625f;
  F press=S(0,.18,age);
  F swell=S(0,.65f,age-.12f);
  F sag=9*press-4*S(.28f,.58f,age);
  F turn=atan2f(ly/93,lx/120);
  F r0=len(lx/120,ly/93);
  F headX=lx+drift.x*.64f+tweak*.48f,headY=ly+drift.y*.64f+tweak*.46f-sag;
  F d=len(lx-12,(ly+13)*1.08f);
  F dent=press*G(d/37)*S(.51,.15,age);
  F rupture=S(.123f,.22f,age);
  F impulse=1-expf(-max(0.f,age-.14f)*2.72f);
  F radius=228*impulse;
  F tear=(12*n+7*f+13*sinf(12*turn)+16*sinf(5*turn+1.2f))*impulse;
  F scar=d-radius+tear;
  F rip=rupture*S(8,-11,scar);

  F twist=impulse*(.70f+.29f*n)*G(scar/41);
  F ax=(headX*cosf(twist)-headY*sinf(twist))*(1+.43f*dent);
  F ay=(headX*sinf(twist)+headY*cosf(twist))*(1+.43f*dent);
  F draw=1;
  F coverage=(1-rip)*S(.68f,.41f,age);
  // Keep sampling the deposited pigment at the first dimple. The
  // pressure front pulls those same layers across the lip of the tear.
  if(coverage>0){
   F lampShade=G(len((lx-8)/106,(ly-20)/98));
   F zone=G(len((lx-16)/137,(ly-33)/92));
   F rim=S(.65f,1.39f,sq(r0))*S(3.38f,1.21f,sq(r0));
   C under=c*(1-(.171f*zone+.13f*lampShade+.092f*zone*rim));
   C skin=material(under,922+ax,360+ay,t,n,m);
   skin=floatLamp::foldInk(skin,ax,ay,t);
   skin=skin+C{38,29,6}*(G(len((lx-13)/65,(ly-10)/61))*S(16.78f,16.41f,t)*(1+.12f*n));
   c=mix(c,skin*(1-.51f*dent),coverage);
   c=c+gold*(.28f*coverage*G((d-15)/5)*press);
  }
  if(age>0){
   F phase=S(.48f,2.45f,age);
   F R=55+168*impulse+12*phase;
   V p=lookup(dye,x+OX,y+OY);F xx=lx+drift.x,yy=ly+drift.y;
   V flow=(p-xy);
   F L=flow.norm();
   F ratio=.85f*S(0,.51f,age)/(1+.009f*L);
   xx+=flow.x*ratio;yy+=flow.y*ratio;
   F rad=len(xx,yy/(1-.28f*swell));
   F angle=atan2f(yy/(1-.28f*swell),xx);
   F rho=rad/R;
   F swirl=phase*(1-rho)*2.35f+impulse*(.36f*sinf(3*angle+rho*4+.23f*n+age)+.21f*sinf(7*angle-.8f*rho+phase*2));
   F w=angle+swirl;
   F A=cosf(w)*rho,B0=sinf(w)*rho;
   F l1=veins(.37f*A,.37f*B0,.58f*phase);
   F bands=14*A+11*B0+21*rho+f*.49f+l1*1.88f+n*.77f;
   F finger=powf(sat(.5f+.5f*cosf(9*angle+1.7f*sinf(5*angle)+2.3f*rho+1.1f*n)),4.f)*S(.34f,.92f,rho);
   F crest=rho-.788f+.089f*sinf(w*5+2*rho)+.058f*l1+.021f*n-.092f*finger*windowed(.16,.47,1.12,2.15,age);
   F pigment=sat(.53f+.31f*cosf(bands)+.21f*sinf(bands*.51f)+.1f*m);
   C plume=mix(C{128,5,18},C{249,76,27},pigment);
   F density;
   C picked=alpha(lamp,648+443*A+41*sin(bands*.75f),448+346*B0+16*l1,1287,1222,density);
   plume=mix(plume,picked,.67f*density);
   F strands=1.38f*bands+.44f*f+1.2f*B0+sin(6*A+4*rho);
   plume=mix(plume,white,.46f*G((sinf(strands*3.46f)+.984f)*17));
   F cream=S(.20f,.94f,sinf(bands*.65f+.97f))*S(.22f,.86f,rho);
   plume=mix(plume,ivory,sat(.82f*cream+.59f*G((cosf(bands*2.37f)-.97f)/.078f)));
   plume=mix(plume,gold,.74f*G((sinf(bands*1.25f)-.985f)/.037f));
   F hole=S(.12f,.23f,age)*S(1.14,.39,age)*G(d/(6+58*impulse));
   F throwOut=windowed(.19,.56,1.13,2.11,age);
   F filament=S(.065,-.033,abs(crest-.025f)-.007f);
   c=mix(c,mix(ruby,gold,.32f),filament*.38f*throwOut);
   if(age<2.65f && age>.22f){
     F e=angle*6.36619772f,band=floorf(e);
     int which=(int(band)+40)%40;
     F r1=inkRandom(which,89),r2=inkRandom(which,524);
     F travel=28+impulse*(140+124*r1)+36*phase-11*S(1.1,1.7,age);
     F offAngle=(e-band-.18f-.56f*r2)*.15708f;
     F L=len((rad-travel)/1.5f,offAngle*travel);
     F size=1.08f+3.63f*sq(r2);
     F vis=windowed(.22f+r1*.13f,.63f,1.18f+r1,2.48f,age);
     c=mix(c,mix(ruby,coral,r1),vis*S(size+1,size-1,L));
     c=c+white*(.62f*vis*G((L-size*.69f)/.72f)*S(.08f,0,offAngle));
   }
   #include "efflux.inc"
   c=c+white*(.07f*rupture*G(scar/3.3f)*S(.81,.2,age)+.23f*hole*G((d-21)/5));
   F wave=rad-323*age;
   c=c+white*((.043f*G(wave/8)-.055f*G((wave-8)/9)+.025f*G((wave+21)/10))*S(1.28,.32,age)*press);
  }
 }
