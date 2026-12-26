inline F poleAge(F t){
 F u=t-34.15f;
 return u<-.59f?u+ceilf((-.59f-u)/2.82f)*2.82f:u;
}
inline F poleWet(F t){F a=poleAge(t);return S(-.062f,.052f,a)*S(1.258f,1.112f,a);}
inline V poleAt(F t){
 F a=poleAge(t);if(a>2.22f){F r=S(2.22f,3.16f,a),relax=S(3.14f,4.71f,a);return {43+10*r-6*relax,20.4f+9*r-1.93f*relax};}
 F drive=S(.014f,1.186f,a),lift=S(1.103f,1.89f,a);
 F reach=S(-.56f,-.025f,a)+S(1.72f,2.22f,a);
 if(a>2.22f)reach=2;
 F load=S(.023f,.953f,a);
 F relax=S(1.71f,2.215f,a);
 return {43+18*reach-51*drive+15*lift+8.5f*G((a-1.66f)/.243f)*S(1.29f,1.64f,a)-3.1f*G((a-.76f)/.24f),20.4f+3.9f*reach+29*load-31.3f*lift+4.95f*S(33.72f,34.08f,t)*S(.39f,1.09f,a)*S(1.61f,1.23f,a)-5.5f*relax};
}
