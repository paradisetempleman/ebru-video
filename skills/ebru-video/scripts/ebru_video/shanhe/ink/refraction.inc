// Trace light from a finite source through the deformed interface to a shallow floor.
// The ink blocks part of the incident light. No image-space specular texture is used.
static F flux[H][W],smoothLight[H][W],oil[H][W];
static V slopes[H][W],refracted[H][W];
inline void depositLight(F x,F y,F intensity){
 if(x<1||x>=W-2||y<1||y>=H-2)return;
 int i=x,j=y;F a=x-i,b=y-j;
 flux[j][i]+=intensity*(1-a)*(1-b);flux[j][i+1]+=intensity*a*(1-b);
 flux[j+1][i]+=intensity*(1-a)*b;flux[j+1][i+1]+=intensity*a*b;
}
inline V raySlope(F sx,F sy,F x,F y,F z){
 // Air into water, looking towards the bottom. Normal points up.
 F den=1.f/sqrtf(1+sx*sx+sy*sy),eta=.75019f;
 F cosI=(z+sx*x+sy*y)*den;
 F bend=(sqrtf(1-eta*eta*(1-cosI*cosI))-eta*cosI)*den;
 return V{eta*x+sx*bend,eta*y+sy*bend}*(1.f/(eta*z+bend));
}
static void optics(F t){
 fill_n(&flux[0][0],H*W,0.f);
 F si=.594f+.058f*S(.8,3.5,t)+.101f*S(4.38,7.5,t)+.055f*S(10.1,13.6,t)+.066f*S(18.9,23.8,t)+.126f*S(24.9,27.88,t);
 F co=sqrtf(sat(1-si*si));
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  F sx=.25f*(calm[j][i+1]-calm[j][i-1]),sy=.25f*(calm[j+1][i]-calm[j-1][i]);
  slopes[j][i]=V{sx,sy};
  F depth=41.f+calm[j][i]+7.f*noise(173+i*.092f,48+j*.051f);
  V away=V{2.f*i-80,2.f*j-60}-path[int(t*144)].pos;
  F local=path[int(t*144)].contact*G(away.norm()/43.f);
  F distance=depth*(1-.51f*local);
  // Finite light source. The three rays share the same interface normal.
  F energy=1-.16f*oil[j][i];
  V a=raySlope(sx,sy,.323f,.24f,.915f)*(.5f*distance);
  V b=raySlope(sx,sy,.145f,.292f,.9454f)*(.5f*distance);
  V c=raySlope(sx,sy,.432f,.106f,.8956f)*(.5f*distance);
  depositLight(i+a.x,j+a.y,.48f*energy);
  depositLight(i+b.x,j+b.y,.28f*energy);
  depositLight(i+c.x,j+c.y,.24f*energy);
  V sample=raySlope(sx,sy,0,-co,si)*distance;
  refracted[j][i]=sample;
 }
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  smoothLight[j][i]=(flux[j][i-1]+2*flux[j][i]+flux[j][i+1])*.25f;
 }
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  F value=(smoothLight[j-1][i]+2*smoothLight[j][i]+smoothLight[j+1][i])*.25f;
  focus[j][i]=clamp(value-1,-.58f,1.6f)*S(0,26,min(min(i,W-i),min(j,H-j)));
 }
}
inline V sampleVector(V f[][W],V p){
 F x=p.x*.5f+40,y=p.y*.5f+30;
 if(x<1||y<1||x>=W-2||y>=H-2)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 return (f[j][i]*(1-a)+f[j][i+1]*a)*(1-b)+(f[j+1][i]*(1-a)+f[j+1][i+1]*a)*b;
}
inline F inkAt(V p){
 F x=p.x*.5f+40,y=p.y*.5f+30;
 if(x<1||y<1||x>=W-2||y>=H-2)return 0;
 int i=x,j=y;F a=x-i,b=y-j;
 return (oil[j][i]*(1-a)+oil[j][i+1]*a)*(1-b)+(oil[j+1][i]*(1-a)+oil[j+1][i+1]*a)*b;
}
