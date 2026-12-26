static F telemetry[12];
extern "C" void balance36(F*out){copy_n(telemetry,12,out);}
inline P3 operator+(P3 a,P3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline P3 operator-(P3 a,P3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline P3 operator*(P3 a,F s){return {a.x*s,a.y*s,a.z*s};}
inline P3 norm(P3 a){return a*(1/sqrtf(a.x*a.x+a.y*a.y+a.z*a.z+.00001f));}
inline P3 cross(P3 a,P3 b){return {a.y*b.z-b.y*a.z,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct Punt:Skiff{
 F time;
 Punt(Camera cam,F t,int w):Skiff(cam,t,w),time(t){
  Wave a=slopes(pos+keel*51),b=slopes(pos-keel*54);
  Wave p=slopes(pos+abeam*13),q=slopes(pos-abeam*14);
  F load=poleAge(t);
  pitch=.003f+.0068f*(a.h-b.h)+balance::q.pitch;
  roll=.023f*(p.h-q.h)+balance::q.roll;
  heave=-.47f+.371f*(a.h+b.h)+balance::q.heave-.115f*balance::press(load);
 }
 static P3 joint(P3 a,P3 b,P3 bend,F l1,F l2){
  P3 k=b-a;
  F d=max(.1f,sqrtf(k.x*k.x+k.y*k.y+k.z*k.z));
  F length=min(d,l1+l2-.08f);
  F l=(length*length+l1*l1-l2*l2)/max(2*length,.1f);
  P3 n=norm(cross(cross(k,bend),k));
  return a+k*(l/length)+n*sqrtf(max(.08f,l1*l1-l*l));
 }
 void stick(P3 a,P3 b,F r,F s,C col,int N=8){
  P3 d=norm(b-a);P3 u=norm(cross(d,abs(d.z)>.83f?P3{1,0,0}:P3{0,0,1})),v=cross(d,u);
  auto p=[&](int i){F h=i*2*PI/N;return u*cosf(h)+v*sinf(h);};
  for(int i=0;i<N;i++){
   P3 f=p(i),g=p(i+1),m=(f+g)*.5f;
   F l=.77f+.35f*max(-.86f,.82f*m.z-.47f*m.y+.31f*m.x);
   quad(a+f*r,b+f*s,b+g*s,a+g*r,col*l);
   triangle(b,b+f*s,b+g*s,col*.82f);
   triangle(a,a+f*r,a+g*r,col*.65f);
  }
 }
#include "fibre.inc"
 void body(){
  C umber{76,49,25},straw{177,132,76},oak{136,92,49},reed{184,147,87},ink{27,38,45},coat{52,79,82},red{177,54,22},skin{186,116,65};
  bind(DECK);
  // Irregular culms with lifting bow, knots, water-darkened tips and lashing.
  for(int i=0;i<13;i++){
   F y=(i-6)*3.03f+.26f*rnd(i,81);
   F back=-70.f+2.3f*rnd(i,42)+.123f*sq(i-6),front=74+3.4f*rnd(i,47)-.27f*sq(i-6);
   C hue=reed*(.78f+.141f*rnd(i,6));
   F r=1.46f+.082f*rnd(i,201);
   F l=back;
   for(int j=0;j<12;j++){
    F x=min(48.f,back+11*(j+1)+1.4f*rnd(j,i));
    F lean=S(-.57f,.14f,poleAge(time))-S(.15f,1.34f,poleAge(time))+S(2.22f,2.905f,poleAge(time));
    F shade=1-.55f*S(-68,-52,x)*S(3,-14,x)-.54f*G((x-12-14*lean)/12)*S(1,13,y)-.23f*G((x-33)/6)*G((y-11)/5);
    stick({l,y,.95f},{x,y,1.03f},r,r,hue*(shade*(.97f+.072f*rnd(i,j))));
    stick({x-.74f,y,1.01f},{x,y,1.01f},r+.08f,r+.1f,oak*shade,7);
    l=x;if(x>=48)break;
   }
   F h=3.65f+1.12f*rnd(i,11)+.037f*sq(i-6);
   F bow=front-8.3f;
   stick({48,y,1},{bow,y,1.32f+.18f*h},r,1.4f,hue*.87f);
   stick({bow,y,1.32f+.18f*h},{front,y,h},1.4f,1.29f,hue);
   stick({front,y,h},{front+.33f,y,h},.94f,.95f,umber);
  }
  for(F x:{-65.f,-47.f,-8.f,8.f,44.f,56.f}){
   bind(LASH,{x,0,0});F z=x>49?3.22f:2.44f;
   stick({x,-20,z},{x,20,z},.81f,.77f,umber);
   for(int i=-6;i<=6;i+=2){
    F y=i*3;stick({x-1.37f,y-1.36f,z+.75f},{x+1.37f,y+1.36f,z+.75f},.52f,.52f,oak,5);
   }
  }
  bind(NONE);block(-52,-10,-16,16,2.66f,3.43f,umber);
  // Reed canopy: narrow overlapping strips, interior, arched battens and rim.
  auto arc=[](F x,int j,F r){F a=j*PI/28;F slope=(x+31)/22;
   F height=1.18f+.035f*slope-.025f*cosf(.156f*x+.48f*a);
   return P3{x-6.8f+1.54f*sinf(a)-.93f*G((x+52)/4)*cosf(4*a),r*cosf(a)*(1+.04f*slope),6.24f+height*r*sinf(a)+.63f*cosf(.118f*x)+.21f*cosf(.56f*x+a)};};
  for(int j=0;j<28;j++){
   for(int i=0;i<12;i++){
    F x=-53+3.68f*i;
    C tone=straw*(.41f+.68f*sinf(j*.101f)+.047f*rnd(i,j)+.061f*rnd(i,0));
    bind(ROOF);quad(arc(x,j,17),arc(x+3.7f,j,17),arc(x+3.7f,j+1,17),arc(x,j+1,17),tone);
    bind(NONE);quad(arc(x,j,16.6f),arc(x+3.7f,j,16.6f),arc(x+3.7f,j+1,16.6f),arc(x,j+1,16.6f),umber*.58f);
   }
   for(F x:{-51.f,-46.f,-22.f,-9.f})stick(arc(x,j,17),arc(x,j+1,17),.46f,.46f,umber,6);
   stick(arc(-9,j,17.4f),arc(-9,j+1,17.4f),.35f,.35f,reed,5);
  }
  for(F x:{-52.f,-32.f,-10.f}){
   for(int j:{0,28}){
    P3 roof=arc(x,j,16.8f);
    stick({x-6.8f,j==0?15.6f:-15.6f,2},roof,1.06f,.86f,umber);
    stick(roof,roof+P3{.4f,.16f,1.7f},1.14f,.86f,reed);
   }
  }
  for(int j:{0,28})stick(arc(-53,j,17),arc(-8,j,17),.92f,.87f,oak);
  for(int x=-47;x<=-21;x+=3){
   F h=5.1f+1.8f*rnd(x,81);
   stick({F(x),11,3},{F(x+2),11,h},1.96f,1.73f,umber*.74f,6);
  }
  // Frayed reed fringe and three fibre ropes over the shelter.
  for(int i=0;i<112;i++){
    F x=-53+.397f*i;
    P3 a=arc(x,0,17);
    stick(a,a+P3{-.47f,.24f,-1.36f-1.30f*rnd(i,3)},.18f,.1f,oak*(.77f+.27f*rnd(i,35)),4);
  }
  for(int i=0;i<29;i++){
   F x=-53+1.48f*i+.44f*rnd(i,17);
   for(int j=0;j<26;j++){
    P3 p=arc(x,j,17.19f),q=arc(x+.22f*rnd(i,j),j+1,17.19f);
    stick(p,q,.12f,.13f,straw*(.72f+.31f*rnd(i,j)+.23f*rnd(i,0)),4);
   }
  }
  // Bound fishing creel, rope coil and a worn length of vermilion cloth.
  bind(WICKER);basket({-9.8f,-5,2.84f});bind(CORD);
  for(int i=0;i<72;i++){
   auto ring=[](int i){F f=i*.268f,r=3.08f+i*.043f;return P3{-.45f+r*cosf(f),6+.81f*r*sinf(f),3.12f+.25f*sinf(.4f*i)};};
   stick(ring(i),ring(i+1),.5f,.49f,straw,5);
  }
  bind(NONE);for(int i=0;i<7;i++){
   auto rag=[&](int k){return P3{-15.8f-.69f*k+.53f*cosf(k+time*4),16.9f+.6f*k,14.f-k*1.41f+.46f*sinf(.61f*k+4*time)};};
   P3 a=rag(i),b=rag(i+1);
   quad(a,b,b+P3{2.44f,.28f,.13f},a+P3{2.51f,.25f,.31f},red*(.82f+.19f*rnd(i,27)));
  }
  // A slack, knotted fishing net left to drain, breaking the stern silhouette.
  auto rope=[&](int i,int j){
   F u=i/13.f,v=j/19.f;
   F tail=S(.56f,.97f,v);
   return P3{-64+15*u+1.07f*sin(v*8.1f+u*3)-2.1f*tail,
     -12+32*v+1.85f*sin(u*5.1f+v*12),
     3.22f+5.81f*sin(PI*u)*sin(PI*v)+.75f*cosf(17*u+8*v)-2.66f*tail};
  };
  for(int i=0;i<13;i++)for(int j=0;j<19;j++){
   P3 a=rope(i,j),b=rope(i+1,j+1);C flax=C{113,102,73}*(.84f+.25f*rnd(i,j));
   stick(a,b,.26f,.25f,flax,4);
   stick(rope(i,j+1),rope(i+1,j),.24f,.22f,flax*.83f,4);
  }
  stick({-54,-15,4},{44,-16,4},.83f,.74f,oak);
  // Feet planted, centre of gravity travels rearward as the pole loads.
  F a=poleAge(time),wet=poleWet(time);
  F reach=balance::reach(a),dip=balance::press(a);
  F transfer=balance::shift(a),push=S(.02f,.62f,a)*S(1.21f,.85f,a);
  F lift=S(.92f,1.36f,a)*S(1.91f,1.48f,a);
  F pull=S(.31f,.94f,a)*S(1.49f,1.13f,a);
  F inhale=.39f*sin(3.11f*time-.11f);
  F shoulder=1.04f*sin((a+.55f)*2.228f)+1.82f*lift+inhale+.66f*G((a-1.225f)/.115f);
  F haul=S(.28f,.93f,a)*S(1.63f,1.05f,a);
  F check=S(.95f,1.19f,a)*S(1.48f,1.32f,a);
  F yield=G((a-1.182f)/.136f)-.54f*G((a-1.402f)/.174f);
  F braceBack=G((a-.74f)/.324f);
  F bend=balance::press(a-.111f);
  F breathe=S(2.21f,3.46f,a);
  F easeOff=S(3.01f,4.58f,a);
  F waist=balance::shift(a-.089f);
  F sleeve=balance::press(a-.167f);
  F brace=S(.089f,.49f,a)*S(1.15f,.67f,a);
  P3 hip{25.4f+4.27f*transfer-1.31f*haul+.67f*yield+.66f*check,5.55f+1.72f*dip,23.71f-4.05f*dip+.57f*yield-1.21f*pull+.49f*check};
  F ease=S(.25f,1.3f,a)*S(2,1.42f,a);
  P3 chest=hip+P3{6.47f*waist+2.39f-2.03f*ease+.86f*yield-.87f*haul-1.08f*breathe,1.31f+3.28f*bend-.58f*check+.57f*lift,14.82f-2.38f*bend+.61f*yield-.66f*ease+inhale};
  V uv=poleAt(time); F entering=S(33.1f,32.68f,time);
  P3 tip{uv.x,uv.y,(1-wet)*(7.27f+1.85f*shoulder+3.1f*G((a-1.4f)/.275f)-3.11f*entering+2.17f*S(1.26f,1.82f,a))-uv.x*pitch-uv.y*roll-heave};
  F across=S(26,6,uv.x-chest.x);

  P3 grip=chest+P3{-7.25f-.86f*G((time-35.5f)/.33f)-4.26f*across+1.05f*G((a-1.055f)/.21f)*S(34.3f,34.8f,time)+.64f*reach-.98f*entering,7.12f-.77f*G((a-1.02f)/.205f)*S(34.3f,34.8f,time)+1.43f*brace+1.86f*easeOff,-2.88f-1.46f*dip+shoulder-1.14f*easeOff};
  if(!mirror&&!light){
   F obs[]={heave,pitch,roll,hip.x,hip.z,chest.x,chest.z,tip.x,tip.y,tip.z+heave+tip.x*pitch+tip.y*roll,grip.x,grip.z};
   copy_n(obs,12,telemetry);
  }
  P3 dir=norm(grip-tip);
  for(F side:{-1.f,1.f}){
   P3 foot{25+7.12f*side,6.05f+3.89f*side,3.64f},pelvis=hip+P3{2.1f*side,.41f*side,0};
   P3 knee=joint(foot,pelvis,{.85f,.55f+.43f*side,.23f},10.71f,11.08f);
   P3 cuff=foot*.56f+knee*.44f;
   bind(CLOTH,foot,foot+P3{3,1,0},8);
   stick(foot,foot+P3{3.74f,2.2f,-.11f},1.46f,1.5f,ink);
   bind(CLOTH,foot,cuff,6);stick(foot,cuff,1.24f,1.57f,skin);
   bind(CLOTH,cuff,knee,side>0?2:3);linen(cuff,knee,2.2f,2.75f,.45f,ink*1.4f,side);
   stick(cuff,cuff*.75f+knee*.25f,2.65f,2.54f,ink*1.9f);
   bind(CLOTH,knee,pelvis,side>0?2:3);linen(knee,pelvis,2.88f,3.56f,.49f,ink*1.29f,side);
   stick(knee,knee+P3{-.4f,0,1.29f},2.78f,3.1f,ink*1.25f);
   P3 shoulderJoint=chest+P3{side*(3.88f-1.42f*across+.53f*braceBack),side*(2.5f+1.45f*across),-1.11f-side*(1.23f+.53f*braceBack-.41f*yield)};
   F slide=side<0?4.38f+1.22f*reach-.87f*pull+.85f*lift:-4.78f-.65f*reach+.85f*push+.32f*lift;
   F pressure=side<0?brace:sleeve;
   P3 shaft=grip-tip;
   F gl=sqrtf(shaft.x*shaft.x+shaft.y*shaft.y+shaft.z*shaft.z);
   F high=gl+4.38f+1.22f*reach-.87f*pull+.4f*lift+.43f*brace+.47f*easeOff;
   F travel=high-53.54f;
   slide+=side>0 ? 1.47f*G((time-32.455f)/.112f)+3.56f*S(34.47f,35.18f,time)*S(35.60f,35.25f,time):0;
   F offset=slide+.45f*side*lift-.43f*side*pressure-.47f*side*easeOff-.5f*(travel+sqrtf(travel*travel+.32f));
   P3 hand=grip+dir*offset;

   if(audit42){P3 d=hand-shoulderJoint;audit42[side<0?1:100001]=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);}
   P3 elbow=joint(shoulderJoint,hand,{side*(.78f+.18f*pressure),.16f-.27f*ease,-1},8.45f,8.52f);
   bind(CLOTH,shoulderJoint,elbow,4);
   linen(shoulderJoint,elbow,2.89f,2.3f,.28f,coat,side);
   P3 wrist=elbow*.64f+hand*.36f;
   bind(CLOTH,elbow,wrist,5);
   linen(elbow,wrist,2.53f,2.24f,.16f,coat*1.1f,3+side);
   bind(CLOTH,wrist,hand,6);
   stick(elbow*.74f+hand*.26f,hand,1.61f,.93f,skin);
   stick(hand-dir*1.32f,hand+dir*1.31f,1.42f,1.39f,skin);
   stick(hand+P3{side*.86f,.5f,0},hand+dir*.94f+P3{-.36f,.74f,.23f},.62f,.53f,skin);
   for(int finger=0;finger<4;finger++){
    P3 u=hand+dir*((finger-1.5f)*.54f);
    F f=.86f+.09f*sin(1.25f*finger);
    stick(u+P3{-.77f*side,f,.44f},u+P3{.84f*side,1.21f*f,.18f},.326f,.25f,skin*(.84f+.041f*finger),5);
   }
  }
  bind(CLOTH,hip-P3{0,0,6.36f},hip,1);
  linen(hip-P3{.47f*transfer,0,6.36f},hip+P3{0,0,2.51f},6.66f,5.12f,.33f,coat*.91f,.47f);
  bind(CLOTH,hip,chest,0);
  linen(hip,chest,5.23f,5.57f,.86f,coat,1.34f);
  linen(chest-P3{0,0,3.7f},chest+P3{0,0,2.19f},5.94f,3.18f,.21f,coat*1.09f,1.9f);
  bind(CLOTH,hip,chest,7);stick(hip,hip+P3{0,0,2.17f},5.84f,5.68f,red);
  bind(FACE,chest);
  stick(chest,chest+P3{1,1.38f,7.7f},2.42f,3.32f,skin*.84f);
  stick(chest+P3{1,1,3.7f},chest+P3{1,1,7.32f},2.79f,3.32f,skin*.86f,14);
  bind(NONE);stick(chest+P3{1,1,7.1f},chest+P3{1,1,9.1f},3.58f,2.7f,umber*.53f);
  bind(REED,chest);
  // Weathered straw rain cape over indigo cotton. The front remains
  // open so the hands can slide down the pole.
  for(int i=0;i<190;i++){
   F theta=2.07f+5.17f*i/189;
   P3 n{cosf(theta),sinf(theta),0};
   F shift=.46f*sin(4*theta+time*2.47f)*(.58f+ease)+.8f*(waist-transfer);
   F sag=.69f+.23f*cos(theta*3)+.06f*rnd(i,1);
   P3 collar=chest+n*2.62f+P3{.14f,.18f,3.74f};
   P3 back=chest+n*6.51f+P3{-.18f,.15f,.75f+.42f*sin(3*theta)};
   P3 end=chest+n*(7.33f+1.55f*sag+.49f*rnd(11,i))+P3{-1.44f-2*transfer+shift,-2.4f,-(6.12f+5.03f*sag+2.51f*rnd(i,55))};
   C fibre=C{149,111,64}*(.9f+.25f*rnd(i,12)+.093f*cos(theta*4));
   stick(collar,back,.24f,.38f,fibre,4);
   P3 middle=back*.46f+end*.54f+n*(.61f+.34f*rnd(i,8));
   stick(back,middle,.34f,.25f,fibre*.94f,5);
   stick(middle,end,.27f,.049f,fibre*.83f,4);
  }
  bind(HAT,chest+P3{0,0,8});strawHat(chest+P3{1.61f+.63f*transfer,.56f,8.61f-.76f*dip-.47f*G((a-1.22f)/.165f)},waist+.44f*bend-.35f*ease+.13f*lift-.13f*easeOff);
  // Wet foot of the punt pole. Both grips and the meniscus use this axis.
  bind(STAFF);P3 end=tip+dir*55.8f;
  F stain=S(34.42f,35.16f,time)*S(35.91f,35.48f,time);
  stick(tip,tip+dir*2.16f,1.08f,1.f,mix(C{92,63,33},C{248,185,73},stain*.92f));
  stick(tip+dir*2.16f,tip+dir*7,1.0f,.9f,C{123,87,39});
  stick(tip+dir*7,end,.84f,.54f,C{209,156,82});
  for(F z:{9.f,23.f,39.f,55.f})stick(tip+dir*z,tip+dir*(z+.74f),1.028f,.95f,oak,6);
 }
};
