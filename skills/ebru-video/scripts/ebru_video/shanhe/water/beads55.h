// Coherent ligaments split into daughter droplets as wet gold leaves the pole.
// Track a ballistic free surface until impact, then advect the film in the wake.
namespace beads {
struct Bead {V pos,v;F birth,life,r,hop,phase,wet,limb;};
static vector<Bead> drops;
static int tick;
static void init(){
 drops.clear();tick=4230;
 for(int strand=0;strand<13;strand++){
   F bias=rnd(strand,63);
   V axis=unit(V{strand<9?-1.f:.58f, .79f*bias+.34f});
   F u=77+28*rnd(strand,41);
   if(strand>8)u*=.52f;
   int count=7+strand%4;
   for(int i=0;i<count;i++){
    int id=100*strand+i;
    F f=(i+.45f)/count;
    F birth=35.294f+.0127f*strand+.029f*(1-f)+.018f*rnd(id,25);
    F v=u*(.25f+f*.99f);
    V origin=poleWorld(min(birth,35.306f));
    F carry=strand<6?f*(9.31f+.42f*strand):0.f;
    origin=origin+V{-carry,-.29f*carry};
    V n={-axis.y,axis.x};
    F phase=.6f+.4f*rnd(id,68);
    F hop=.0f+(.064f+.144f*f+.057f*bias+.051f*rnd(id,44))*(strand<9?1:.76f);
    F sz=.085f+.153f*phase+.06f*rnd(id,19);
    if(i==count-1||i==5)sz+=.19f;
    V vel=axis*v+n*(4.f*rnd(id,80)+8*bias);
    drops.push_back({origin+V{-1.1f+.55f*rnd(id,31),1.26f*rnd(id,58)},vel,birth,.81f+.54f*f+.28f*bias,sz,hop,phase,0,bias});
   }
 }
}
void advance(F t){
 int end=int(roundf(t*120));
 if(!tick||tick>end)init();
 while(tick<end){
  F now=++tick/120.f;
  for(auto &d:drops){
   F a=now-d.birth;if(a<0||a>d.life)continue;
   if(a>d.hop){
    Wave w=slopes(d.pos); V motion=pool::at(d.pos).v;
    V v=motion*.96f+foil::drift(d.pos,now)*1.47f+V{17*w.x+1.4f*w.h,19*w.y};
    d.v=d.v+(v-d.v)*(.079f+.069f*d.phase);
    d.wet=a-d.hop;
   }
   d.pos=d.pos+d.v*(1.f/120);
  }
 }
}
void draw(U*im,int W,int H,Camera c,F t){
 if(t<35.27f||t>37.64f)return;
 advance(t);
 F z=W/1280.f;
 for(auto&d:drops){
  F a=t-d.birth;
  if(a<0||a>d.life)continue;
  F h=max(0.f,324.f*a*(d.hop-a));
  Wave w=slopes(d.pos);
  F wet=S(0,.155f,d.wet);
  F sun=G((w.y-.025f+.063f*d.limb)/.036f)*G((w.x-.024f)/.07f);
  F light=sat(.91f-wet*.68f+sun*.71f+.17f*d.phase);
  F fade=S(-.004f,.063f,a)*S(d.life,.39f*d.life,a);
  V centre=c.project(d.pos,h)*z;
  V speed=c.project(d.pos+d.v*.008f,max(0.f,h+1.744f*(d.hop-2*a)))*z-centre;
  F len=speed.length();
  F rad=d.r*c.z*z;
  V dir=unit(speed);
  F elongation=1+wet*(2.38f+min(6.8f,d.v.length()*.157f));
  F size=max(.81f,rad*(1-.29f*wet));
  F opacity=sat(rad/1.08f)*fade*(.84f-wet*.49f)*(.54f+.47f*d.phase);
  F core=opacity*light;
  if(d.wet>0){
    V trailAxis=unit(d.v);
    for(int u=0;u<9;u++){
     F ratio=u*.125f;
     V q=d.pos-trailAxis*(ratio*min(15.f,d.v.length()*.26f+2.3f)*wet);
     Wave hh=slopes(q);
     V pt=c.project(q+V{hh.x*6+hh.h,hh.y*5+hh.h}*wet)*z;
     F width=rad*(1.42f+ratio*1.14f+.57f*noise(q.x,q.y));
     width*=1+.37f*S(.01f,.36f,d.wet);
     pt=pt+V{dir.y,-dir.x}*(rad*ratio*noise(q.x*.78f,q.y*.88f));
     leaf::glint(im,W,H,pt,dir,width*1.83f,width,opacity*.35f*(1-ratio)*(.86f+.28f*noise(.35f*q.x,.66f*q.y)),mix({168,98,38},{255,212,111},light),.39f*light);
    }
  }
  V plane=c.project(d.pos)*z;
  if(h>.08f){
   V reflect=c.project(d.pos,-h*.78f)*z;
   leaf::glint(im,W,H,reflect,dir,size*1.18f+.64f*len,.8f*size,.26f*opacity,{204,145,60},.03f);
   leaf::glint(im,W,H,plane,{1,0},rad*1.5f,size,.32f*opacity,{7,25,34},0);
  }
  if(d.wet>0&&d.wet<.33f){
    F touch=G((d.wet-.066f)/.058f)*opacity;
    leaf::glint(im,W,H,plane,dir,rad*(3.7f+d.wet*6),1.44f*size,touch*.46f,{234,171,84},touch*.35f);
  }
  C colour=mix({168,99,31},{255,206,104},light);
  leaf::glint(im,W,H,centre,dir,size*elongation+len*.46f,size,opacity,colour,light*.49f);
 }
}
}
