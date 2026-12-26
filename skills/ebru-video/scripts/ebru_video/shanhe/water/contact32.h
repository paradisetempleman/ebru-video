static void touches(U*d,int w,int h,F t,Camera c){
 if(t<31.58f)return;
 vessel(d,w,h,t,c,[&](){leaf::draw(d,w,h,c,t);beads::draw(d,w,h,c,t);});
 if(poleWet(t)>.01f){
  V at=poleWorld(t);
  for(int i=0;i<29;i++){
   F b=2.7f+i*.097f;
   V p=at+V{cosf(b),sinf(b)}*(1.87f+.14f*rnd(i,9));
   mark(d,w,h,c.project(p),.57f,{255,224,147},.36f*poleWet(t));
  }
 }
}
