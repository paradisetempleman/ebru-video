// Reconstruct a short liquid thread between the actual contact point and
// the lifted metal tip. Each end retracts separately after the neck breaks.
static V rootProjection;
static F pullLength,pullRelease,pullLoad;
static void wetLift(Cam c){
 pullLoad=0;
 if(c.t<2.8f||c.t>15.3f||c.pin.contact>.67f)return;
 int k=int(roundf(c.t*144));
 int j=k;
 while(j>k-38&&path[j].contact<.67f)--j;
 if(j<=k-38)return;
 F age=(k-j)*step;
 V root=path[j].pos;
 V delta=c.pin.pos-root;
 F stretch=sqrtf(sq(delta.norm())+sq(c.pin.z));
 if(stretch<.24f || stretch>49.f)return;
 V slip=ripplebed::sampleVector(ripplebed::current,root);
 root=root+delta*(.09f*S(29,6,stretch))+slip*2.25f;
 F height=heightAt(root,(root-origin).norm(),c);
 rootProjection=projection(root,height,c);
 pullLength=stretch;
 pullRelease=S(17.4f,31.6f,stretch);
 pullLoad=S(0,.018f,age)*S(.216f,.10f,age)*S(46,24,stretch);
}
inline C capillary(C c,F x,F y,Cam camera){
 if(pullLoad<.001f)return c;
 V p{x,y},r=rootProjection-tipScreen,d=p-tipScreen;
 F span=r.norm();if(span<1.1f||abs(d.x)>span+7||abs(d.y)>span+7)return c;
 F u=(d.x*r.x+d.y*r.y)/(span*span);
 if(u<-.24f||u>1.22f)return c;
 F v=(r.x*d.y-r.y*d.x)/span;
 F a=sat(u);
 v-=a*(1-a)*min(7.f,.19f*span)*(r.x/span);
 F ends=G(a/.128f)+1.26f*G((1-a)/.211f);
 F radius=(.59f+.85f*ends)*camera.scale/(1+.052f*pullLength);
 F neck=1-S(.0f,.16f,pullRelease)*S(.48f-.57f*pullRelease-.03f,.48f-.57f*pullRelease+.02f,a)*S(.48f+.62f*pullRelease+.03f,.48f+.62f*pullRelease-.02f,a);
 radius*=neck;
 F dist=len(v,(u-a)*span);
 C body=camera.t>12.48f?C{163,38,18}:C{10,86,117};
 body=body+white*(.62f*G((v+.48f*radius)/.46f));
 F amount=S(radius+.63f,radius-.55f,dist)*S(0,.32f,radius)*pullLoad;
 return mix(c,body,sat(amount));
}
