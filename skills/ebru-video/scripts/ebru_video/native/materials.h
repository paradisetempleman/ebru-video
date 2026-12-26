// Source textures are sampled in the coordinates of real, independently
// moving surfaces. Supersampled material lookups filter the small details.
namespace surface36 {
struct Texture {U *p; int width,height;};
Texture bamboo,person;
inline C sample(Texture tex,F u,F v,C base,F weight,F scale){
 if(!tex.p)return base;
 u=clamp(u,3.f,F(tex.width-5));v=clamp(v,3.f,F(tex.height-5));
 int i=u,j=v;
 F c=0;C sum{};
 for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++){
   U*p=tex.p+4*((j+2*b)*tex.width+i+2*a);
   F w=(p[3]/255.f)*(a==0?1.5f:1)*(b==0?1.5f:1);
   sum=sum+C{F(p[0]),F(p[1]),F(p[2])}*w;c+=w;
 }
 if(c<4)return base;
 C col=sum*(scale/c);
 return mix(base,col,sat(weight*S(4,10,c)));
}
}
extern "C" void materials36(U*a,U*b){
 surface36::bamboo={a,2172,724};surface36::person={b,1536,1024};
}
