// Film and water share a velocity. A weak depth-dependent colour return
// also passes below thin parts of the sheet, displaced by Snell refraction.
static C filmTone[H][W],tmpTone[H][W];
static F priorOil[H][W],change[H][W];
inline C filmSample(V p){
 F x=p.x*.5f+40,y=p.y*.5f+30;
 if(x<1||y<1||x>=W-2||y>=H-2)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 return mix(mix(filmTone[j][i],filmTone[j][i+1],a),mix(filmTone[j+1][i],filmTone[j+1][i+1],a),b);
}
static void collectTone(F t){
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  V at=advectedPosition(i,j,t);F x=at.x,y=at.y;
  F a=oil[j][i];
  change[j][i]=clamp(a-priorOil[j][i],-.18f,.18f);
  priorOil[j][i]=a;
  C c{};
  if(a>.002f&&x>0&&x<1279&&y>0&&y<719){
   F X=1.5f*x,Y=1.5f*y;
   int a0=X,b0=Y;
   auto *pixels=painting+b0*1920+a0;
   F u=X-a0,v=Y-b0;
   auto blend=[](Acc l,Acc r,F a){return Acc{mix(l.pigment,r.pigment,a),l.mass*(1-a)+r.mass*a};};
   Acc col=blend(blend(pixels[0],pixels[1],u),blend(pixels[1920],pixels[1921],u),v);
   if(col.mass>.002f)c=col.pigment*(1/col.mass);
   else if(t>16.6f&&t<18.87f&&x>688)c=C{48,68,71};
   else if(t>=18.32f&&x>680)c=C{19,32,39};
   else c=C{51,113,131};
  }
  tmpTone[j][i]=c*a;
 }
 for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++)
  filmTone[j][i]=(tmpTone[j][i]*4+tmpTone[j][i-2]+tmpTone[j][i+2]+tmpTone[j-2][i]+tmpTone[j+2][i])*.125f;
}
