 // Resolve the coloured fraction separately from the light reflected by
 // the ivory stock of the artwork. The latter is replaced by the actual bath.
 F warm=S(153,219,pigment.r)*S(163,66,pigment.b);
 F cool=S(16,107,pigment.b-pigment.r);
 F chroma=sat(max(warm,cool));
 F dark=S(215,63,pigment.g);
 F tower=G((x-266)/62)*G((y-542)/91);
 F strengthInk=max(tower,max(chroma*.93f,dark));
 C filtered{background.r*min(1.10f,pigment.r/247.f),
            background.g*min(1.10f,pigment.g/231.f),
            background.b*min(1.11f,pigment.b/210.f)};
 C tint=mix(filtered,pigment,.32f+.61f*strengthInk);
 F density=(1-expf(-2.43f*m));
 F coat=sat(.75f*density+.25f*sat(m*1.14f));
 F sheen=sat(warm*1.4f+.18f*cool);
 F alpha=coat*(.85f+.14f*strengthInk);
 tint=tint+C{13,12,5}*(sheen*S(52,181,pigment.g));
 return mix(background,tint,alpha*strength);
