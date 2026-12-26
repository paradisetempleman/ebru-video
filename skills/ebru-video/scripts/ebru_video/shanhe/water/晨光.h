inline C morning(V p,V q,Wave w,F t,F angle,Light f){
 F x=q.x,y=q.y,coast=vapor::shore(x),a=t-33.625f;
 F d=y-coast;
 if(d< -2.4f)return vapor::low(vapor::lookup(x,y),x,y,t);
 F fl=fbm(.0038f*x-.024f*a,.009f*y+.012f*a,4);
 F grain=noise(.013f*x+.061f*a,.128f*y+.6f*fl);
 C pool=lakeLight(p,q,w,t,{230,236,217},f,fl,grain);
 if(d<130){
  F level=S(-2,79,d);
  F u=x+(f.normal.x*137+6*grain+2.1f*w.h)*(.21f+level);
  F v=vapor::shore(u)-d*.97f+(f.normal.y*155+3*grain+2*w.h)*(.18f+level);
  F blur=.4f+level*(2.4f+abs(f.normal.y)*66);
  C reflect=vapor::lookup(u,v)*.45f+vapor::lookup(u+blur,v+.6f*blur)*.27f+vapor::lookup(u-1.3f*blur,v-.68f*blur)*.28f;
  F poolLight=G((x-vapor::sx)/109)*vapor::irradiance;
  reflect=reflect*.88f+C{7,22,22}+C{64,28,4}*(poolLight*f.Sun);
  F hot=G((u-vapor::sx)/39)*G((v-vapor::center)/34);
  reflect=reflect+C{50,16,-9}*(hot*(.41f+.54f*level));
  pool=mix(pool,reflect,(.86f-.62f*level)*S(126,56,d));
  if(d<3)pool=mix(vapor::lookup(x,y),pool,S(-2,2.9f,d+.39f*grain));
  pool=vapor::low(pool,x,y,t);
 }
 return pool;
}
