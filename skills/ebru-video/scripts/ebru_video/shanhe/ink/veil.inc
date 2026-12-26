// A wet trail retains the pigment that has actually passed the tip. Advect
// its dye and opacity with the same velocity field, including through a lift.
struct Wash {F opacity; C rgb;};
static Wash tail[H][W],nextTail[H][W];
inline Wash pigmentAt(V q){
 F x=q.x*.5f+40,y=q.y*.5f+30;
 if(x<1||y<1||x>=W-2||y>=H-2)return {};
 int i=x,j=y;F a=x-i,b=y-j;
 auto sample=[](Wash a,Wash b,F k){return Wash{a.opacity+(b.opacity-a.opacity)*k,mix(a.rgb,b.rgb,k)};};
 return sample(sample(tail[j][i],tail[j][i+1],a),sample(tail[j+1][i],tail[j+1][i+1],a),b);
}
static void trail(int id){
 F t=id*step;
 if(t<2.6f||t>16.59f)return;
 for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
   V at{2.f*i-80,2.f*j-60};
   V vel=current[j][i];
   auto w=pigmentAt(at-vel*4.05f);
   F loss=.882f+.059f*oil[j][i];
   w.opacity*=loss;w.rgb=w.rgb*loss;
   nextTail[j][i]=w;
 }
 copy_n(&nextTail[0][0],W*H,&tail[0][0]);
 for(int k=id-5;k<=id;k++){
  auto point=path[k];V motion=point.pos-path[k-1].pos;
  F speed=motion.norm();
  if(point.contact<.06f||speed<.01f)continue;
  V dir=motion*(1/speed);
  F feed=k*step;
  V site=point.pos-dir*(min(speed*6.f,17.f));
  F pigment=inkAt(site);
  C base=filmSample(site)*(1/max(.1f,pigment));
  C tone=mix(C{10,77,122},C{30,134,151},S(4.47f,7.05f,feed));
  tone=mix(tone,C{189,132,58},S(11.1f,11.93f,feed));
  tone=mix(tone,C{174,28,20},S(12.32f,12.65f,feed));
  tone=mix(tone,base,.68f*S(.15f,.70f,pigment));
  F tipX=point.pos.x*.5f+40,tipY=point.pos.y*.5f+30;
  for(int j=max(1,int(tipY)-13);j<min(H-1,int(tipY)+14);j++)
   for(int i=max(1,int(tipX)-13);i<min(W-1,int(tipX)+14);i++){
    V r{(i-tipX)*2,(j-tipY)*2};
    F s=-(r.x*dir.x+r.y*dir.y);
    F across=r.y*dir.x-r.x*dir.y;
    if(s<-.6f||s>19)continue;
    F width=1.62f+.164f*s;
    F a=sat(G(across/width)*S(20,5,s)*point.contact*.34f*sat(.3f+speed*.54f));
    auto &q=tail[j][i];
    q.rgb=q.rgb*(1-a)+tone*a;
    q.opacity=q.opacity*(1-a)+a;
   }
 }
}
