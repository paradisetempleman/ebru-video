// Incident sunlight under the interface. Sample a widening aperture at the
// air entry point for each depth, rather than drawing a focus map on the lens.
inline F incident(F X,F Y,F depth,F t){
 F u=X-.341f*depth,v=Y-.19f*depth;
 F span=5+.067f*depth;
 Normal a=facet(u,v),b=facet(u+span,v+span*.31f),d=facet(u-.63f*span,v+.92f*span),e=facet(u-.13f*span,v-span);
 F nx=.22f*a.sx+.29f*b.sx+.23f*d.sx+.26f*e.sx;
 F ny=.22f*a.sy+.29f*b.sy+.23f*d.sy+.26f*e.sy;
 F open=ss(-.11f,.128f,.031f-.83f*ny+.44f*nx);
 F shadow=ss(-.43f,.60f,.48f*noise(.0034f*u+.14f*t,.0027f*v-.08f*t)+.13f*a.h);
 F dist=(u-364-18*t)*.0028f;
 return (.13f+.62f*open+.25f*shadow)*gauss(dist*.93f)*expf(-depth*.00149f);
}
