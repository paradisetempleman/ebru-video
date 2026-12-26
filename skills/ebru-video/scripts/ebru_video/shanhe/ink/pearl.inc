// White and cinnabar share the surface velocity. The pearl moves as a
// second phase, so solid red exists everywhere under the floating threads.
struct White{V home,feed;F birth,lag,load,shade,lane;};
struct Trace{V pos,vel;};
static Cell whiteFilm[N][N];
static White *source;
static int whiteCount=0;
static vector<Trace> tracers;
static int stampTick=3890;
static double whiteCharge=0,whiteAfloat=0,transport=0;
extern "C" void bindPearl(White* ptr,int n){
 source=ptr;whiteCount=n;tracers.resize(n);
 whiteCharge=0;stampTick=3890;
 for(int i=0;i<n;i++){
  tracers[i]={};
  whiteCharge+=ptr[i].load;
 }
}
#include "afterflow.inc"
static void whiteStep(F t){
 slipStep(t);branched=adhesion=span=spill=0;
 fill_n(&whiteFilm[0][0],N*N,Cell{});
 whiteAfloat=transport=0;
 int end=int(roundf(t*144));
 for(int i=0;i<whiteCount;i++){
  White &s=source[i];Trace &a=tracers[i];
  F age=t-s.birth;
  if(age<=0)continue;
  #include "motion25.inc"
 }
 stampTick=end;
 smooth(whiteFilm,1);smooth(whiteFilm,1);
}
extern "C" void whiteStats(double*dst){
 dst[0]=whiteCount;dst[1]=whiteCharge;dst[2]=whiteAfloat;dst[3]=transport/max(whiteAfloat,.000001);
}
