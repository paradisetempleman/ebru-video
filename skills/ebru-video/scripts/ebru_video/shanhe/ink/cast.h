static int dropFrame;
inline F heightAt(V xy,F r,Cam c){
 F t=c.t;
 V waterPosition=xy;
 xy=xy+ripplebed::shift(xy,c);
 F level=ripplebed::sample(waterPosition);
 F flatten=1-S(25.8,27.54,t);
 if(flatten<.00001f)return level;
 F z=t<2.86?splash(xy,r,0,c)*(1-.48f*S(1.36,1.71,t)):0;
 F rawX=xy.x+OX,rawY=xy.y+OY;
 if(t<7.96f&&xy.x<638&&xy.y>80&&t>.29){
  F wx=0,wy=0;
  if(t>1.3f)seaFilm(cream,xy,c,wx,wy);
  V d=blueSource(xy+V{wx*7.2f,wy*11.6f}*(windowed(1.28f,1.7f,2.4f,5.86f,t)*(1-c.pin.contact*G((waterPosition-c.pin.pos).norm()/19))),t);
  F radius=24+313*powf(1-expf(-1.53f*(t-.273f)),.79f);
  F L=d.norm(),q=L/radius;if(q<1.74f)q=edgeAt(d,radius,t-.273f).rho;
  F relief=(.79f+.14f*G((q-.96f)/.069f))*S(1.032f,.89f,q)+.93f*wy*S(1.04f,.81f,q)*S(5.9,2.3,t);
  z+=relief*windowed(.3,1.14,4.2,7.93,t);
 }
 if(t>2.55){
  V uv=xy+localOffset(xy,t)*(xy.x<740?.42f:.64f);
  if(uv.x>=0&&uv.y>=0&&uv.x<1280&&uv.y<720){
   F thin=sampleGrid(small,uv.x,uv.y),bulk=sampleGrid(wide,uv.x,uv.y);
   F onLand=S(755,685,uv.x);
   F lampLayer=windowed(12.51,13.88,17.27,17.53,t)*(1-onLand);
   F peak=onLand*S(470,224,uv.y);
   z+=(thin*(.61f-.43f*onLand)+bulk*(1.36f-1.01f*onLand+.72f*peak+2.9f*(1-onLand)))*(1-lampLayer)*S(1,23,uv.x)*S(0,16,uv.y)*S(720,697,uv.y);
  }
  z+=.52f*sampleField(tension,rawX,rawY)+.34f*sampleField(energy,rawX,rawY);
 }
 if(t>=12.5&&t<20&&xy.x>586){
  F a=t-16.625f;
  V p=xy-V{922,360};
  F rr=sq(p.x/113)+sq(p.y/86);
  F lift=floatLamp::height(xy,t)*S(.56f,.11f,a);
  F cleft=(xy-V{932,346}).norm();
  F dent=G(cleft/31)*windowed(.0,.16,.21,.46,a);
  z+=lift*(1-.76f*dent);
  if(a>0){
   z+=ripple(cleft+4*noise(xy.x*.29f,xy.y*.35f),a,302,18,1.37f)+ripple(cleft,a-.19f,185,20,.8f);
   z+=windowed(.16,.5,1.02,1.98,a)*(3.6f+.59f*sin(.23f*cleft+2*t+noise(xy.x*.21f,xy.y*.27f)*2))*S(1.1f,.76f,sq(p.x/160)+sq(p.y/119));
  }
 }

 if(t>18.3f)z+=.57f*letterHeight(xy);return level+(z+lake::thick(xy,t))*flatten;
}
#include "capillary.inc"
extern "C" void render(B*buf,int w,int h,int frame){
 int id=frame*6;
 while(tick<id)advance(++tick);
 F t=id*step;
 floatLamp::prepare(frame);stepInk(frame);mass();lake::evolve(id);stepWriting(frame);vermilion::evolve(t);ripplebed::prepare(frame);
 if(w==0)return;
 Key needle=path[id];needle.z=liftOff(needle.contact);auto q=curves[frame*4];
 F si=.594f+.058f*S(.8,3.5,t)+.101f*S(4.38,7.5,t)+.055f*S(10.1,13.6,t)+.066f*S(18.9,23.8,t)+.126f*S(24.9,27.88,t);
 si=sat(si);
 Cam c{t,q.zoom,si,sqrtf(sat(1-si*si)),q.cam,needle};
 tipHeight=heightAt(needle.pos,(needle.pos-origin).norm(),c);
 tipScreen=projection(needle.pos,tipHeight+needle.z,c);
 wetLift(c);
 Key priorTip=path[max(0,id-2)];
 V lag=projection(priorTip.pos,tipHeight+liftOff(priorTip.contact),c)-tipScreen;
 shutter=tipScreen+lag*(1.f/(1+lag.norm()*.029f));
 F ratio=w/1280.f,dt=1/(ratio*c.scale*c.si);
 std::atomic<int> nextX(0);
 auto job=[&](int k){
  vector<C> col(h);
  for(int x0=nextX.fetch_add(16);x0<w;x0=nextX.fetch_add(16))for(int i=x0;i<min(w,x0+16);++i){
   F X=i/ratio,wx=(X-640)/c.scale+c.focus.x;
   F prior=-5,lastZ=0;C prev=cream;
   for(int row=-10;row<h+int(134*ratio);row++){
    V xy{wx,(row/ratio-360)/(c.scale*c.si)+c.focus.y};
    F r=(xy-origin).norm(),z=heightAt(xy,r,c);
    F Y=row-z*c.co*c.scale*ratio;
    if(row>h+12&&Y>h+4)break;
    if(Y<0&&row>0){prior=Y;lastZ=z;continue;}
    V adjacent=xy+V{.68f,0};
    F hx=(heightAt(adjacent,(adjacent-origin).norm(),c)-z)/.68f;
    F hy=(z-lastZ)/dt;
    C paint=shade(xy,z,r,hx,hy,c);
    if(t<.29f)paint=paint*(1-.22f*G(r/19)*S(.04,.29,t));
    for(int j=max(0,int(ceilf(prior)));j<=min(h-1,int(floorf(Y)));j++){
     F f=sat((j-prior)/max(.0001f,Y-prior));col[j]=mix(prev,paint,f);
    }
    prior=Y;lastZ=z;prev=paint;
   }
   if(t<1.05f){
    auto bead=[&](V position,F z,F R,F oval){
     V p=projection(position,z*unit,c);F dx=X-p.x;
     if(abs(dx)>1.2f*R)return;
     int a=max(0,int((p.y-R*1.6f)*ratio)),b=min(h,int((p.y+R*1.6f)*ratio+1));
     for(int j=a;j<b;j++)col[j]=droplet(col[j],dx,j/ratio-p.y,R,oval,0);
    };
    if(t<.283f)bead(origin,21+231*(1-sq(t/.283f)),30,1.06f);
    if(t>.373f&&t<.746f)for(int j=0;j<23;j++){
     F ang=2*pi*j/23+.13f*sinf(5*j),q=.5f+.5f*sinf(j*93.85f);
     F age=t-.373f,rad=68+age*(209+129*q);
     F peak=41+q*15+age*(475+q*250)-2617*age*age;
     if(peak>0)bead(origin+V{cosf(ang),sinf(ang)}*(rad*unit),peak,1.1f+2.1f*q,1.16f);
    }
    if(t>.554f&&t<.898f){
     F Ht=126-3430*sq(t-.696f);
     bead(origin+V{3*(t-.55f),0},Ht,17.5f*windowed(.55f,.626f,.84f,.898f,t)+.05f,1.10f);
    }
   }
   for(int j=0;j<h;j++){
    C r=col[j];if(t>=1.95f&&t<27.46f)r=metal(capillary(r,X,j/ratio,c),X,j/ratio,c);
    B*p=buf+3*(j*w+i);p[0]=clamp(r.r,0.f,255.f);p[1]=clamp(r.g,0.f,255.f);p[2]=clamp(r.b,0.f,255.f);
   }
  }
 };
 thread workers[8];for(int n=1;n<9;n++)workers[n-1]=thread(job,n);job(0);for(auto&th:workers)th.join();
}
extern "C" void measure(F *out){out[0]=tipScreen.x;out[1]=tipScreen.y;out[2]=tipHeight;out[3]=rec.amount;out[4]=path[tick].contact;}
extern "C" void blueTest(F t,F x,F* result){
 F top=1000,low=0;
 for(F y=352;y<660;y+=.33f){if(blueSource({x,y},t).norm()<334){top=min(top,y);low=max(low,y);}}
 result[0]=top;result[1]=low;
}
extern "C" void traceWetContact(F *s){
 using namespace ripplebed;
 int ix=clamp(int(anchor.x*.5f+40),3,ripplebed::W-4),iy=clamp(int(anchor.y*.5f+30),3,ripplebed::H-4);
 s[0]=load;s[1]=dragging;s[2]=meniscus(anchor.x,anchor.y);s[3]=anchor.x;s[4]=anchor.y;
 s[5]=0;s[6]=0;s[7]=0;
 for(int y=max(1,iy-34);y<=min(ripplebed::H-2,iy+34);y+=2)
  for(int x=max(1,ix-34);x<=min(ripplebed::W-2,ix+34);x+=2){
    F distance=len(x-ix,y-iy);
    if(distance>7&&distance<32){
     s[5]=max(s[5],abs(ripplebed::z[y][x]));
     s[6]=max(s[6],current[y][x].norm());
     s[7]=max(s[7],slopes[y][x].norm());
    }
  }
}
