// A curved volumetric body and articulated, translucent fin meshes.
// Body coordinates run from lips (s=0) to the fork (s=1).
#include "math.hpp"
struct Node {F x,y,z,u,v;};
struct Pixel {F z=-5000;C tint{};F alpha=0;};
inline F smoothNoise(F x,F y){return .61f*noise(x,y)+.28f*noise(x*2.3f,y*2.3f)+.11f*noise(x*6,y*6);}
struct Fish{
 F time,size,bank,phase,depth;
 int width,height;
 vector<Pixel> pixels;
 C red;
 V spine[201],normal[201];
 F heading[201],rise[201];
 Fish(F *args,int w,int h):time(args[0]),size(args[1]),bank(args[2]),phase(args[3]),depth(args[4]),width(w),height(h),pixels(w*h),red{args[5],args[6],args[7]}{
  V p{args[8],args[9]};
  for(int i=0;i<=200;i++){
   F s=i/200.f;
   F a=bank-s*(.16f+.79f*G((time-.72f)/.264f))+.13f*s*s+
     (.053f+.45f*sq(s))*sinf(10.9f*time-5.4f*s+phase);
   V f{cosf(a),sinf(a)};
   if(i)p=p-f*(size*.005f);
   spine[i]=p;normal[i]={-f.y,f.x};heading[i]=a;
   F q=time-.38f*s;
   rise[i]=min(q,1.f-q)*3.7f;
  }
 }
 F radius(F s){
   F full=.154f*sqrtf(max(0.f,1-sq((s-.299f)/.30f)));
   F shank=.147f-.118f*S(.27f,.775f,s)+.008f*S(.68f,.79f,s);
   return lerp(full,shank,S(.33f,.485f,s));
 }
 Node skin(int i,F theta){
  F s=i/200.f;
  F r=radius(s)*S(.835f,.786f,s);
  F a=theta-.39f+.13f*sinf(6*time+phase);
  F y=cosf(a)*r;
  V b=spine[i]+normal[i]*(y*size);
  return {b.x,b.y,sinf(a)*r*size*.87f,s,theta};
 }
 C shade(F s,F angle,F z){
   F a=angle-.39f+.13f*sinf(6*time+phase);
   F dark=cosf(a),near=sinf(a);
   F ny=cosf(angle),nz=sinf(angle);
   F r=smoothNoise(12*s+phase,3*angle);
   F u=27*s+.29f*r,v=angle*5.4f+.14f*r;
   F row=floorf(v),x=u+.5f*(int(row)&1);
   F f=x-floorf(x),y=v-row-.5f;
   F scaleLine=f+.064f*r-.83f+.84f*y*y;
   F scales=S(.142f,.247f,s)*S(.795f,.67f,s);
   F gleam=G((scaleLine+.097f)/.105f)*S(-.04f,.38f,f);
   F shade=(gleam*.65f-G(scaleLine/.06f)*.59f+.22f*rnd(int(floorf(x)),int(row)))*scales;
   F stripe=ny+.27f*sin(19*s+.3f*phase)+.15f*noise(35*s,4*angle);
   F marks=max({G((s-.111f)/.149f)*S(-.22f,-.82f,ny+.19f*sinf(s*31)),
                 G((s-.398f)/.107f)*S(.38f,-.19f,stripe),
                 G((s-.696f)/.069f)*S(.35f,-.18f,stripe)});
   marks+=.42f*r+.152f*smoothNoise(s*49,angle*8)+.072f*shade;
   marks+=.37f*G((s-.453f)/.06f)*G((ny-.046f)/.3f)-.56f*G((s-.328f)/.042f)*G((ny+.44f)/.36f);
   F patch=S(.31f,.58f,marks-.09f*noise(98*s,15*angle));
   F light=sat(.17f+.49f*near-.43f*dark+.064f*r);
   C ivory=mix({97,145,163},{244,231,202},.14f+light*.83f);
   C c=mix(ivory,red*(.56f+.48f*light)+C{19,7,3}*r,patch);
   F gill=s-.214f+.035f*sq(ny-.12f)+.014f*ny;
   F arch=G(gill/.008f)*S(.94f,.52f,abs(ny));
   F line=G((ny-.24f)/.046f)*S(.24f,.46f,s);
   c=c*(.91f+.11f*light-.24f*arch-.053f*line+.137f*shade);
   F highlight=G((dark+.44f-.15f*sin(18*s)-.12f*r)/.15f);
   F spec=G((dark+.68f+.06f*noise(s*54,angle*7))/.083f);
   c=c+C{71,74,65}*(spec*(.43f+.7f*gleam))+C{11,14,22}*(1-light);
   c=c*(1-.16f*S(.32f,.94f,dark)) + C{24,29,35}*G((dark-.83f)/.074f);
   c=c+C{23,30,36}*(G((s-.061f)/.032f)*G((ny+.34f)/.22f));
   c=c+C{36,44,48}*(highlight*(.24f+.74f*gleam+.37f*r));
   // Paired opercular eyes with a warm iris and a corneal glint.
   F q=(s-.091f),b=(ny+.276f)*.118f;
   F rad=hypotf(q,b);
   c=mix(c,{89,55,28},S(.0195f,.016f,rad));
   c=mix(c,{204,152,73},S(.0155f,.013f,rad));
   c=mix(c,{10,15,16},S(.0115f,.009f,rad));
   c=c+C{232,242,244}*G(hypotf(q-.005f,b+.006f)/.0047f);
   F lips=S(.018f,.003f,s);
   c=mix(c,{231,116,67},lips*.9f);
   c=c*(1-.18f*G((s-.118f)/.117f)) + C{17,20,21}*(r+noise(s*144,angle*18)*.53f);
   c=mix(c,{105,52,26},G((s-.016f)/.004f)*G((ny-.12f)/.36f)*.69f);
   F rim=G((rad-.024f)/.008f);
   c=mix(c,{142,134,95},rim*.41f);
   c=c+C{15,13,9}*G((s-.116f)/.058f)*G((ny+.58f)/.21f);
   return c;
 }
 void tri(Node a,Node b,Node c,int fin){
   F x=b.x-a.x,y=b.y-a.y,u=c.x-a.x,v=c.y-a.y,det=x*v-y*u;
   if(abs(det)<1.e-6f)return;
   int i0=max(0,int(floorf(min({a.x,b.x,c.x})))),i1=min(width-1,int(ceilf(max({a.x,b.x,c.x}))));
   int j0=max(0,int(floorf(min({a.y,b.y,c.y})))),j1=min(height-1,int(ceilf(max({a.y,b.y,c.y}))));
   for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
    F s=((i-a.x)*v-(j-a.y)*u)/det,t=((j-a.y)*x-(i-a.x)*y)/det;
    if(s<-.0001f||t<-.0001f||s+t>1.0001f)continue;
    auto &p=pixels[j*width+i];
    F z=a.z+s*(b.z-a.z)+t*(c.z-a.z);
    if(p.z>z)continue;
    F m=a.u+s*(b.u-a.u)+t*(c.u-a.u),n=a.v+s*(b.v-a.v)+t*(c.v-a.v);
    F body=fin==0?m:fin==1?.74f+.26f*m:fin==2?.262f+.18f*m:fin==3?.5f+.17f*m:.43f;
    F d=rise[clamp(int(body*200),0,200)]+z/size*.29f+.021f*noise(i*.065f,j*.074f);
    F contact=S(-.11f,.095f,d);
    F op=S(-.35f,.062f,d);
    C col;
    if(!fin)col=shade(m,n,z);
    else{
     F ribs=powf(.5f+.5f*cosf(n*(fin==1?43.f:28.f)+1.9f*m),4);
     F load=sat(1-m);
     F tone=S(.06f,.82f,m+.07f*ribs+.08f*noise(n*6,m*8));
     col=mix(fin==1?C{170,92,64}:C{112,142,140},C{228,222,197},sat(.21f+tone*.42f+ribs*.14f+.11f*noise(n*6,m*9)));
     if(fin==4)col=C{86,127,137}+C{21,24,27}*(tone+ribs);
     if(fin==2||fin==3)col=col+C{-39,-26,-14}*(.54f+.38f*m);
     op*=sat(.26f+.57f*load+.097f*ribs)*S(1.03f,.89f,m)*S(1.06f,.83f,abs(n));
    }
    col=mix(C{52,127,143},col,.59f+.41f*contact);
    if(fin==4)op*=.58f;
    if(fin==2||fin==3){
      op=sat(op*1.5f);
      col=mix(col,{71,104,110},.31f+.036f*cosf(28*n+1.9f*m));
    }
    if(fin&&p.alpha>0)col=mix(p.tint,col,op);
    p={z,col,max(p.alpha,op)};
   }
 }
 void quad(Node a,Node b,Node c,Node d,int k){
   tri(a,b,c,k);tri(a,c,d,k);
 }
 Node web(int k,F u,F v){
  int i=k==1?149:k==2?51:k==3?100:65;
  V n=normal[i],t={n.y,-n.x};
  F wag=sinf(15*time+phase-3*u);
  F along,across,z;
  if(k==1){
   along=.301f*u*(.66f+.32f*abs(v)+.055f*wag)+.013f*v;
   across=u*(.122f*v+.047f*wag)+.021f*v;
   z=.047f*u*cosf(13*time+v);
  }else if(k==4){
   along=.255f*u+.031f*v*sinf(PI*u);
   across=-.041f-.137f*sqrtf(max(.0f,sinf(PI*u)))*(.57f+.45f*v);
   z=-.044f;
  }else{
   along=((k==2?.179f:.128f)-.039f*v*v)*u-.022f*v*u;
   across=.027f+u*(.187f-.032f*v*v+.032f*v+.022f*wag);
   z=(k==2?.16f:.116f)+.018f*u;
  }
  V p=spine[i]+(n*across-t*along)*size;
  return {p.x,p.y,z*size,u,v};
 }
 void draw(U* dest){
  for(int i=0;i<167;i++)for(int j=0;j<68;j++){
    F a=j*2*PI/68,b=(j+1)*2*PI/68;
    quad(skin(i,a),skin(i,b),skin(i+1,b),skin(i+1,a),0);
  }
  for(int k=1;k<=4;k++)for(int i=0;i<28;i++)for(int j=0;j<24;j++){
   F u=i/28.f,v=-1+2*j/24.f;
   quad(web(k,u,v),web(k,u+1/28.f,v),web(k,u+1/28.f,v+1/12.f),web(k,u,v+1/12.f),k);
  }
  for(int i=0;i<width*height;i++){
   Pixel &p=pixels[i];if(!p.alpha)continue;
   dest[i*4]=clamp(p.tint.r,0.f,255.f);dest[i*4+1]=clamp(p.tint.g,0.f,255.f);
   dest[i*4+2]=clamp(p.tint.b,0.f,255.f);dest[i*4+3]=sat(p.alpha)*255;
  }
 }
};
extern "C" int koi(U* buffer,int width,int height,F* parameters){
 try{Fish actor(parameters,width,height);actor.draw(buffer);return 0;}catch(...){return -1;}
}
// Return the centre of the lower caudal web, sharing the exact animated spine.
extern "C" void caudal(F* args,F* out){
 Fish actor(args,0,0);
 auto n=actor.web(1,.52f,.42f);
 out[0]=n.x;out[1]=n.y;
}
