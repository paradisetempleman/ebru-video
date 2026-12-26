 // Reconstruct neighbouring wet texels together to avoid a grainy first stroke.
 if(t<19.64f){
   F k=.236f*S(19.64f,18.91f,t);
   static Wet blurInk[265][1050];
   auto filter=[&](Wet l,Wet a,Wet r){
    return Wet{a.mass+k*(l.mass+r.mass-2*a.mass),a.fresh+k*(l.fresh+r.fresh-2*a.fresh),
     a.trace+k*(l.trace+r.trace-2*a.trace),a.grain+k*(l.grain+r.grain-2*a.grain)};
   };
   for(int n=0;n<2;n++){
    for(int j=56;j<263;j++)for(int i=556;i<1046;i++)blurInk[j][i]=filter(bed[j][i-1],bed[j][i],bed[j][i+1]);
    for(int j=57;j<262;j++)for(int i=556;i<1046;i++)bed[j][i]=filter(blurInk[j-1][i],blurInk[j][i],blurInk[j+1][i]);
   }
 }

 // In the seal close-up the dry-brush gaps are several pixels wide.
 // Integrate fine deposition samples to suppress lattice lines at this scale.
 if(t>25.88f){
  F strength=.203f*S(25.88f,27.26f,t);
  static Wet filtered[590][799];
  auto convolve=[&](Wet l,Wet m,Wet r){
   F k=strength;
   return Wet{m.mass+k*(l.mass+r.mass-2*m.mass),m.fresh+k*(l.fresh+r.fresh-2*m.fresh),
       m.trace+k*(l.trace+r.trace-2*m.trace),m.grain+k*(l.grain+r.grain-2*m.grain)};
  };
  for(int j=941;j<1510;j++)for(int i=161;i<952;i++)
   filtered[j-941][i-161]=convolve(bed[j][i-1],bed[j][i],bed[j][i+1]);
  for(int j=942;j<1509;j++)for(int i=161;i<952;i++)
   bed[j][i]=convolve(filtered[j-942][i-161],filtered[j-941][i-161],filtered[j-940][i-161]);
 }
