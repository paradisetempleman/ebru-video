// Sample the transported layer when computing optical density. The velocity
// solver uses the previous wet step, so restored detail cannot swim across its shadow.
inline V advectedPosition(int i,int j,F t){
 V raw{F(i*2-80),F(j*2-60)};
 F factor=S(2.55f,5.05f,t)*S(767,636,raw.x);
 if(factor<=0)return raw;
 Key pin=path[clamp(int(t*144),0,4319)];
 F hold=1-pin.contact*G((raw-pin.pos).norm()/18);
 V move=displacement[j][i]*(factor*hold);
 return raw+move+localOffset(raw+move,t)*(.42f*factor);
}
