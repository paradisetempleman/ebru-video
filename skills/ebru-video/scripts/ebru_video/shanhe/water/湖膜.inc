inline C crosslight(C c,C bg,Light f,Wave w,V p,F t){
 F mass=sat((abs(c.r-bg.r)+abs(c.g-bg.g)+abs(c.b-bg.b))*.0065f);
 if(mass<.0001f)return c;
 V n=f.normal;
 Travel m=shift83(p);
 F metal=S(14,95,c.r-c.b)*S(83,162,c.g);
 F script=S(682,733,p.x);
 F tilt=n.y+.31f*n.x+.028f*m.edge.y-.12f*m.squeeze;
 F ridge=G((tilt-.034f)/.022f)*G((n.x-.009f+.018f*m.edge.x)/.057f);
 F low=G((tilt+.045f)/.033f);
 F strain=sat(.28f+.23f*m.edge.length()+.42f*m.stress+.27f*m.tail.length()+1.25f*m.pressure);
 F face=(.13f+.79f*strain)*ridge;
 C tint=mix(f.tint,{255,223,145},sat(.49f*metal+.41f*f.Sun));
 F gleam=G((tilt+.014f*m.shear.y-.018f*m.residual.x+.027f*m.tail.x-.013f*m.tail.y-.066f)/.015f)*S(.055f,.3f,m.stress);
 F shine=.026f*gleam+.108f*face+.026f*f.window+.18f*sat(f.Sun)+.135f*metal*ridge;
 C lit=mix(c,tint,mass*shine);
 F shoulder=S(251,147,gray82(lit));
 F val=(.41f-.22f*script)*flash82+34*n.y+13*n.x-4.2f*low+2.2f*w.h-20*m.squeeze;
 return lit+C{1,.98f,.86f}*(mass*val*(val>0?.26f+.74f*shoulder:1));
}
