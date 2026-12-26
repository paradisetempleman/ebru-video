// Local coordinates: bow +x, near rail +y, height +z. A damped
// three degree-of-freedom float subject to the moving load and support
// through the planted pole. Solve in time, not with a visual sine cycle.
namespace balance {
struct State {F heave=0,pitch=0,roll=0,dh=0,dp=0,dr=0;};
static State q; static int tick=0;
inline F reach(F a){return S(-.62f,.022f,a)-S(.065f,1.28f,a)+.66f*S(2.235f,3.11f,a)-.23f*S(3.13f,4.46f,a);}
inline F press(F a){return S(-.09f,.354f,a)*S(1.208f,.58f,a);}
inline F shift(F a){F previous=.84f*S(-.06f,-.59f,a);
 F recovery=.851f*S(1.17f,1.881f,a)*S(2.94f,2.23f,a);
 return 1.6f*reach(a)-.742f+previous+recovery;}
inline void update(F t){
 int n=int(roundf(t*120));
 if(!tick||tick>n){q={};tick=3700;}
 while(tick<n){
  F v=++tick/120.f,a=poleAge(v),l=press(a),toss=S(.19f,.78f,a)*S(1.34f,.94f,a);
  F step=1/120.f;
  F H=-.71f*l+.67f*toss-.44f*G((a-1.42f)/.24f);
  F P=-.0174f*shift(a-.041f)-.0127f*l+.0128f*toss;
  F R=-.01f-.074f*l+.058f*toss;
  auto move=[&](F&x,F&u,F target,F spring,F c){
   u+=step*((target-x)*spring-c*u);x+=step*u;
  };
  move(q.heave,q.dh,H,69,8.13f);move(q.pitch,q.dp,P,54,8.3f);move(q.roll,q.dr,R,92,10.08f);
 }
}
}
