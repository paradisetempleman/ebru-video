struct Normal { F sx,sy,h;
 Normal operator*(F a)const{return {sx*a,sy*a,h*a};}
 Normal operator+(Normal q)const{return {sx+q.sx,sy+q.sy,h+q.h};}
};
static Normal *ocean;
extern "C" void sheet(float*field){ocean=(Normal*)field;}
inline Normal facet(F x,F y){
 x=x*.5f+4096;y=y*.5f+4096;
 int a=x,b=y;x-=a;y-=b;
 Normal *p=ocean+((b&1023)<<10),*q=ocean+(((b+1)&1023)<<10);
 return (p[a&1023]*(1-x)+p[(a+1)&1023]*x)*(1-y)+(q[a&1023]*(1-x)+q[(a+1)&1023]*x)*y;
}
