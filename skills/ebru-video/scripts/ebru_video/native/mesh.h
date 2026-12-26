static F* audit42=nullptr;
struct P3{F x,y,z;};
struct Pixel{F d; C color;};
struct Skiff{
 Camera cam;V pos;F ratio;int cx,cy;
 static constexpr int K=3; int SZ;
 vector<Pixel> buf;
 static constexpr int D=672;
 vector<F> map=vector<F>(D*D,-100);
 bool light=false;
 F now;
 V sunDir;
 void cast(U*dst,int w,int h){
  F k=1280.f/w;
  V centre=cam.project(pos);
  int r=ceilf(131*cam.z/k);
  for(int j=max(0,int(centre.y/k)-r);j<min(h,int(centre.y/k)+r);j++)for(int i=max(0,int(centre.x/k)-r);i<min(w,int(centre.x/k)+r);i++){
   V p=cam.plane((i+.5f)*k,(j+.5f)*k);
   V u=p-pos;
   F x=dot(u,keel),y=dot(u,abeam);
   if(y<12||y>100||x< -108||x>72)continue;
   Wave q=slopes(p);
   F cover=1-shade(P3{x+q.x*39+q.h,y+q.y*44,.08f});
   if(!cover)continue;
   F obscured=cover*(.18f+.24f*dawn::insolation)*S(94,33,y);
   U*pix=dst+3*(j*w+i);
   pix[0]*=1-obscured;pix[1]*=1-.81f*obscured;pix[2]*=1-.58f*obscured;
  }
 }
 P3 proj(P3 p){
  return {336+3.3f*(p.x-sunDir.x*p.z),134+3.3f*(p.y+sunDir.y*p.z),p.z};
 }
 F shade(P3 v){
  P3 q=proj(v);
  int i=q.x,j=q.y;
  if(i<4||i>=D-4||j<4||j>=D-4)return 1;
  F c=0;
  for(int y=-2;y<=2;y+=2)for(int x=-2;x<=2;x+=2){
   F h=map[(j+y)*D+i+x]-v.z;
   c+=S(.52f,2.52f,h);
  }
  return 1-.58f*c/9;
 }
 F pitch,roll,heave=0;
 // Material sections for articulated cloth, skin, and individual culms.
 enum Mat {NONE,DECK,ROOF,WICKER,CORD,HAT,CLOTH,FACE,REED,LASH,STAFF};
 Mat mat=NONE;
 P3 ref{},axis{0,0,1};F size0=1; int nref=0;
 C lookup(P3 p,C paint){
  using namespace surface36;
  F x=p.x,y=p.y,z=p.z;
  C tone=paint;
  switch(mat){
   case DECK:{
    F u=1094+13.74f*x;
    F v=432+6.05f*y-(z-1.65f)*5.75f;
    if(x>50)v-=64*powf(S(50,74,x),2.2f);
    // use the exposed planks for the small area under the shelter
    if(u<945)u+=u<565?1000:415;
    // Do not duplicate the source lashings; the actual bindings are separate geometry.
    if(abs(u-1316)<41)u=1273-abs(u-1316);
    if(abs(u-1777)<43)u=1729-abs(u-1777);
    if(u>1980)u=1980-(u-1980)*.77f;
    if(u<977)u=977+(977-u);
    F cane=noise(.07f*x,.31f*y);
    tone=sample(bamboo,u+12*cane,v+4.1f*cane,paint,.73f,1.04f);
    F foot1=G((x-18)/4.4f)*G((y-3.6f)/2.1f);
    F foot2=G((x-34.8f)/4.3f)*G((y-10.6f)/2.42f);
    F basket=G((x+6)/6.2f)*G((y-8)/8.6f);
    F dark=sat(.61f*max(foot1,foot2)+.42f*basket+.43f*S(7,-22,x));
    F wet=G((x-37)/26)*S(6,18,y);
    tone=tone*(1-dark-.19f*wet)+C{24,26,21}*wet*G((z-2.35f-.22f*cane)/.19f);
    tone=tone*(.93f+.07f*noise(x*.046f,y*1.45f));
   }break;
   case LASH:tone=sample(bamboo,1317+11*(x-ref.x),427+5.7f*y,paint,.68f,.70f);break;
   case ROOF:{
    F k=sat((x+60)/43);
    F u=129+455*k+2.96f*(z-3);
    F v=518-14.82f*(z-2.35f)+1.35f*(y-16);
    if(y<0)v=127+7.f*(-y);
    F straw=noise(.48f*x,.21f*z+.37f*y);
    u+=3.9f*noise(.31f*x,.21f*y);v+=3.15f*straw;
    tone=sample(bamboo,u,v,paint,.87f,y<0?.64f:.96f);
    tone=tone*((.68f+.32f*S(7,20,z))*(1+.08f*straw));
   }break;
   case WICKER:tone=sample(bamboo,715+(x+10)*12.1f,499-16.4f*(z-3),paint,.81f,1.27f);break;
   case CORD:tone=sample(bamboo,858+8.1f*x,467+8.f*(y-6),paint,.83f,.98f);break;
   case HAT:{
    F u=(x-ref.x)/9.2f,v=(y-ref.y)/9.2f;
    F theta=atan2f(v,u);
    F r=hypotf(u,v);
    F weave=sin(109*r+1.1f*sin(13*theta)+.6f*sin(37*theta));
    tone=sample(person,1128+105*u,73-34*u+39*v-2.91f*(z-ref.z),paint,.64f,.96f);
    tone=tone*(.87f+.078f*weave+.068f*sin(48*theta+.6f*weave)+.13f*S(-.42f,.55f,u-v));
   }break;
   case FACE:tone=sample(person,407+13*(x-ref.x),164-13.45f*(z-ref.z-2),paint,.88f,1.13f);break;
   case CLOTH:{
    F dx=x-ref.x,dy=y-ref.y,dz=z-ref.z;
    F f=sat((dx*axis.x+dy*axis.y+dz*axis.z)/size0);
    F u=404+13.44f*dx,v=433-192*f;
    if(nref==1){u=405+13*dx;v=558-123*f;}
    if(nref==2||nref==3){u=(nref==2?338:464)+11.1f*(dx-.48f*dy);v=821-207*f;}
    if(nref==4){u=548+4.21f*dx;v=318+93*f;}
    if(nref==5){u=233+3.1f*dx;v=426-90*f;}
    if(nref==6){u=233+3.2f*dx;v=451+94*f;}
    if(nref==7){u=423+9.66f*dx;v=452+4*dy;}
    if(nref==8){u=292+4.7f*dx;v=957+3*dy;}
    u+=5.6f*noise(.37f*dy,.31f*dz);
    tone=sample(person,u,v,paint,nref==6?.84f:.91f,nref<6?1.18f:.96f);
    if(nref<=5)tone=tone*(.97f+.114f*noise(dx*1.1f+.24f*dz,.46f*dy+.37f*dz));
   }break;
   case REED:tone=sample(person,1084+12*(x-ref.x),234-13*(z-ref.z),paint,.81f,1.17f);break;
   case STAFF:tone=sample(bamboo,1108+11*z,333+1.2f*noise(x,y),paint,.6f,1.23f);break;
   default:return paint;
  }
  return tone;
 }
 void bind(Mat section,P3 a={},P3 b={},int n=0){
  mat=section;ref=a;nref=n;axis={b.x-a.x,b.y-a.y,b.z-a.z};size0=max(.01f,axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
 }
bool mirror=false;
 Skiff(Camera camera,F t,int w):cam(camera),pos(craft(t)),ratio(K*w/1280.f),SZ(6*int(21+cam.z*ratio*37)),buf(SZ*SZ,{-500,{}}){
  now=t;
  V a=farCam.plane(dawn::X,dawn::Y);
  V l=unit(a-pos);
  F slope=1.93f-.29f*dawn::rise(t);
  sunDir={dot(l,keel)*slope,-dot(l,abeam)*slope};
  V q=cam.project(pos);
  cx=int(q.x*ratio)-SZ/2;cy=int(q.y*ratio)-SZ/2;
  pitch=.072f+.012f*sinf(22*t)+.018f*sinf(14*t+.5f);roll=.064f*sinf(8.4f*t);
 }
 P3 vertex(P3 p){
  V q=pos+keel*p.x+abeam*p.y;F h=p.z+p.x*pitch+p.y*roll+heave;
  if(mat==DECK||mat==LASH){
   F end=S(29,71,abs(p.x));
   F load=balance::press(poleAge(now));
   h+=end*(.36f*slopes(q).h+.17f*noise(p.y*.24f,p.x*.026f))-.28f*load*G((p.x-21)/20)*S(-9,11,p.y);
  }
  if(mirror)h=-h*.89f;
  V a=cam.project(q,h);return {a.x*ratio-cx,a.y*ratio-cy,(q.y-pos.y)*cam.co+h*cam.si};
 }
 void triangle(P3 a,P3 b,P3 c,C paint){
  if(audit42){
   if(mat==HAT || mat==STAFF){
    F* list=audit42+(mat==STAFF?100000:0);
    for(auto v:{a,b,c}){
     V world=pos+keel*v.x+abeam*v.y;
     V q=cam.project(world,v.z+v.x*pitch+v.y*roll+heave);
     int k=int(++list[0]); if(k<50000){list[2*k]=q.x*1.5f;list[2*k+1]=q.y*1.5f;}
    }
   }
   return;
  }
  P3 va=a,vb=b,vc=c;
  int size=light?D:SZ;
  if(light){a=proj(a);b=proj(b);c=proj(c);}
  else {a=vertex(a);b=vertex(b);c=vertex(c);}
  F x=b.x-a.x,y=b.y-a.y,u=c.x-a.x,v=c.y-a.y,det=x*v-y*u;
  if(abs(det)<.001f)return;
  for(int j=max(0,int(min({a.y,b.y,c.y})));j<=min(size-1,int(max({a.y,b.y,c.y})));j++)
   for(int i=max(0,int(min({a.x,b.x,c.x})));i<=min(size-1,int(max({a.x,b.x,c.x})));i++){
    F s=((i-a.x)*v-(j-a.y)*u)/det,r=((j-a.y)*x-(i-a.x)*y)/det;
    if(s<-.001f||r<-.001f||r+s>1.001f)continue;
    F depth=a.z+(b.z-a.z)*s+(c.z-a.z)*r;
    if(light){auto&h=map[j*D+i];h=max(h,depth);continue;}
    auto&p=buf[j*SZ+i];
    if(depth<=p.d)continue;
    P3 v{va.x*(1-s-r)+vb.x*s+vc.x*r,va.y*(1-s-r)+vb.y*s+vc.y*r,va.z*(1-s-r)+vb.z*s+vc.z*r};
    F sun=mirror?.71f:shade(v);
    F grain=noise(v.x*.39f+.26f*v.z,v.y*2.14f+v.z*2.1f);
    F age=noise(v.x*.093f+v.y*.086f,v.z*.29f+v.y*.37f);
    F contact=S(3.24f,-.11f,v.z);
    C material=lookup(v,paint);F scuff=.956f+.047f*grain+.057f*age;
    if(v.z<3.46f && (v.x< -10 || v.y<20.6f)){
     V world=pos+keel*v.x+abeam*v.y;
     F immersion=v.z+v.x*pitch+v.y*roll+heave-.73f*slopes(world).h-.19f;
     F brim=S(9,18,abs(v.y));
     auto waterline=pool::at(world);
     immersion-=brim*clamp(.47f*waterline.h+.09f*waterline.v.y+.16f*age,-.25f,.51f);
     if(immersion<-.115f+.22f*grain)continue;
     if(mat==DECK){
      Wave ripple=slopes(world);
      F wetline=G((immersion-.32f-.23f*grain)/.32f);
      F sparkle=G((ripple.y-.018f-.05f*ripple.x)/.064f);
      material=mix(material,C{91,137,145},.49f*S(.97f,.2f,immersion));
      material=material+C{152,134,93}*(wetline*(.29f+.71f*sparkle));
     }
     F film=S(2.61f,.08f,immersion);
     scuff*=1-.52f*film;
     material=material+C{39,36,23}*(G((immersion-.22f)/.27f)*sat(.61f+.59f*grain));
    }
    C tone=material*(scuff*(.18f+.82f*sun))+C{8,23,29}*(1-sun);
    tone=mix(tone,C{20,40,55},contact*.56f);
    F rim=S(6,25,v.z)*S(.71f,1,sun)*(.27f+.76f*dawn::insolation);
    F sunlit=(.26f+.74f*sat((paint.r-47)/124))*rim;
    tone=tone+C{20,11,3}*sunlit+C{14,7,1}*(sun*dawn::insolation);
    F returnLight=G((v.y-12)/22)*G((v.z-8)/18);
    F flicker=noise(v.x*.052f+1.35f*now,.19f*v.z-.63f*now);
    tone=tone+C{13,17,18}*(returnLight*(.59f+.45f*flicker));
    tone=mix(tone,C{53,81,96},.058f*(1-sun));
    if(mat==CLOTH||mat==FACE||mat==REED){
      F lee=S(28,43,v.z);
      F overhang=G((v.x-26)/10)*G((v.z-40)/6);
      tone=tone*(.91f-.28f*overhang)+C{0,2,3}*lee;
    }
    p={depth,tone};
   }
 }
 void quad(P3 a,P3 b,P3 c,P3 d,C paint){triangle(a,b,c,paint);triangle(a,c,d,paint);}
 void block(F a,F b,F u,F v,F z,F h,C col){
  quad({a,u,h},{a,v,h},{b,v,h},{b,u,h},col);
  quad({a,v,z},{a,v,h},{b,v,h},{b,v,z},col*.69f);
  quad({b,v,z},{b,v,h},{b,u,h},{b,u,z},col*.77f);
  quad({a,u,z},{a,u,h},{a,v,h},{a,v,z},col*.58f);
 }
 void blend(U*dst,int w,int h,F amount){
  for(int j=max(0,(cy+K-1)/K);j<min(h,(cy+SZ)/K);j++)for(int i=max(0,(cx+K-1)/K);i<min(w,(cx+SZ)/K);i++){
   C sum{};int n=0;
   for(int b=0;b<K;b++)for(int a=0;a<K;a++){
    int x=i*K+a-cx,y=j*K+b-cy;
    if(mirror){
     V p=cam.plane(i*K/ratio,j*K/ratio);Wave wave=slopes(p);
     x+=int((wave.x*61+wave.h*1.46f)*ratio);y+=int(wave.y*66*ratio);
     if(x<0||x>=SZ||y<0||y>=SZ)continue;
    }
    Pixel &q=buf[y*SZ+x];if(q.d> -490){sum=sum+(mirror?q.color*.51f+C{4,22,26}:q.color);n++;}
   }
   if(!n)continue;
   if(!mirror&&raft){
    F tex=noise(.47f*(i*K-cx)/ratio,.63f*(j*K-cy)/ratio);
    sum=sum*(.952f+.012f*tex)+C{2,4,6}*n;
    // Sky wrap along the silhouette, sampled at three times resolution.
    int x=i*K+1-cx,y=j*K+1-cy;
    if(x>=4 && y>=5 && x<SZ-6 && y<SZ-6){
     F edge=0;
     for(int n0=1;n0<6;n0++)edge+=buf[(y-n0)*SZ+x+n0/2].d< -490;
     // Short-range depth differences darken seams, while exposed
     // fibres and lifted edges receive soft morning backlight.
     F z=buf[y*SZ+x].d;
     F cavity=0,air=0;
     if(z> -490){
      F step=clamp(cam.z*ratio*.48f,1.5f,9.f);
      for(int a=0;a<12;a++){
       F angle=a*2.3999632f;
       F radius=step*(.82f+.51f*(a%4));
       int u=x+roundf(radius*cosf(angle)),v=y+roundf(radius*sinf(angle));
       if(u<0||v<0||u>=SZ||v>=SZ)continue;
       F dz=buf[v*SZ+u].d-z;
       F scale=radius/(cam.z*ratio);
       cavity+=S(.57f,2.6f,dz/scale)*S(13,3,dz);
       air+=S(.7f,2.7f,-dz/scale)*sat(.61f*cosf(angle)-.83f*sinf(angle));
      }
     }
     sum=sum*(1-.51f*cavity/12);
     F halo=(.28f+.78f*dawn::unobstructed)*(.4f*edge/5+.6f*air/4.2f);
     sum=sum+C{79,51,18}*(halo*n);
    }
   }
   U*p=dst+3*(j*w+i);C c=mix({F(p[0]),F(p[1]),F(p[2])},sum*(1.f/n),amount*n/(K*K));
   p[0]=clamp(c.r,0.f,255.f);p[1]=clamp(c.g,0.f,255.f);p[2]=clamp(c.b,0.f,255.f);
  }
 }
};
inline void mark(U*buf,int w,int h,V at,F radius,C ink,F opacity){
 F k=w/1280.f;at=at*k;F r=max(.73f,k*radius);
 for(int j=max(0,int(at.y-r-1));j<=min(h-1,int(at.y+r+1));j++)for(int i=max(0,int(at.x-r-1));i<=min(w-1,int(at.x+r+1));i++){
  F d=sq((at.x-i)/r)+sq((at.y-j)/(r*.81f));
  F a=opacity*sat(1-.54f*d)*sat(.48f+k*radius*.72f);
  if(a<=0)continue;
  U*p=buf+(j*w+i)*3;
  p[0]=lerp(p[0],ink.r,a);p[1]=lerp(p[1],ink.g,a);p[2]=lerp(p[2],ink.b,a);
 }
}
