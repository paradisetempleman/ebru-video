inline C layer(C bg,V p,F t,F light,Wave w,Wake wake,F air){
 V lake=p;
 F aligned=S(689,530,p.x)*S(528,412,p.y);
 V u=p;
 F lineWind=noise(p.x*.027f+.2f*t,.054f*p.y-.13f*t);
 // Protect the blue and gold ridge while letting the outermost paint escape.
 F relief=S(27,129,p.y)*S(525,412,p.y);
 F bank=p.x+4.1f*lineWind+8*noise(p.x*.023f+.011f*t,p.y*.039f);
 F keep=relief*S(-22,36,bank);
 F left=(1-S(26,204,p.x))*(1-.986f*keep);
 F shoulder=S(-158,14,p.x)*S(204,49,p.x);
 F wash=fbm(p.x*.0082f+.35f*lineWind+.031f*t,p.y*.0113f+.038f*t,4);
 F turn=fbm(p.x*.018f+.11f*t+wash*.34f,p.y*.023f-.1f*t,3);
 F wave=2.4f*noise(.014f*p.x+.17f*t,p.y*.044f-.46f*t)+1.37f*lineWind;
 F script=S(629,771,p.x);
 // Wave quadrature advects material. Fine ripples change illumination, not the mass of a whole character.
 F seal=S(85,47,max(abs(p.x-964),abs(p.y-645)));
 F reach=S(545,421,p.y)+script;
 F wavefilm=sat(reach);
 F softness=1-.81f*seal-.17f*G((p.x-177)/56)*G((p.y-362)/72);
 V drift=drift71(p);
 V past=drift71(p+V{4.53f,2.58f});
 V follow=(drift*.99f+past*.57f)*softness;
 F nx=.66f*w.x,ny=.83f*w.y;
 V refract{nx*2.24f+ny*.81f,ny*2.39f-.56f*nx};
 u=u+(follow+refract*softness)*air;
 u.x+=air*softness*(.21f*wave+.52f*turn);
 u.y+=air*softness*(.45f*lineWind+.55f*wash);
 // Stream the exposed left margin with the current; no vertical edge survives.
 F d=G((p.y-667)/111);
 F pull=.86f*left*air*(1-.33f*d);
 u.x+=pull*(32+49*wash+21*turn+11*lineWind);
 u.y+=pull*(14*turn+6.2f*wash+4*lineWind);
 // Long, correlated displacement follows the underlying current. Keep
 // high frequencies in the normals and let fine pigment stay coherent.
 Wave wide=slopes(lake*.51f+V{93,179});
 F bend=.42f*air*(1-.74f*wavefilm)*softness*(1-.91f*seal);
 u.x+=bend*(2.42f*wide.h+1.56f*wash+12.87f*wide.x+1.4f*noise(p.y*.013f+.16f*t,p.x*.019f-.122f*t));
 u.y+=bend*(2.02f*wide.h+1.23f*turn+9.34f*wide.y+1.63f*noise(p.x*.014f-.12f*t,p.y*.025f+.207f*t));
 // The relief is in the transparent film. Short capillary ripples move much less mass than they redirect light.
 Wave lens=ripple37(lake+V{.58f*w.h,1.37f*w.y});
 F sh=G((u.x-176)/49)*G((u.y-366)/67);
 F curl=wavefilm*(.175f-.09f*sh)*softness;
 F hp=clamp(w.h-.53f*wide.h,-1.46f,1.46f);
 u.y+=curl*(1.15f*hp+3.5f*lens.y+2.24f*w.y);
 u.x+=curl*(.66f*hp+2.1f*lens.x);
 Paint a=coat(u);
 if(t>31.12f && u.x>0 && u.x<1280){
  F k=clamp(.255f/scale86,.141f,.336f)*S(31.12f,32.96f,t);
  a=(coat(u+V{k,.29f*k})+coat(u+V{-.31f*k,k})+coat(u-V{k,.29f*k})+coat(u-V{-.31f*k,k}))* .25f;
 }
 // A little dye is transported on the opposite flank of a crest.
 if(a.a>.005f && wavefilm>.04f){
  V slip=(drift-past)*1.53f+V{1.02f*w.y,-1.15f*w.x};
  F f=wavefilm*air*(.026f+.057f*(1-sat(a.a)))*(.68f+.23f*turn);
  a=a*(1-f)+(coat(u+slip)*.65f+coat(u-slip*.62f)*.35f)*f;
 }
 F proximity=0;
 if(left>0&&air>.01f&&p.x>-211&&p.y>-25&&p.y<773){
  F v=p.y+turn*15+wash*7;
  F s=p.x+103+48*wash+13*lineWind;
  F fade=S(-197,7,s-88)*S(193,36,p.x)*S(0,117,v)*S(741,654,v);
  V src{50+.38f*(s-43)+26*turn,v};
  Paint b=coat(src),c=coat(src+V{18.f+17*turn,7*wash+3*wave});
  Paint plume=(b*.71f+c*.29f);
  F ribbon=sq(sat(.53f+.52f*sinf(.061f*v+.031f*s+turn*3)));
  F stain=fade*air*(.29f+.47f*ribbon+.1f*wash);
  a=a*(1-.63f*left*air)*lerp(S(-4,83,u.x+6*turn),S(-7,26,u.x+7*turn),keep)+plume*(stain*.49f*S(-3,42,src.x));
  proximity=fade*(1-keep);
 }
 if(p.x<177 && air>0){
  // Thin the upwind edge. Draw a small amount from the interior with the
  // surface tangent, so there is no end cap along the edge of the painting.
  F tail=air*S(72,186,p.y)*S(577,414,p.y);
  F mixout=(1-keep)*tail*S(159,57,p.x+19*wash+9*lineWind);
  V src{142+.14f*(p.x-64)+12*turn, p.y+11*wash+9*turn+13*sinf(p.x*.025f+wash+.4f*t)};
  Paint fleck=coat(src);
  a=a*(1-.98f*mixout)+fleck*(mixout*S(-46,106,p.x)*(.19f+.16f*lineWind));
 }
 if(a.a<.001f)return bg;
 // Stretch the surface deposits on the local tangent. Densest veins follow more slowly.
 Parcel parcel0=parcel(p);
 V branch=limit82(shift83(p).tail*1.93f+shift83(p).shear*1.72f+parcel0.shear*2.97f+V{1.5f*lens.x+1.08f*w.y,2.f*lens.y-.46f*w.x},2.8f);
 F carried=(.022f+.053f*(1-sat(a.a))+.041f*seal)*S(-5,59,p.x);
 Paint draw=coat(u-branch*.77f)*.55f+coat(u+branch*.44f)*.27f+coat(u-branch*1.48f)*.18f;
 a=a*(1-carried)+draw*carried;
 F inv=1.f/max(.009f,a.a);
 C pigment{a.r*inv,a.g*inv,a.b*inv};
 F warm=S(14,54,pigment.r-pigment.b);
 F cool=S(11,64,pigment.b-pigment.r);
 F thin=S(147,210,pigment.g);
 F shine=sat(.47f-w.y*3.64f+w.x*.64f);
 F wet=G((w.y+.047f-.052f*w.x)/.028f)*G((w.x+.016f)/.105f);
 F fr=G((w.y+.13f+.44f*w.x)/.031f)*G(w.x/.055f);
 F sun=G((p.x-619+.137f*p.y)/461);
 F opacity=a.a;
 if(u.x<715){
   C azur=mix(C{9,31,67},C{32,81,136},sat((pigment.g-33)/120));
   C moss=mix(C{5,37,58},C{41,120,119},sat((pigment.g-59)/100));
   C stone=mix(moss,azur,S(0,42,pigment.b-pigment.g));
   C ochre=mix(C{120,52,8},C{250,187,80},S(36,182,pigment.g));
   C local=mix(pigment,stone,.83f*cool);
   local=mix(local,ochre,.91f*warm);
   local=mix(local,C{238,240,210},.48f*thin*(1-warm));
   pigment=local+C{38,31,14}*(warm*(.32f+.48f*light));
   F raw=G((u.x-177)/52)*G((u.y-367)/76);
   opacity=lerp(sat(a.a*(1.48f+.25f*raw)),S(0.f,1.05f,a.a)*(1.f-sat(a.a))*.29f+.71f*sat(a.a*(1.48f+.25f*raw))+.29f*sat(a.a*a.a),.41f*retentive::amount)*(.99f-.124f*proximity);
   pigment=pigment+C{5,8,9}*(.36f+.55f*light);
 }else{
   F red=S(11,79,pigment.r-pigment.g);
   pigment=mix(C{7,13,20}+pigment*.41f,pigment,S(75,165,pigment.r));
   pigment=mix(pigment,C{176,42,27}+(pigment-C{167,28,21})*.84f,red*.58f);
   // Thin wash under a wet edge. Its apparent offset comes from the
   // transmitted ray and surface tilt, not a shadow behind a graphic.
   V rr{3.4f+22*w.x+2*turn,1.63f+15*w.y+1.41f*wash};
   Paint echo=coat(u-rr),mist=coat(u+rr*.45f+V{.81f,1.6f});
   F thickness=sat(a.a);
   F spread=air*(1-thickness)*(.21f*echo.a+.15f*mist.a);
   if(spread>.0001f)bg=mix(bg,(echo.r>echo.b+9?C{157,54,30}:C{18,55,58}),spread);
   opacity=sat(a.a*1.10f)*(1-air*(.023f+.027f*shine+.014f*lineWind));
 }
 // Film and unpainted water see the same window, interrupted at the meniscus.
 F washLight=G((w.y+.033f+.025f*wide.h)/.036f)*G((w.x-.021f)/.069f);
 pigment=pigment+C{5,4,2}*(turn+.65f*washLight);
 F gloss=.52f*air*(1+.28f*script)*((.174f*wet+.34f*fr+.076f*washLight)*(.38f+.69f*sun)+.029f);
 if(u.x<715 && air>.02f && opacity>.013f){
   // Use the direction of steepest density change as a small curved
   // meniscus. The gold face is warm; its occluded side has a blue return.
   auto height=[](Paint q){return q.a+.0037f*(q.r-q.b);};
   F nx=height(coat(u+V{.46f,.03f}))-height(coat(u-V{.46f,.03f}));
   F ny=height(coat(u+V{0,.48f}))-height(coat(u-V{0,.48f}));
   F lip=clamp(.85f*ny-.36f*nx,-.67f,.67f);
   F gilt=G((w.y-.13f*lip+.031f)/.024f)*G((w.x+nx*.05f)/.079f);
   F tower=G((u.x-176)/52)*G((u.y-365)/67);
   F phase=noise(.79f*u.x+.07f*u.y,.48f*u.y+.46f*turn);
   F mineral=noise(1.35f*u.x+.27f*phase,.92f*u.y+turn);
   pigment=pigment+C{13,17,18}*(mineral*cool*.49f)+C{17,10,4}*(mineral*warm*.94f);
   pigment=pigment+C{29,21,11}*(lip*air)+C{31,26,14}*(gilt*air*warm*(.64f+.36f*phase));
   pigment=pigment+C{7,6,4}*((.43f+tower)*phase*air);
   opacity=sat(opacity*(1+air*.095f*tower));
  }
 if(seal>.001f){
  F ivory=S(99,187,pigment.g);
  F lee=G((w.y+.48f*lens.y+.032f+.38f*w.x)/.036f);
  opacity*=1-.37f*seal*(.106f+.068f*(1-ivory)+.048f*washLight+.075f*lee);
  pigment=mix(pigment,C{219,183,155},ivory*seal*(.17f+.27f*lee));
  pigment=mix(pigment,C{176,47,32}+(pigment-C{171,40,29})*.93f,seal*(1-ivory)*.52f);
 }
 if(aligned>.001f){
   F ny=w.y+.47f*lens.y;
   F nx=w.x+.53f*lens.x;
   F wind=ny-.24f*nx+.006f*hp;
   F sheen=G((wind+.032f)/.021f)*G((nx-.013f)/.084f);
   F trough=G((wind-.053f)/.034f);
   F veil=S(.99f,.14f,a.a);
   F far=S(458,84,u.y);
   F sparse=sat(.11f+.32f*veil+.094f*far-.16f*sh);
   F mixin=(.052f+.21f*sparse+.28f*sheen+.025f*hp+.08f*trough)*(.8f+.33f*veil);
   opacity*=1-.43f*aligned*air*sat(mixin)*(.83f-.48f*sh);
   F stretch=S(.09f,.85f,ny*6.5f+.47f-.22f*turn);
   pigment=pigment+(C{19,17,12}*(sheen*.72f+stretch*.26f)+C{-6,-6,-4}*trough)*(aligned*air);
 }
 // Broken glancing light traverses pigment and the open water on the same normal.
 F glint=G((w.y+.47f*lens.y-.22f*w.x+.029f)/.022f)*G((w.x+.31f*lens.x-.021f)/.081f);
 F thru=.034f+.032f*washLight+.125f*glint+.027f*sat(3.47f*w.y+.5f);
 opacity*=1-.29f*air*(.18f*aligned+.94f*script)*thru;
 pigment=pigment+C{14,13,11}*(air*wavefilm*glint);
 // Carry a little of the glint reflected by the same wave through the gold medium.
 if(u.x<680 && u.y>410){
   F metallic=S(12,76,pigment.r-pigment.b)*S(53,142,pigment.g);
   F incoming=G((u.y-466.f+.12f*(u.x-590))/62)*G((u.x-513)/179);
   F shimmer=G((ny+.22f*nx+.032f)/.024f);
   pigment=pigment+C{42,25,3}*((.17f+.4f*shimmer+.53f*incoming)*metallic);
   opacity=lerp(opacity,1.f,S(.05f,.35f,opacity)*metallic*incoming*.52f);
 }
 opacity=lerp(opacity,sat(opacity*1.128f),seal);
 C mixed=mix(bg,pigment,opacity);
 F edge=opacity*(1-opacity)*4;
 return mix(mixed,C{233,229,193},sat(gloss*opacity*(.63f+.31f*edge)))+C{21,25,19}*(edge*fr*air);
}
