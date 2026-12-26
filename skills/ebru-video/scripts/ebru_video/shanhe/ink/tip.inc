// The pressure command includes both load and lift. While the metal is wet,
// keep it in the water until the load drops below the release threshold.
inline F liftOff(F contact){
 return 26.f*S(.68f,0.f,contact);
}
inline C wetted(C c,C steel,F along,F across,F radius,Cam cam){
 F t=cam.t;
 F hold=S(.16f,.83f,cam.pin.contact);
 F coat=hold*G(along/10.7f);
 if(coat<.0002f)return steel;
 V h=cam.pin.pos;
 V n=ripplebed::sampleVector(ripplebed::slopes,h+V{2,0});
 F q=across/(radius+.09f);
 F glint=G((along-3.1f-2.8f*n.x)/1.44f)*G((q+.44f)/.49f);
 C tip=mix(steel,c,.36f*G(along/3.1f));
 return mix(steel,tip+C{191,209,198}*(.56f*glint),coat);
}
