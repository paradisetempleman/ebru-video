struct Travel{V core,edge;F squeeze,density;V tail;F stress,pressure;V shear,residual;};
static Travel* flow83;
extern "C" void set83(Travel* q){flow83=q;}
inline Travel shift83(V p){
 F x=clamp((p.x+170)*.4f,0.f,574.999f),y=clamp((p.y+60)*.4f,0.f,350.999f);
 int i=x,j=y;x-=i;y-=j;
 auto f=(F*)(flow83+j*576+i);
 Travel out;
 for(int k=0;k<14;k++)((F*)&out)[k]=lerp(lerp(f[k],f[k+14],x),lerp(f[8064+k],f[8078+k],x),y);
 return out;
}
#ifdef DISTANT
namespace pigments{
static vector<Paint> sheet(3840*2160);
inline void splat(V p,Paint color,F m){
 F x=p.x*3,y=p.y*3;
 if(x<0||y<0||x>=3839||y>=2159)return;
 int i=x,j=y;x-=i;y-=j;
 Paint* s=sheet.data()+3840*j+i;
 color=color*m;
 s[0]=s[0]+color*((1-x)*(1-y));s[1]=s[1]+color*(x*(1-y));
 s[3840]=s[3840]+color*((1-x)*y);s[3841]=s[3841]+color*(x*y);
}
inline void move(){
 fill(sheet.begin(),sheet.end(),Paint{});
 // Deposit premultiplied colour and mass together. A stretched boundary leaves a connected filament.
 for(int j=3;j<2157;j++)for(int i=3;i<3837;i++){
  auto s=film+3840*j+i;
  if(s->a<.0003f)continue;
  V p{i/3.f,j/3.f};
  Travel m=shift83(p);
  F seal=S(887,924,p.x)*S(558,595,p.y);
  F ink=S(685,720,p.x)*(1-seal);
  F house=G((p.x-177)/47)*G((p.y-363)/51);
  F pole=G((p.x-185)/69)*G((p.y-652)/48);
  F mobility=1-.48f*house-.58f*pole-.19f*ink-.36f*seal;
  V drift=limit82(m.core*3.16f,4.69f)*mobility;
  V slip=limit82(m.edge*5.48f,5.79f)*mobility;
  F inv=1.f/max(.02f,s->a);
  F gold=S(15,83,(s->r-s->b)*inv)*(1-seal);
  F pearl=S(92,183,s->g*inv)*seal;
  // Opposite boundaries of the same line see different tangential tractions.
  auto hue=[](const Paint& c){return c.a+.0023f*(c.r-c.b);};
  F x=hue(s[2])-hue(s[-2]),y=hue(s[7680])-hue(s[-7680]);
  V tangent=limit82({-y,x},.71f);
  F band=sat(.78f*(1-s->a)+.74f*tangent.length()+.19f*gold);
  F edge=band*(1-.36f*seal-.35f*house-.23f*ink);
  V delayed=limit82(m.tail*5.26f,5.41f)*mobility;
  F stress=S(.028f,.41f,m.stress);
  V flow=m.shear*2.68f+m.residual*1.71f;
  V across=V{-tangent.y,tangent.x};
  V slide=limit82(flow+tangent*(1.7f*dot(tangent,flow))+across*(1.1f*dot(tangent,flow)),3.07f)*mobility;
  V vein=limit82(m.shear*3.64f+m.residual*3.96f,4.82f)*mobility;
  V strand=slip*.85f+tangent*(1.46f*dot(tangent,slip))+slide*.76f+vein*.43f;
  F fraction=sat(.034f+edge*(.18f+.205f*stress));
  F ratio=fraction*S(.07f,1.37f,strand.length()+.59f*delayed.length());
  V body=p+drift+(slip*.73f+delayed*.27f)*(.24f*band-.14f*gold+.15f*pearl);
  V shear=limit82(m.shear*2.82f+m.residual*.97f,2.35f)*mobility;
  body=body+slide*(.49f*edge)+shear*(.51f-.54f*gold+.19f*pearl);
  body=body+vein*((.26f+.49f*edge)*(.82f-.29f*ink));
  splat(body,*s,1-ratio);
  if(ratio<.0001f)continue;
  F adhesion=S(.083f,.52f,m.stress)*edge;
  F fork=.47f*adhesion;
  V bow=limit82(delayed-slip+slide*1.08f,3.69f);
  V end2=delayed+tangent*(1.18f*dot(tangent,delayed))-shear*.81f-vein*.48f;
  int count=clamp(int(2+1.58f*max(strand.length(),end2.length())),3,13);
  for(int k=0;k<count;k++){
    F a=(k+.5f)/count;
    F path=a*(1-a);
    V link=body+strand*a+bow*(1.45f*path);
    F wt=ratio*(1.36f-.72f*a)/count;
    splat(link,*s,wt*(1-fork));
    if(fork>.0001f)splat(link+(end2-strand)*(a*S(.17f,.93f,a)),*s,wt*fork);
  }
 }
 film=sheet.data();
}
}
#endif
