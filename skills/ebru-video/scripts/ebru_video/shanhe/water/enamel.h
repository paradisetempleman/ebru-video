struct Skin{F h,x,y,r;V loose,slow,strain,held;};
inline Skin sample81(V p){
 Parcel q=parcel(p);
 return {q.h,q.x,q.y,q.c,q.drift*.34f+q.shear*.53f,q.drift*.26f,q.drift*.46f+q.shear*.51f,q.drift*.43f};
}
inline V limit81(V q,F k){return limit82(q,k);}
inline F stamp81(V p){return S(900,922,p.x)*S(1036,1008,p.x)*S(562,593,p.y);}
