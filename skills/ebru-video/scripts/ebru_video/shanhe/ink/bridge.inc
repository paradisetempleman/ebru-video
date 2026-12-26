 // The last centimetres adhere to the point. Reconstruct the material of
 // the wet edge along the actual, already travelled arc up to this instant.
 if(t>2.655f&&t<15.12f&&cam.pin.contact>.08f){
  V d=world-cam.pin.pos;
  F radius=d.norm();
  if(radius<42){
   int k=int(t*144+.5f);
   V last=cam.pin.pos;
   F best=99,along=0,across=0,travel=0;
   for(int j=k-1;j>=k-32 && travel<40;j--){
    if(path[j].contact<.08f)break;
    V seg=path[j].pos-last;
    F L=seg.norm();if(L<.001f)continue;
    V a=world-last;
    F f=sat((a.x*seg.x+a.y*seg.y)/(L*L));
    F gap=(a-seg*f).norm();
    if(gap<best){
     best=gap;
     along=travel+L*f;
     across=(a.y*seg.x-a.x*seg.y)/L;
    }
    travel+=L;last=path[j].pos;
   }
   F width=1.68f+.135f*along+.18f*G(along/2);
   F u=across/width;
   F cling=cam.pin.contact*S(36,12,along)*S(width+.45f,width-.49f,best);
   F coast=S(2.65,3.51,t)*S(15.12f,14.96f,t);
   F wake=G((u-.36f)/.17f)*S(1.1f,5.8f,along);
   C live=mix(C{4,58,109},C{17,134,165},.47f+.25f*u+.16f*n);
   live=mix(live,C{182,134,57},S(11.15f,12.1f,t));
   live=mix(live,C{179,37,19},S(12.11f,12.43f,t));
   auto medium=ripplebed::pigmentAt(xy);
   if(medium.opacity>.075f)live=mix(live,medium.rgb*(1/medium.opacity),.38f);
   live=mix(live,gold,.53f*G((u+.74f)/.14f)*S(.24f,1.f,along));
   live=live+white*(.29f*wake+.12f*G((u-.81f)/.12f));
   c=mix(c,live,sat(.925f*coast*cling));
  }
 }
