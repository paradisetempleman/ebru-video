// Pigment mass raises the water. Prefilter heights only; preserve the original colour veins.
static F relief[540][960],small[540][960],wide[540][960];
template<int R>void blur(F src[][960],F dst[][960]){
 static F tmp[540][960];
 F f=1.f/(2*R+1);
 for(int j=0;j<540;j++){
  F s=0;
  for(int x=-R;x<=R;x++)s+=src[j][max(0,x)];
  for(int i=0;i<960;i++){
   tmp[j][i]=s*f;s+=src[j][min(959,i+R+1)]-src[j][max(0,i-R)];
  }
 }
 F sums[960]={};
 for(int y=-R;y<=R;y++)for(int x=0;x<960;x++)sums[x]+=tmp[max(0,y)][x];
 for(int j=0;j<540;j++){
  int n=min(539,j+R+1),o=max(0,j-R);
  for(int i=0;i<960;i++){dst[j][i]=sums[i]*f;sums[i]+=tmp[n][i]-tmp[o][i];}
 }
}
void mass(){
 for(int j=0;j<540;j++)for(int i=0;i<960;i++){
  Acc *p=painting+2*i+3840*j;
  F m=p[0].mass+p[1].mass+p[1920].mass+p[1921].mass;
  C q=p[0].pigment+p[1].pigment+p[1920].pigment+p[1921].pigment;
  F light=(q.r*.26f+q.g*.6f+q.b*.14f)/(255*max(.001f,m));
  relief[j][i]=sat(m*.245f)*(.52f+.75f*(1-sat(light)))+.28f*sat(m*.018f);
 }
 blur<1>(relief,small);blur<2>(small,small);blur<6>(small,wide);blur<6>(wide,wide);
}
inline F sampleGrid(F a[][960],F x,F y){
 x=clamp(.75f*x,0.f,958.99f);y=clamp(.75f*y,0.f,538.99f);int i=x,j=y;F u=x-i,v=y-j;
 return (1-u)*((1-v)*a[j][i]+v*a[j+1][i])+u*((1-v)*a[j][i+1]+v*a[j+1][i+1]);
}
V blueSource(V xy,F t){
 if(xy.x>606||xy.y<105)return {600,600};
 F squeeze=S(5.31f,7.65f,t)*S(401,525,xy.y);
 V loc=xy;
 F flow=G((xy.x-134)/176);
 F bend=18.f+12.f*sinf(xy.x*.023f+2.55f)+.126f*(xy.x-145);
 loc.y+=(xy.y-origin.y+bend)*squeeze*flow*4.76f;
 loc.x-=squeeze*flow*(xy.x-144)*.14f;
 V d=lookup(dye,loc.x+OX,loc.y+OY)-origin;
 return d*(1/unit);
}
static F tension[H][W],strand[H][W],life[H][W];
