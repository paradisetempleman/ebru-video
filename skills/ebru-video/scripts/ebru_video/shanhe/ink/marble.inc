// Evolve material labels on the surface, not a raster of the finished picture.
// A second, mobile dilute fraction can leave the bank after the brush has gone.
static V lagMap[H][W],nextMap[H][W],orbital[H][W],drift[H][W];
static F cohesion[H][W];
struct Tint{C dye;F amount;};
static Tint fringe[H][W],nextFringe[H][W];
static inline Tint tintAt(V p){
 F x=p.x*.5f+40,y=p.y*.5f+30;
 if(x<1||y<1||x>=W-2||y>=H-2)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 auto lerp=[](Tint l,Tint r,F a){return Tint{mix(l.dye,r.dye,a),l.amount+(r.amount-l.amount)*a};};
 return lerp(lerp(fringe[j][i],fringe[j][i+1],a),lerp(fringe[j+1][i],fringe[j+1][i+1],a),b);
}
static void carryPigment(int frame){
 if(frame<61)return;
 F t=frame/24.f;
 F arrive=S(2.62f,4.98f,t);
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
  V pos{i*2.f-80,j*2.f-60};
  auto &a=waves[j*W+i];F oiliness=oil[j][i];
  V orbit=V{a.x,a.y};
  V transport=orbital[j][i]-orbit;
  orbital[j][i]=orbit;
  if(i>445)continue;
  // Cross-stream velocity and the wake share their material coordinates.
  V surfaceVelocity=current[j][i];
  V fromTool=surfaceVelocity*(.91f/(.38f+surfaceVelocity.norm()));
  V gradient{(oil[j][i+1]-oil[j][i-1])*.5f,(oil[j+1][i]-oil[j-1][i])*.5f};
  F edge=gradient.norm();
  V outward=gradient*(-1.f/(.065f+edge));
  V along{-outward.y,outward.x};
  F strain=a.h*.25f+a.focus*.51f;
  F density=sampleGrid(wide,pos.x,pos.y);
  F lock=S(.16f,.64f,density);
  cohesion[j][i]=lock;
  F tower=G((pos.x-177)/50)*G((pos.y-364)/66);
  F move=arrive*(1-.40f*lock)*(1-.44f*tower);
  // Tangential diffusion at the floating edge; the bulk is more viscous.
  V orbVelocity=transport*(1.12f-.34f*oiliness);
  F shear=(along.x*transport.x+along.y*transport.y);
  // Along-bank flow follows the river turns. Higher viscosity damps
  // motion of a dense core and the laminar outer edge responds to the passing swell.
  F wetBend=S(378,570,pos.y)*S(654,419,pos.x);
  V riverSlip=along*(wetBend*.19f*(.73f+.22f*a.h));
  V v=(riverSlip+orbVelocity+along*(1.31f*shear+.139f*strain)+outward*(.12f*strain)+fromTool*.91f)*move;
  drift[j][i]=drift[j][i]*.78f+v*.22f;
  V q=drift[j][i];
  V offset=sampleVector(lagMap,pos-q)-q;
  // A weak restoring force preserves the composition without stopping advection.
  nextMap[j][i]=offset*(.986f-.019f*lock);
  F eddy=along.x*a.x+along.y*a.y;
  V travel=q*1.68f+outward*(.38f+.39f*abs(strain))+fromTool*.43f+along*(eddy*.47f);
  Tint back=tintAt(pos-travel);
  F retain=.965f-.045f*lock;
  F border=S(1,33,min(min(i,W-i),min(j,H-j)));
  F dose=sampleGrid(small,pos.x,pos.y);
  F source=sat((.013f+.35f*edge+.061f*sat(abs(change[j][i])*8))*oiliness)*S(4.82f,5.8f,t)*S(750,628,pos.x)*S(.018f,.31f,dose);
  F carry=retain*(1-source)*border;
  C local=filmTone[j][i]*(1/max(.16f,oiliness));
  nextFringe[j][i]={back.dye*carry+local*source,back.amount*carry+source};
 }
 for(int j=1;j<H-1;j++){
  copy_n(&nextMap[j][0],446,&lagMap[j][0]);
  copy_n(&nextFringe[j][0],446,&fringe[j][0]);
 }
}
inline C wetBank(C bath,V world,V sheet,F t,F gn){
 if(world.x>752||t<4.8f)return bath;
 V u=sampleVector(drift,world);
 V n=sampleVector(slopes,world);
 V root=world+u*1.35f+n*7.4f;
 auto w=tintAt(root);
 if(w.amount<.003f)return bath;
 C dye=w.dye*(1.f/w.amount);
 F edge=sat(inkAt(world));
 F curve=sat(inkAt(root+n*21)-edge);
 // Separation of pearlescent and blue-green fractions along a moving density boundary.
 F dx=tintAt(root+V{2,0}).amount-tintAt(root-V{2,0}).amount;
 F dy=tintAt(root+V{0,2}).amount-tintAt(root-V{0,2}).amount;
 F wet=sat(7*len(dx,dy));
 F grit=sat(.45f+.36f*gn+.26f*(dx-dy));
 F coverage=sat(w.amount*.45f+curve*.09f)*S(.92f,.1f,edge)*S(0,20,min(min(world.x,720-world.y),world.y))*S(741,621,world.x);
 F vein=G((w.amount-.155f)/.019f)+.52f*G((w.amount-.076f)/.007f);
 C color=mix(dye,C{128,178,171},.14f);

 F gold=sat((dye.r-dye.b)/76.f);
 F glint=sat(vein*wet*grit)*S(0,35,min(world.x,720-world.y))*S(728,600,world.x);
 return mix(mix(bath,color,coverage),mix(C{127,190,202},C{243,206,133},gold),.28f*glint)
       +C{235,233,216}*(.104f*glint+.044f*sat(-dy*4.f)*coverage);
}
// Filter transport over a capillary radius while preserving original colour resolution.
static V fatty[H][W],bulkMove[H][W];
static void cohesionPass(){
 for(int j=2;j<H-2;j++)for(int i=2;i<395;i++){
   V q=lagMap[j][i];
   fatty[j][i]=q*(1.48f/(1+q.norm()*.098f));
 }
 for(int k=0;k<3;k++){
  for(int j=2;j<H-2;j++)for(int i=2;i<393;i++)
    bulkMove[j][i]=(fatty[j][i-2]+fatty[j][i+2]+(fatty[j][i-1]+fatty[j][i+1])*4+fatty[j][i]*6)*.0625f;
  for(int j=2;j<H-2;j++)for(int i=2;i<393;i++)
    fatty[j][i]=(bulkMove[j-2][i]+bulkMove[j+2][i]+(bulkMove[j-1][i]+bulkMove[j+1][i])*4+bulkMove[j][i]*6)*.0625f;
 }
}
