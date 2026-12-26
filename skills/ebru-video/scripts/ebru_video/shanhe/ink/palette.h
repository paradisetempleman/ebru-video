#include "alpha.h"
inline C allInk(V world,V xy,F z,F r,Cam cam,F n,F m,F &a){
 F x=xy.x,y=xy.y,t=cam.t;
 C c=sourceInk(xy,world,z,r,cam,n,m,a);
 if(t<2.55)return c;
 c=ripplebed::wetBank(c,world,xy,t,n);
 V drift=localOffset(xy,t);
 F wet=1-S(24.9,27.67,t);
 F f=veins(x*.0035f+.03f*n,y*.004f+.021f*n,.094f*t);
 F tweak=wet*(.44f*n+.18f*f+.16f*m);
 if(x<768||t<16.625f||t>=18.56f){
   F gain=x<740?.42f:.64f;
   F lampOn=windowed(13.1f,14.69f,16.62f,16.89f,t);
   F rad=sq((x-922)/118)+sq((y-360)/91);
   F bulge=1-.004f*lampOn*G(rad-.71f);
   F dx=x+(x-922)*(bulge-1),dy=y+(y-360)*(bulge-1);
   F shade=G(len((x-930)/106,(y-380)/98));

   if(lampOn>0&&x>685){
    F X=x-922,Y=y-360;
    F angle=.119f*Y-.056f*X+.26f*n;
    F zone=G(len((X-16)/137,(Y-33)/92));
    F lip=S(.65f,1.39f,rad)*S(3.38f,1.21f,rad);
    c=c*(1-lampOn*(.171f*zone+.13f*shade+.092f*zone*lip));
    F leak=G((Y-95-.058f*X-4*m)/21)*G(X/104);
    c=c+C{31,4,-12}*(lampOn*leak*(.71f+.21f*sinf(angle+1.4f*t)));
   }
   c=material(c,dx+gain*drift.x+tweak*.48f,dy+gain*drift.y+tweak*.46f,t,n,m);
   if(x>758&&t>=12.42f&&t<16.625f){
    F hot=S(13.64f,15.28f,t)*S(16.78f,16.41f,t);
    F light=G(len((x-935)/65,(y-370)/61));
    c=c+C{38,29,6}*(hot*light*(1+.12f*n));
    c=floatLamp::foldInk(c,dx-922+gain*drift.x,dy-360+gain*drift.y,t);
    // Warm return on the underside, attenuated by distance below the lip.
    F q=(x-922)/118;
    F skirt=360+91*sqrtf(sat(1-q*q));
    F dist=y-skirt;
    F wet=S(0,7,dist)*S(69,14,dist)*S(.99f,.67f,abs(q));
    if(wet>0){
     V v=ripplebed::sampleVector(ripplebed::slopes,world);
     F ret=sat(.42f+1.3f*v.x-2.85f*v.y+.125f*n);
     F goldRay=G((dist-14-7*n+53*v.y)/2.45f);
     c=mix(c,C{223,108,52},hot*wet*(.28f*ret+.11f*goldRay));
    }
   }
 }
 #include "rupture.h"
 F weight=sampleField(tension,x+OX,y+OY);
 weight*=1-.83f*G((x-178)/29)*G((y-352)/75)*windowed(6.88f,7.12f,7.73f,8.01f,t);
 if(weight>.006f&&t<26.4f){
  F rel=sampleField(strand,x+OX,y+OY);
  F age=sampleField(life,x+OX,y+OY);if(t>18.5f&&t<22.88f)age=t;
  F b=rel*10+.51f*f+.92f*n;
  C col=mix(deep,cyan,.45f+.28f*sinf(b)+.19f*cosf(2.47f*b+m));
  col=mix(col,gold,S(11.39,12.09,age));
  col=mix(col,mix(ruby,coral,.5f+.36f*sinf(b*1.35f)),S(12.35,12.76,age));
  col=mix(col,C{10,19,26},S(17.25f,17.88f,t));
  col=mix(col,gold,.62f*G((abs(rel)-.47f)/.08f));
  col=mix(col,white,.41f*G((rel+.15f)/.092f));
  auto carried=ripplebed::pigmentAt(xy);
  if(carried.opacity>.016f)col=mix(col,carried.rgb*(1/carried.opacity),.34f*carried.opacity);
  c=mix(c,col,sat(weight*.79f));

 }
 if(t<16.58f){
   auto wake=ripplebed::pigmentAt(xy);
   if(wake.opacity>.004f){
     F join=S(2.60f,3.0f,t)*S(16.58f,15.92f,t);
     F wetMix=(.48f-.23f*sat(weight))*(1-.40f*ripplebed::inkAt(xy));
     c=mix(c,wake.rgb*(1/wake.opacity),sat(wake.opacity*join*wetMix));
   }
 }
 #include "bridge.inc"
 c=writeInk(lake::liquid(c,xy,t,n,m),xy,t,n,m);
 // The physical support is shaded separately after projecting the wet film.
 a=max(a,weight);
 return c;
}
