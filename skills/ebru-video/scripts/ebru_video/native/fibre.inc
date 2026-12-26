 // Folded cloth follows the limbs. Varying sections and phase distinguish
 // stretched outside folds from bunching at elbows, knees and lower hem.
 void linen(P3 a,P3 b,F r0,F r1,F puff,C dye,F phase){
  P3 z=norm(b-a),u=norm(cross(z,P3{.27f,.985f,.13f})),v=cross(z,u);
  constexpr int n=37,m=16;
  auto pt=[&](int i,int j){
   F f=F(j)/m,t=2*PI*i/n;
   F flutter=sin(3.07f*time+phase+f*2.8f)*.021f;
   F p=t+.21f*sinf(3.7f*f+phase)+flutter;
   F radius=lerp(r0,r1,f)+puff*sinf(PI*f);
   F fold=.11f*sinf(p*6+phase)+.057f*cosf(p*8+3*f)+.06f*sinf(f*17+2*t);
   fold=fold*.58f+.033f*sinf(5*t+12*f+phase)*cosf(6*f-2*t);
   F cuff=(nref>=2&&nref<=5?.115f:.038f)*G((f-.76f+.047f*sinf(t*2+phase))/.13f);
   V w{cosf(t),sinf(t)};
   return a+(b-a)*f+(u*w.x+v*(.92f*w.y))*(radius*(1+fold+cuff))+
    P3{.44f*sinf(t+phase)*sinf(PI*f),0,-.93f*sin(PI*f)-.51f*sinf(t*3)*f};
  };
  for(int j=0;j<m;j++)for(int i=0;i<n;i++){
   P3 p=pt(i,j),q=pt(i+1,j),r=pt(i,j+1),o=pt(i+1,j+1);
   P3 h=norm(cross(q-p,r-p));
   F sunlight=sat(.34f*h.x-.76f*h.y+.61f*h.z);
   F rim=sq(sat(.65f*h.z-.51f*h.y+.48f*h.x));
   C c=dye*(.99f+.47f*sunlight+.13f*h.z+.045f*rnd(j,i))+C{69,56,30}*rim;
   quad(p,q,o,r,c);
   if(j==0)triangle(p,q,a,c*.78f);
   if(j==m-1)triangle(r,o,b,c*.72f);
  }
 }
 void basket(P3 base){
  stick(base,base+P3{0,0,5.93f},4.12f,5.13f,{144,90,48},17);
  stick(base+P3{0,0,5.93f},base+P3{0,0,8},5.13f,2.96f,{193,151,93},18);
  stick(base+P3{0,0,8},base+P3{0,0,8.41f},2.26f,2.35f,{54,31,13},15);
  for(int j=0;j<19;j++){
   F t=2*PI*j/19;
   P3 offset{cosf(t),sinf(t),0};
   stick(base+offset*4.2f,base+offset*5.23f+P3{0,0,6},.24f,.16f,{113,75,41},4);
  }
 }
 void strawHat(P3 h,F lean){
  // Slightly warped brim and curved, tilted woven straw crown.
  P3 axis=norm(P3{.165f*lean+.085f,-.118f+.096f*lean,1}),u=norm(cross({0,1,0},axis)),v=cross(axis,u);
  auto pt=[&](int j,F f){
    F t=2*PI*j/48;
    F r=9.58f*f*(.995f+.026f*sin(5*t)+.032f*cos(3*t-.16f*time));
    return h+(u*cosf(t)+v*sinf(t))*r+axis*(5.93f*(1-powf(f,.88f))+.31f*f*sinf(t*4)+.42f*f*cosf(2*t));
  };
  for(int i=0;i<48;i++){
   F t=2*PI*i/48;
   F light=.64f+.46f*sat(.68f-.7f*sinf(t)+.26f*cosf(t));
   for(int k=0;k<8;k++){
    F a=k*.125f,b=a+.125f;
    C s=C{215,168,91}*(light*(.95f+.055f*rnd(i,k)+.078f*rnd(i,0)+.038f*rnd(0,k)));
    quad(pt(i,a),pt(i+1,a),pt(i+1,b),pt(i,b),s);
   }
   triangle(pt(i,1),pt(i+1,1),h-axis*.3f,C{57,34,14});
   stick(pt(i,1),pt(i+1,1),.24f,.23f,C{176,120,64}*light,5);
   for(int k=0;k<3;k++){
    P3 r=pt(i,1),n=pt(i+1,1);
    F f=.1667f+.3333f*k;
    P3 p=r*(1-f)+n*f;
    stick(p,p+(p-h)*(.034f+.018f*rnd(i,k))+P3{0,0,-.27f+.39f*rnd(k,i)},.081f,.016f,C{181,132,76}*light,3);
   }
  }
 }
