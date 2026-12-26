// Resolve near water and floating pigment separately. Use the original colours
// for classification so brighter background water never becomes a second seal.
if(frame<765){
 F under=S(91,31,frame),emerge=S(33,120,frame);
 F onInk=S(421,457,frame);
 F lamp=S(278,316,frame)*S(453,417,frame);


 F print=S(621,683,frame);
 F redPig=S(18,92,-teal)*S(19,93,ochre);
 F clearGold=S(10,66,ochre)*S(61,144,p.g)*S(9,64,-blue);
 F goldPig=clearGold*(1-.88f*redPig*S(48,107,-teal));
 F cobalt=S(8,44,blue)*S(18,64,cb)*S(197,91,Y);
 F greenPig=S(15,39,teal)*S(8,-13,blue)*S(177,95,Y);
 F neutralInk=S(101,45,Y)*S(56,19,abs(cb))*(1-redPig)*onInk;
 F darkGuard=S(19,67,Y);
 F aqua=S(-8,25,teal)*(1-cobalt)*(1-neutralInk)*(1-redPig);

 F glaze=bell((Y-153)/88);
 F wx=i/F(W),wy=j/F(H);
 F window=S(129,215,yl)*S(125,209,Y)*(1-redPig)*(1-neutralInk)*(1-goldPig);
 F lightEdge=clamp((Y-yl)*.010f,-.22f,.33f);
 F ray=window*(.64f+.31f*S(.99f,.19f,wy)+lightEdge);
 F flame=S(28,135,-teal)*S(36,150,ochre)*(1-.38f*goldPig);
 F goldLight=S(7,52,ochre)*S(110,209,Y)*(1-.85f*redPig);
 F closeV=bell((Y-97)/112);
 F white=S(210,247,Y);
 F styleNear=.68f+.32f*emerge;
 F gain=(.11f+.21f*glaze+.085f*aqua+.13f*cobalt)*styleNear;
 gain*=1-.84f*neutralInk-.69f*redPig-.51f*goldPig;
 gain*=1-.58f*under;
 gain*=1-.62f*S(156,86,frame);
 F softEdge=clamp((Y-yl)*.094f,-6.f,7.f)*(.55f+.19f*aqua+.32f*goldPig);
 F body=4+7.f*bell((Y-118)/64)+7.8f*S(152,215,Y)-14.f*white;
 F open=body*styleNear-3.3f*closeV;
 RGB local=p+(p-RGB{Y,Y,Y})*gain;
 local=local+RGB{1,1,1}*((open+softEdge)*(1-.98f*neutralInk)*(1-.76f*redPig)*(1-.4f*goldPig)*darkGuard);
 // Keep the deep field cool and chromatic. Give the caustics an ivory to amber shoulder.
 local=local+RGB{5,8,3}*(under*(1-.79f*window)) + RGB{4,7,-1}*(1-darkGuard)*(1-neutralInk);
 local=local+RGB{-7,1,4}*(aqua*glaze)+RGB{-1,0,7}*(aqua*closeV);
 local=local+RGB{5,1,12}*(cobalt*styleNear)+RGB{1,14,-16}*(greenPig*emerge);
 local=local+RGB{45,3,-25}*(ray*(1-.42f*white));
 local=local+RGB{7,-4,-17}*goldLight;
 local=local+RGB{15,10,-25}*(goldPig*(1-.6f*lamp));
 local=local+RGB{13,2,-9}*flame;
 local=local+RGB{5,4,2}*(redPig*bell((Y-76)/59));
 local=local+RGB{3,1,0}*neutralInk;
 // Keep the reflected window warm in the writing sequence. Avoid cyan in the thin whites.
 local=local+RGB{8,1,-3}*(onInk*ray);
 // High-chroma compression retains submerged blue detail, avoiding a hard red-channel floor.
 F mn=min({local.r,local.g,local.b});
 F lowFix=sat((12.f-mn)/(max(0.f,lum(local)-mn)+15.f));
 local=mix(local,RGB{lum(local),lum(local),lum(local)},.89f*lowFix);
 F maxV=max({local.r,local.g,local.b});
 F extra=max(0.f,maxV-248.f);
 local=local+RGB{-.31f,.16f,.14f}*(extra*S(217,245,local.r));
 // As the camera rises, follow the same world-space palette on either side of the old splice.
 local=mix(local,p,.18f*S(143,69,frame)*(1-.57f*ray));
 local=local+RGB{10,-3,5}*(S(135,67,frame)*window*aqua);
 local=local+RGB{0,-4,-1}*lamp*flame;
 F takeover=S(654,723,frame);
 F tintMix=takeover;
 if(print>0){
  F key=S(22,108,-teal)*S(15,77,ochre);
  F useRed=S(630,675,frame);
  tintMix=takeover+(1-takeover)*key*useRed;
 }
 RGB merged=mix(local,z,tintMix);
 // A controlled lift through the reduction in the visible window, measured in the source negatives.
 F dip=bell((frame-730.6f)/8.95f);
 F spread=bell((frame-715.f)/21.f);
 F hit=(19.5f*dip+11.f*spread+5.f*bell((frame-727.f)/9.f)-5.1f*bell((frame-738.8f)/4.2f));
 F shade=darkGuard*(1-neutralInk)*(1-flame)*(1-goldPig)*(1-.75f*white);
 merged=merged+RGB{1.02f,1.16f,1.04f}*(hit*shade);
 // The old macro exposure dims as the first glint exits. Carry that light
 // into the left side of the pullback and let the moving sky take it over.
 F endtone=S(647,698,frame)*S(761,742,frame);

 F fill=bell((frame-731.8f)/8.4f);
 F sunset=bell((frame-731.f)/12.f)*S(.83f,.22f,wy)*S(126,204,Y);
 F glow=bell((frame-707.f)/26.f)*S(.85f,.22f,wy)*S(137,218,Y);
 F side=S(.75f,.12f,wx)*S(.91f,.24f,wy);
 F meniscus=bell((frame-733.f)/6.4f);
 F haze=bell((frame-700.f)/5.9f);
 F gleam=bell((frame-687.4f)/7.8f);
 F shift=bell((frame-723.f)/14.5f);
 F warmth=sunset*(.59f+1.29f*side)+glow*.49f;
 F darkFilm=S(161,72,Y)*neutralInk;
 F whiteFilm=S(164,219,Y)*S(-7,27,ochre);
 F lightWater=darkGuard*(1-neutralInk)*(1-redPig)*(1-goldPig)*(1-.67f*white);
 // Adjustment coefficients fitted to a water annulus in seal space, evolving
 // continuously; background glints stay free to fluctuate.
 RGB wfix=RGB{-14,-3,2}*haze+RGB{6,7,6}*gleam+RGB{-7,-1,-1}*shift
  +RGB{-14,4,6}*fill+RGB{-10,-3,-3}*bell((frame-709.f)/10.7f);
 merged=merged+wfix*(lightWater*S(-6,14,teal));
 merged=merged+RGB{46,17,-7}*(warmth*lightWater)+RGB{10,12,10}*(fill*lightWater*(.28f+.85f*side));
 F vermilion=redPig*(1-whiteFilm)*endtone;
 merged=merged+(RGB{-9,-4,-7}*bell((frame-707.f)/17.f)+RGB{-2,-16,-19}*meniscus)*vermilion;
 merged=merged+RGB{3,7,7}*(darkFilm*endtone);
 merged=merged+RGB{3,1,-3}*(whiteFilm*endtone);
 z=mix(merged,z,S(750,764,frame));
}
