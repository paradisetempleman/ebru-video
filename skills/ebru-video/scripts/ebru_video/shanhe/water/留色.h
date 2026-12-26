// The edge reservoir lives in material space, at two samples per lake unit.
// Carry premultiplied mineral colour, never the reflected sky or the composited frame.
namespace retentive {
constexpr int W=2352,H=1440,N=W*H;
struct Drift{V wet,core,vorticity;F mobile,clock;};
constexpr int A=1184,B=724;
static vector<Paint> prev(N),fresh(N),predict(N);
static vector<Drift> field(A*B),last(A*B);
static F prior=-1,amount=0;
inline Paint addmix(Paint a,Paint b,F u){return a*(1-u)+b*u;}
inline Paint at(const vector<Paint>&a,F x,F y){
 x=clamp(x,0.f,W-1.01f);y=clamp(y,0.f,H-1.01f);
 int i=x,j=y;x-=i;y-=j;
 auto s=a.data()+j*W+i;
 return addmix(addmix(s[0],s[1],x),addmix(s[W],s[W+1],x),y);
}
template<typename Func> void rows(int n,Func fn){
 constexpr int K=7;
 auto doPart=[&](int k){for(int j=k*n/K;j<(k+1)*n/K;j++)fn(j);};
 thread th[K-1];for(int k=1;k<K;k++)th[k-1]=thread(doPart,k);
 doPart(0);for(auto&t:th)t.join();
}
inline V speed(int i,int j){
 auto d=field.data()+(j/2)*A+i/2;
 if(!(j&1))return (i&1)?(d->wet+d[1].wet)*.5f:d->wet;
 if(!(i&1))return (d->wet+d[A].wet)*.5f;
 return (d->wet+d[1].wet+d[A].wet+d[A+1].wet)*.25f;
}
inline Paint sampleSurface(F x,F y){
 return coat({x,y})*.52f+coat({x+.24f,y-.12f})*.24f+coat({x-.24f,y+.12f})*.24f;
}
void advance(F time){
 F dt=clamp((time-prior)*24,.4f,1.25f);
 bool reset=prior<0||time<prior||time>prior+.09f;
 prior=time;amount=S(31.59f,32.08f,time);
 rows(B,[&](int y){
  for(int x=0;x<A;x++){
   int l=y*A+x;
   V p{F(x),F(y)};
   Travel m=shift83(p);
   const Drift &o=last[l];
   // Resolve different tangents of adjacent veins, including gold touching opaque blue.
   auto level=[](Paint a){return a.a+.0031f*(a.r-a.b);};
   V g{level(coat(p+V{1.26f,0}))-level(coat(p-V{1.26f,0})),level(coat(p+V{0,1.26f}))-level(coat(p-V{0,1.26f}))};
   V n=limit82(g,.84f)*1.17f, tangent{-n.y,n.x};
   F edge=sat(g.length()*1.6f);
   F ink=S(689,741,p.x);
   F loose=sat(1-m.density);
   Wave sw=slopes(p);Parcel w=parcel(p);
   V core=m.core*2.98f+(m.edge*.43f+m.tail*.21f);
   V delta=reset?V{}:limit82((core-o.core)*(1/dt),1.25f);
   V vortex{sw.y*2.4f-w.x*2.15f,sw.x*(-2.23f)-w.y*.73f};
   V drive=vortex+m.shear*.84f+m.residual*.62f+(m.edge-m.tail)*.74f;
   V curl=reset?drive:o.vorticity+(drive-o.vorticity)*(.24f*dt);
   V along=tangent*dot(tangent,curl);
   V spring=limit82((m.tail-m.edge)*.47f,.36f);
   V stream=delta*.86f+curl*(.82f+.5f*loose)+along*.72f+spring*.76f;
   F strain=sat(.47f*m.stress+1.42f*abs(dot(tangent,curl))+.47f*curl.length());
   F carry=reset?strain:o.clock+(strain-o.clock)*((strain>o.clock?.28f:.084f)*dt);
   F traction=sat(1-.65f*G((p.x-177)/52)*G((p.y-369)/60)-.77f*G((p.x-184)/81)*G((p.y-650)/71));
   V a=limit82(stream*(traction*(1.54f-.55f*ink)),1.72f);
   V vel=reset?a:o.wet+(a-o.wet)*dt*(.35f+.14f*loose);
   if(x>0&&x<A-1&&y>0&&y<B-1&&!reset){
    V near=(last[l+1].wet+last[l-1].wet+last[l+A].wet+last[l-A].wet)*.25f;
    vel=vel+(near-vel)*.16f;
   }
   field[l]={vel,core,curl,traction*(.15f+.46f*loose+.39f*edge),carry};
  }
 });
 // Predictor and bounded reverse correction keep the layer from dissolving into fog.
 rows(H,[&](int j){
  for(int i=0;i<W;i++){
   int k=j*W+i;V v=speed(i,j)*(2*dt);
   predict[k]=reset?Paint{}:at(prev,i-v.x,j-v.y);
  }
 });
 rows(H,[&](int j){
  for(int i=0;i<W;i++){
   int k=j*W+i; V v=speed(i,j)*(2*dt);
   const Drift &d=field[(j/2)*A+i/2];
   Paint source=sampleSurface(i*.5f,j*.5f);
   Paint a=predict[k];
   if(a.a<.0006f&&source.a<.0006f){fresh[k]={};continue;}
   if(!reset&&a.a>.002f){
    Paint rev=at(predict,i+v.x,j+v.y);
    Paint c=a+prev[k]*.343f+rev*(-.343f);
    auto s=&prev[clamp(int(j-v.y),0,H-2)*W+clamp(int(i-v.x),0,W-2)];
    F lo=min({s[0].a,s[1].a,s[W].a,s[W+1].a});
    F hi=max({s[0].a,s[1].a,s[W].a,s[W+1].a});
    F loss=clamp(c.a,lo,hi);
    if(c.a>.012f&&c.r>=0&&c.b>=0&&c.g>=0)a=c*(loss/c.a);
   }
   F renew=clamp(.248f-.095f*d.mobile-.096f*d.clock+.062f*S(687,731,i*.5f),.078f,.32f)*dt;
   fresh[k]=reset?source:addmix(a,source,renew);
  }
 });
 prev.swap(fresh);field.swap(last);
}
inline Paint join(Paint src,F x,F y){
 if(x<2||x>=1174||y<3||y>=719||amount<=0)return src;
 F ink=S(683,722,x),seal=S(552,598,y)*S(866,906,x);
 if(seal>.999f)return src;
 auto&d=last[int(y)*A+int(x)];
 Paint a=at(prev,x*2,y*2);
 if(a.a<.001f&&src.a<.001f)return src;
 F rim=sat(1-.97f*min(src.a,a.a));
 F gather=sat(.31f+d.mobile*.43f+d.clock*.43f);
 F reach=S(0,24,y)*(1-seal)*(1-.73f*G((x-177)/49)*G((y-366)/55))*(1-.97f*G((x-180)/114)*G((y-652)/72));
 F f=amount*reach*(.051f+(.431f-.107f*ink)*rim*gather);
 F ox=x*2,oy=y*2;
 const Paint* h=&prev[int(oy)*W+int(ox)];
 F dx=h[2].a-h[-2].a,dy=h[2*W].a-h[-2*W].a;
 V tangent=limit82({-dy,dx},.62f);
 V trail=limit82(d.wet*4.7f+d.vorticity*1.5f,3.8f);
 V bridge=tangent*(dot(tangent,trail)*1.89f)+trail*.34f;
 Paint back=at(prev,ox-bridge.x,oy-bridge.y);
 Paint front=at(prev,ox+bridge.x*.67f,oy+bridge.y*.67f);
 F stress=sat(1.45f*d.clock+abs(dot(tangent,d.wet)));
 // Follow the boundary of the wet deposit. Vary contact according to its history,
 // so the same thin tongue can remain attached through a current reversal.
 F detached=S(.6f,.06f,src.a)*S(.015f,.29f,a.a);
 F comp=clamp((d.wet.x-(d.vorticity.x*.62f))*dx+(d.wet.y-(d.vorticity.y*.62f))*dy,-.35f,.35f);
 F neck=G((a.a-.162f-.081f*comp)/.077f);
 F outer=G((a.a-.064f-.053f*comp)/.033f);
 F filament=G((a.a-.316f+.106f*comp)/.068f);
 F relief=detached*(.29f+.41f*stress)*(1-.54f*ink);
 F flange=1+relief*(.67f*outer-.68f*neck+.53f*filament+.48f*comp);
 a=a*flange;
 a=addmix(a,back*.74f+front*.26f,.115f*stress);
 // Less mobile solids collect at the root and taper smoothly along the wetting front.
 F push=S(.012f,.24f,a.a)*S(.65f,.04f,src.a);
 F adhesion=push*(.4f+.64f*stress);
 // Thin tails remain attached to a neighbourhood of wet paint. Suppress detached shadow copies.
 F dx1=trail.x*.62f,dy1=trail.y*.62f;
 F link=max(coat({x-dx1,y-dy1}).a,coat({x+dx1*.52f,y+dy1*.52f}).a);
 F rooted=S(.006f,.31f,max(src.a,link));
 F far=1-rooted;
 f*=1+.19f*adhesion;
 f*=1-(.47f+.34f*ink)*far;
 f*=1-.29f*S(.39f,.9f,src.a)*S(.39f,.03f,a.a);
 Paint mixed=addmix(src,a,f);
 F root=sat(.079f*(src.a-a.a)+.045f*stress);
 return mixed*(1+root*rim*reach*amount);
}
}

namespace retentive {
void finishFilm(){
 rows(2157,[&](int j){
  for(int i=6;i<3504;i++){
   Paint &a=film[j*3840+i];
   a=join(a,i/3.f,j/3.f);
  }
 });
}
}
