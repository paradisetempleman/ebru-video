// Radiance above the lake is sampled separately from the film. The geometry,
// transported paint, underwater ray, and skylight share the evolving wave field.
struct Light{V normal;F glint,skim,window,gold,Sun,film;C tint;};
inline Light exposure75(V p,V q,Wave w,F t){
 Wave a=ripple37(p+V{w.h*.73f+w.x*1.68f,w.h*.54f+w.y*2.01f});
 F d=q.x-vapor::sx,y=q.y;
 F breeze=noise(.024f*p.x+.087f*t,.086f*p.y-.14f*t);
 F field=noise(.006f*p.x-.037f*t,.015f*p.y+.042f*t);
 F ch=S(192,596,y)*(.65f+.27f*breeze+.22f*field);
 F nx=w.x*.78f+a.x*ch,ny=w.y*.92f+a.y*ch;
 F facing=ny+.43f*nx;
 F window=G((facing-.033f-.017f*field)/.025f)*G((nx-.007f)/.084f);
 F skim=G((ny+.074f-.19f*nx)/.026f)*G((nx+.009f)/.078f);
 F glint=G((ny+.28f*nx+.033f+.000043f*(y-433))/.017f)*G((nx+.031f)/.052f);
 F track=(d+19*breeze+8*field);
 F width=17+.087f*max(0.f,y-180)+9*field;
 F gold=G(track/width);
 F bias=(y-2*185+vapor::center)*.00017f;
 F across=nx+.00093f*d+.006f*field;
 F pool=G(across/.056f)*G((ny-bias+.013f*breeze)/.026f);
 F point=G((ny-bias-.012f*field)/.017f)*G(across/.034f);
 F sun=(pool+.87f*point+.32f*window)*(.34f+.66f*gold)*G(track/(width*2.73f));
 F light=sat(.14f+.43f*window+.32f*skim+.21f*glint+2.46f*ny);
 return {{nx,ny},glint,skim,window,gold,sun,light,mix({212,238,243},{255,215,156},sat(gold*.86f+.21f*G(d/334)))};
}
inline C lakeLight(V p,V q,Wave w,F t,C sky,Light f,F fl,F thread){
 F d=q.x-vapor::sx,y=q.y;
 F depth=S(175,809,y+.72f*thread);
 F distant=S(165,299,y);
 F wind=noise(.024f*p.x-.164f*t,.049f*p.y+.117f*t);
 F lee=fbm(p.x*.006f+.67f*w.x,p.y*.012f+.84f*w.y+.02f*t,3);
 F focus=G((p.y-646)/87)*G((p.x-craft(t).x)/186);
 F ny=f.normal.y,nx=f.normal.x;
 F theta=clamp(.33f+.00053f*(y-293)+.74f*ny-.21f*nx,.14f,.84f);
 F trans=sqrtf(1-.5625f*(1-theta*theta));
 F fres=.5f*(sq((theta-1.333f*trans)/(theta+1.333f*trans))+sq((trans-1.333f*theta)/(trans+1.333f*theta)));
 // Refraction of a broad, mottled, shallow jade volume.
 F path=1/trans;
 F bed=fbm((p.x-96*nx*path+21*w.h)*.0077f,(p.y-115*ny*path+10*w.h)*.018f,3);
 C body=mix(C{157,197,182},C{33,108,121},depth*.95f);
 body=body+C{21,16,10}*(bed*.96f+fl*.56f)+C{1,.94f,.81f}*(5*w.h+67*ny+38*nx);
 F warm=G(d/237)*G((y-271)/253);
 F back=G((d-311)/223)*G((y-385)/185);
 F cliff=G((q.x-1095+86*nx)/190)*G((y-219+63*ny)/57);
 C env=mix({198,224,228},{245,241,221},sat(.46f+.29f*fl+.54f*back-.18f*depth));
 env=env+C{12,11,7}*(wind*.39f+lee*.31f)+C{-55,-43,-24}*(.51f*cliff);
 F amount=sat(.596f-.31f*depth+fres*1.04f+.047f*lee+.13f*back);
 C pool=mix(body,env,amount);
 pool=mix(pool,C{247,164,106},warm*(.26f+.37f*vapor::irradiance+.091f*lee+.115f*thread));
 F film=distant*(.50f+.29f*depth+.18f*focus);
 F light=film*(.31f*f.window+.16f*f.skim+.17f*f.glint+.099f*wind+.021f*thread);
 pool=pool+C{66,67,66}*light+C{.98f,1,.96f}*((116*ny+44*nx+2.3f*w.h)*film);
 // Broken warm reflection from the sun. No independent sparkle particles.
 // An elongated image of the sky through the short wind waves, carried by the gravity waves.
 Wave fine=ripple37(p);
 F line=ny+.34f*nx+.68f*fine.y;
 F group=G((line-.047f-.012f*lee)/.017f)*G((nx+.024f)/.049f);
 F skyband=G((line-.055f)/.044f);
 F patch=sat(.38f+.83f*lee+.64f*wind+.22f*fl);
 F stray=G((nx+.51f*fine.x+.025f)/.034f)*G((ny-.047f-.017f*lee)/.020f);
 F shoulder=G((d+243)/261)*G((y-539)/196);
 F reflected=distant*(.42f+.33f*shoulder)*(.21f+.29f*focus+.42f*patch)*(.76f+.28f*wind+.23f*fl);
 pool=pool+C{128,127,116}*(reflected*(.45f*group+stray*.61f+.107f*skyband));
 pool=pool-C{28,23,14}*(reflected*G((line+.059f)/.039f));
 flash82=(116*ny+44*nx+2.3f*w.h)*film+66*light+128*reflected*(.45f*group+stray*.61f+.107f*skyband)-28*reflected*G((line+.059f)/.039f)-5.5f;
 F sun=S(177,225,y)*S(753,301,y)*(.16f+1.2f*vapor::irradiance);
 F halo=(.16f+.058f*lee)*G((d+6*thread)/117)*G((y-276)/213);
 F flare=(.19f*f.gold+1.08f*f.Sun)*sun;
 pool=pool+C{97,38,-7}*(halo*(.24f+.92f*vapor::irradiance)+sun*f.gold*.32f);
 pool=mix(pool,{362,243,121},sat(.54f*flare));
 pool=pool+C{209,119,46}*(f.Sun*sun*.97f);
 F fade=S(159,240,y+6*fl+1.65f*thread);
 return mix(sky,pool,fade);
}
// Pigment sits directly on the water. Thin deposits extend past the wet rim.
// Thickness controls local refraction, the oily lens and the reflected light.
inline C emulsion(C bg,V uv,V p,V ref,Wave w,Light l,F t,bool script){
 F x=uv.x,y=uv.y;
 bool seal=script && x>897 && y>570;
 F safe=script?S(701,729,x):S(708,653,x);
 if(!script)safe*=S(519,412,y+6.3f*w.h)*S(-2,57,x);
 if(safe<.0001f)return bg;
 V shear=V{w.y*7.3f-.95f*w.h,-4.5f*w.x+1.53f*w.h};
 V flow=drift71(p),lag=drift71(p+V{7.41f,-4.6f});
 V slip=flow-lag;
 F u=fbm(x*.022f-.22f*t,y*.034f+.094f*t+.61f*w.h,3);
 V off=shear+slip*1.23f+V{1.75f*u,.74f*u};
 Paint core=coat(uv),drip=coat(uv-off*1.98f),rim=coat(uv+off*1.37f);
 F m=sat(core.a),a=sat(drip.a),b=sat(rim.a);
 if(m+a+b<.001f)return bg;
 F dx=coat(uv+V{1.23f,.1f}).a-coat(uv-V{1.23f,.1f}).a;
 F dy=coat(uv+V{.14f,1.43f}).a-coat(uv-V{.14f,1.43f}).a;
 F edge=sat(hypotf(dx,dy)+3.8f*m*(1-m)+.47f*abs(m-a));
 F contact=dy*.74f-dx*.27f;
 F tilt=l.normal.y+.31f*l.normal.x;
 F roll=G((tilt+.025f-.071f*contact+.009f*u)/.019f);
 F sep=G((tilt-.057f+.08f*contact)/.021f);
 F free=(1-m)*(.65f+.27f*u);
 F stain=safe*free*(a*.24f+b*.115f);
 C lake=mix(bg,script?(seal?C{195,71,37}:C{38,85,89}):C{36,139,146},stain);
 if(m<.002f)return lake;
 Paint dye=core*.84f+drip*.11f+rim*.05f;
 C c=C{dye.r,dye.g,dye.b}*(1/max(.01f,dye.a));
 F gold=S(12,64,c.r-c.b),tower=script?0:G((x-177)/46)*G((y-355)/81);
 F pigment=sat(m*1.18f);
 if(script){
   F bright=S(98,202,c.g);
   if(seal)c=mix({191,54,26},{250,229,177},bright);
   else c=C{9,30,41}+c*.34f+C{6,10,12}*u;
   pigment=sat(.96f*m+.14f*a+.05f*b);
 }else{
   F blue=S(-11,34,c.b-c.g);
   C mineral=mix(C{17,126,110},C{12,68,118},blue)+C{.87f,.71f,.64f}*(c.g-91);
   c=mix(c,mineral,.66f*(1-gold)*(1-.91f*tower));
   c=mix(c,mix({116,72,12},{247,197,88},sat(c.g/176)),gold*.83f);
   pigment=sat(m*(1.39f+.32f*tower))*(1-.56f*S(425,513,y));
 }
 F tau=2.7f+.7f*tower-.47f*edge+.16f*u-.11f*roll;
 F opacity=(1-expf(-tau*pigment))*safe;
 F gap=sat(.42f*l.skim+.43f*l.window+.31f*roll+.15f*edge*sep);
 opacity*=1-(.14f+.19f*edge)*gap;
 c=c+C{1,.95f,.84f}*(7*u+52*l.normal.x+83*l.normal.y+4*w.h);
 c=c+C{48,33,15}*(gold*(.29f+.98f*roll+.47f*sep)*(script?.17f:1.f));
 C col=mix(lake,c,opacity);
 F oil=G((l.normal.y-.046f+.23f*l.normal.x-.014f*contact)/.014f)*G((l.normal.x+.021f)/.049f);
 F spec=(.215f*roll+.099f*sep+.12f*l.glint+.093f*l.window+.25f*oil)*(.72f+.56f*edge);
 col=mix(col,l.tint,sat(spec*opacity));
 return col+C{85,78,59}*(edge*safe*((.44f*roll+.34f*l.glint)*sat(contact+.57f)-.25f*sep));
}
