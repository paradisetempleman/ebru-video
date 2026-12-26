// Two populations of pigment on the same lake. The thin layer travels faster
// along the edge of the denser stroke. Accumulate optical mass, not opacity.
namespace emulsion81 {
constexpr int W=1458,H=2160;
struct Deposit { F mass,carried,solids; };
static Deposit bed[H][W];
inline void add(V point,F w,F hue,F shear){
 F x=3*(point.x-680),y=point.y*3;
 int a=x,b=y;if(a<0||b<0||a>W-2||b>H-2)return;
 x-=a;y-=b;
 auto mixin=[&](Deposit&d,F wt){d.mass+=w*wt;d.carried+=w*shear*wt;d.solids+=hue*w*wt;};
 mixin(bed[b][a],(1-x)*(1-y));mixin(bed[b][a+1],x*(1-y));
 mixin(bed[b+1][a],(1-x)*y);mixin(bed[b+1][a+1],x*y);
}
inline void advect(){
 fill_n(bed[0],H*W,Deposit{});
 for(int j=12;j<2138;j++)for(int i=2108;i<3450;i++){
  Paint*c=film+j*3840+i;
  if(c->a<.001f)continue;
  V p{i/3.f,j/3.f};if(stamp81(p)>.76f)continue;
  Skin u=sample81(p);
  F varnish=sat(c->g/(max(.021f,c->a)*98.f));
  F mass=c->a;
  F dx=c[2].a-c[-2].a,dy=c[7680].a-c[-7680].a;
  V tangent=limit81({-dy,dx},.45f)*2.2f;
  V slip=(u.loose-u.slow)*7.6f+(u.strain-u.held)*5.21f;
  F stretch=dot(slip,tangent);
  F margin=sat(1.08f*(1-mass)+.78f*tangent.length()+.29f*varnish);
  V base=limit81(u.held*3.12f+u.slow*1.94f+u.strain*1.24f,1.68f);
  V split=limit81(slip*2.91f+tangent*(stretch*2.78f)+u.loose*5.1f,4.2f);
  V recoil=limit81(shift83(p).tail*3.94f+u.held*2.8f,2.83f);
  F frac=(.032f+.14f*margin)*sat(.21f+.84f*slip.length());
  Travel tr=shift83(p);
  V slipRim=limit82(tr.shear*2.9f+tr.residual*1.71f,2.42f);
  V flow=slipRim+tangent*(.76f*dot(tangent,slipRim));
  split=limit82(split+flow*.73f,4.65f);
  recoil=limit82(recoil-tr.residual*2.5f,3.54f);
  V core=p+base*.19f+split*(.044f*margin)+flow*(.22f*margin);
  add(core,mass*(1-frac),varnish,0);
  for(int q=1;q<=5;q++){
    F s=.2f*q;
    V tip=core+split*s+recoil*(s*(1-s));
    add(tip,mass*frac*(q==5?.223f:.118f),varnish,s);
    add(core+recoil*s,mass*frac*.061f,varnish,s);
  }
 }
}
inline Deposit read(V p){
 F x=clamp((p.x-680)*3,0.f,F(W-1.01f)),y=clamp(p.y*3,0.f,F(H-1.01f));
 int a=x,b=y;x-=a;y-=b;
 auto d=&bed[b][a];auto tap=[&](F Deposit::*f){return lerp(lerp(d[0].*f,d[1].*f,x),lerp(d[W].*f,d[W+1].*f,x),y);};
 return {tap(&Deposit::mass),tap(&Deposit::carried),tap(&Deposit::solids)};
}
inline C expose(C bg,V p,Wave w,Light f,F z,F time){
 V d=drift71(p);
 V uv=p+d*1.57f+V{w.x*2.68f,w.y*2.75f};
 F k=clamp(.44f/z,.21f,.85f);
 Deposit a=read(uv),b=read(uv+V{.6f*k,-k}),c=read(uv+V{-k,.25f*k}),e=read(uv+V{.57f*k,.84f*k});
 F density=(1.4f*a.mass+b.mass+c.mass+e.mass)/4.4f;
 if(density<.001f)return bg;
 F tail=sat((1.4f*a.carried+b.carried+c.carried+e.carried)/max(.09f,density*4.4f));
 F tint=sat((1.4f*a.solids+b.solids+c.solids+e.solids)/max(.09f,density*4.4f));
 F sx=read(uv+V{1.05f,0}).mass-read(uv-V{1.05f,0}).mass;
 F sy=read(uv+V{0,1.05f}).mass-read(uv-V{0,1.05f}).mass;
 F rim=sat(hypotf(sx,sy)),edge=sat(1.2f*rim+1.5f*tail);
 F nx=f.normal.x,ny=f.normal.y;
 F film=fbm(.056f*uv.x,.17f*uv.y+w.h*.38f,3);
 F angle=ny+.32f*nx;
 F curl=G((angle+.014f+.041f*sy-.018f*sx-.009f*film)/.028f);
 F face=G((angle-.045f+.016f*(.65f*sy-.41f*sx))/.023f);
 F wet=sat(.62f*f.window+.54f*f.skim+.41f*f.glint+.39f*curl+.16f*face);
 F thin=sat(.42f*tint+.24f*film+1.53f*tail+.31f*rim);
 F shimmer=sat(.25f*f.glint+.52f*f.skim+.44f*f.window+.41f*f.Sun);
 F amount=1-expf(-density*(2.95f-.86f*thin-.17f*wet));
 amount*=.975f-.047f*thin-.021f*wet;
 C ink=mix(C{8,23,31},C{21,57,66},sat(.44f*tint+tail+.12f*film));
 ink=ink+C{.77f,.93f,1.f}*(6*film+3*w.h+51*ny+29*nx);
 C body=mix(bg,ink,amount);
 // Transfer the actual moving lake highlights through the entire stroke,
 // including bright and dark facets, without drawing a separate outline.
 Wave fine=ripple37(p);
 F line=ny+.34f*nx+.68f*fine.y;
 F wind=noise(.024f*p.x-.164f*time,.049f*p.y+.117f*time);
 F lee=fbm(p.x*.006f+.67f*w.x,p.y*.012f+.84f*w.y+.02f*time,3);
 F response=G((line-.047f-.012f*lee)/.017f)*G((nx+.024f)/.049f);
 F sparkle=G((nx+.51f*fine.x+.025f)/.034f)*G((ny-.047f-.017f*lee)/.020f);
 F filmLight=sat(.31f+lee*.61f+wind*.24f);
 F reflection=filmLight*(.40f*response+.52f*sparkle);
 F skim=G((line+.059f)/.039f);
 body=body+C{1,.99f,.91f}*((55*ny+24*nx+3*w.h+23*reflection-5*skim)*amount);
 F sheen=sat(.024f+.049f*wet+.055f*shimmer+.1f*f.Sun+.038f*f.glint+.20f*rim*curl);
 C sky=mix(f.tint,bg,.37f);
 C result=mix(body,sky,amount*sheen);
 return result+C{36,41,40}*(rim*sat(density*2)*(curl*.7f+f.window*.43f-.28f*face));
}
}
