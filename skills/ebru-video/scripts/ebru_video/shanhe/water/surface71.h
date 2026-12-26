static V* orbit71;
extern "C" void parcels(V* q){orbit71=q;}
inline V drift71(V p){
 F x=p.x*.66f+2255,y=p.y*.83f+2286;
 int i=x,j=y;x-=i;y-=j;
 auto row=[&](int r){auto ptr=orbit71+(r&1023)*1024;return ptr[i&1023]*(1-x)+ptr[(i+1)&1023]*x;};
 return row(j)*(1-y)+row(j+1)*y;
}
// Intersect the pinhole ray with the free surface. The same hit point is used for the
// direct reflection, the submerged colour and the film in contact with air.
inline V hit71(Camera c,F u,F v,V p,F amount){
 F ax=(u-640)/1780.f,ay=(v-360)/1780.f;
 F dy=(c.co-ay*c.si)/(c.si+ay*c.co);
 V ray=V{-ax*(c.si+dy*c.co),dy}*amount;
 V s=p;
 for(int n=0;n<2;n++){
  Wave a=slopes(s);
  F h=1.48f*a.h+.25f*ripple37(s).h;
  s=p+ray*h;
 }
 return s;
}
extern "C" void backproject71(F* k,F* screen,F* out,int N){
 Camera cam{k[0],k[1],k[2],cosf(k[3]),sinf(k[3])};
 for(int i=0;i<N;i++){V p=cam.plane(screen[2*i],screen[2*i+1]);out[2*i]=p.x;out[2*i+1]=p.y;}
}
