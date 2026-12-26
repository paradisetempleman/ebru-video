// The same cross section that the point picked up fans out onto the bank.
// Dark eaves and their bronze seams take separate paths through the pool.
inline V gather(const Parcel &q,V seed,F age,F &remaining){
 V d=q.end-seed;
 F x=q.end.x-176.f,y=q.end.y-365.f;
 F high=S(421,294,q.end.y),side=tanhf(x*.082f);
 F contour=noise(q.end.x*.112f,q.end.y*.139f);
 F outer=sat(abs(x)/43);
 F wake=age/(.23f+.0015f*abs(x));
 F loft=1-expf(-wake);
 F phase=.41f*side+.77f*high+.18f*contour;
 F finish=1.27f+.55f*high+.21f*outer+.124f*side+.092f*contour;
 F ease=S(.085f+.17f*high,finish,age);
 F life=1-ease;
 F wave=age*6.1f+phase;
 F w=loft*life;
 F turn=.065f*y+.89f*phase;
 F anchor=399-16*high;
 F width=1.31f+.26f*sinf(turn+wave*.52f);
 F fan=width*loft*(.39f+.61f*S(0,.61f,age));
 F mx=x*fan+loft*(11*sinf(turn+wave*.77f)+4.2f*contour);
 F plume=1-expf(-age*15.4f);
 F my=(anchor-seed.y)*plume*(.97f+.055f*sinf(phase+wave*.41f));
 F fold=plume*S(.94f,.26f,age);
 mx+=fold*(14.8f*sinf(.143f*y+.61f*side+.59f*wave)+3.7f*cosf(.119f*x+wave));
 my+=fold*(8.1f*cosf(.092f*y-.093f*x-.49f*wave)+5.3f*sinf(.084f*x+.088f*y+wave)+2.1f*contour);

 my+=loft*(7.7f*sinf(.103f*x+turn*.56f+wave)+.19f*x*cosf(turn+wave*.35f));
 // The overlapping plumes stretch through each other at different heights.
 V pool=seed+V{mx,my};
 V carried=lookup(stress,pool.x+OX,pool.y+OY);
 pool=pool+carried*(.54f*loft/(1+.036f*carried.norm()));
 V e=pool-q.end;
 F drag=.087f*sinf(3.14159f*ease)*sinf(turn+wave*.44f);
 V at=q.end+e*life+V{-e.y,e.x}*drag;
 F tail=G((age-finish+.075f)/.36f)*S(0,.72f,age);
 at=at+V{1.7f*sinf(.105f*y+wave),1.18f*cosf(.104f*x+wave+.058f*y)}*tail;
 remaining=w;
 return at;
}
