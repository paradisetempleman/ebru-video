// Light reaches different depths through the same moving surface. Deposit
// refracted energy, then integrate over the finite extent of the source.
namespace flux {
constexpr int W=1024,H=1024;
static F field[3][H][W],tmp[H][W];
static F last=-100.f;
inline void diffuse(int n,int r){
 auto &p=field[n];F inv=1.f/(2*r+1);
 for(int j=0;j<H;j++){
  F sum=0;for(int i=-r;i<=r;i++)sum+=p[j][i&1023];
  for(int i=0;i<W;i++){
    tmp[j][i]=sum*inv;
    sum+=p[j][(i+r+1)&1023]-p[j][(i-r)&1023];
  }
 }
 F line[W]={};
 for(int j=-r;j<=r;j++)for(int i=0;i<W;i++)line[i]+=tmp[j&1023][i];
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
   p[j][i]=line[i]*inv;
   line[i]+=tmp[(j+r+1)&1023][i]-tmp[(j-r)&1023][i];
 }
}
static void trace(F t){
 if(abs(t-last)<.0001f||t>7.72f)return;
 last=t;
 fill_n(&field[0][0][0],3*W*H,0.f);
 constexpr F ix=.383f,iy=.222f,iz=.8967f,eta=.75018f;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  Normal a=ocean[y*W+x];
  F nz=1/sqrtf(1+sq(a.sx)+sq(a.sy));
  F cost=sat(nz*(iz+ix*a.sx+iy*a.sy));
  F tr=sqrtf(1-sq(eta)*(1-sq(cost)));
  F bend=(tr-eta*cost)*nz;
  F rayx=(ix*eta+bend*a.sx)/(iz*eta+bend),rayy=(iy*eta+bend*a.sy)/(iz*eta+bend);
  for(int l=0;l<3;l++){
    F travel=(l==0?26.f:l==1?68.f:128.f)+.49f*a.h;
    F u=x+travel*rayx+1024,v=y+travel*rayy+1024;
    int i=int(u),j=int(v);u-=i;v-=j;
    F energy=.81f+.21f*cost;
    auto &p=field[l];
    p[j&1023][i&1023]+=(1-u)*(1-v)*energy;
    p[j&1023][(i+1)&1023]+=u*(1-v)*energy;
    p[(j+1)&1023][i&1023]+=(1-u)*v*energy;
    p[(j+1)&1023][(i+1)&1023]+=u*v*energy;
  }
 }
 for(int n=0;n<3;n++){
  int r=(n==0?2:n==1?4:7);
  diffuse(n,r);diffuse(n,r+1);diffuse(n,r);
 }
}
inline F at(F x,F y,int l){
 auto &p=field[l];
 x=x*.5f+2048;y=y*.5f+2048;
 int i=x,j=y;x-=i;y-=j;
 return ((1-x)*p[j&1023][i&1023]+x*p[j&1023][(i+1)&1023])*(1-y)
       +((1-x)*p[(j+1)&1023][i&1023]+x*p[(j+1)&1023][(i+1)&1023])*y;
}
inline F light(F x,F y,F z){
 F a=ss(50,137,z),b=ss(136,256,z);
 F e=(1-a)*at(x,y,0)+a*((1-b)*at(x,y,1)+b*at(x,y,2));
 return tanhf((e-1)*2.3f);
}
}
