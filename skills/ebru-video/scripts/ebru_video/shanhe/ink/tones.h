inline C middle(C c,F u,F v,F t){
 F a=S(4.16f,8.42f,t);
 if(a<=0)return c;
 F Y=c.r*.245f+c.g*.644f+c.b*.111f;
 F fade=S(5.31f,14.6f,t)*.47f+.53f*S(14.6f,30.f,t);
 F cold=S(4,29,c.g-c.r)*S(79,161,Y)*S(48,12,c.b-c.g);
 F warm=S(9,54,c.r-c.b);
 F ink=S(134,42,Y)*(1-warm);
 F azure=S(9,37,c.b-c.g)*S(13,53,c.b-c.r);
 F teal=S(54,91,c.g-c.r)*S(14,-11,c.b-c.g)*S(179,113,Y);
 F shine=G((u-.46f-.29f*sinf(t*.286f))/(.22f+.09f*v))*(1-.49f*v);
 F roll=G((u-.31f)/.42f)*S(.81f,.08f,v);
 F gold=.25f+.48f*shine+.24f*roll;
 F low=sat(.68f*sq((u-.5f)*1.92f)+.47f*sq((v-.45f)*1.9f));
 F luma=Y*1.089f-10-19*fade-22*low;
 C neutral{luma-31+42*gold+6*fade,luma-4+11*gold,luma+17-24*gold};
 C tint=neutral+(c-C{Y,Y,Y})*.24f;
 C z=mix(c,tint,cold*.89f);
 z=mix(z,C{c.r*.72f,c.g*.78f,c.b*.985f+6},azure*.89f);
 z=mix(z,C{c.r*.81f,c.g*.85f,c.b*.96f},teal*.81f);
 z=mix(z,C{c.r*.79f,c.g*.77f,c.b*.85f},.54f*ink);
 z=mix(z,C{min(255.f,c.r*1.132f+8),min(246.f,c.g*.979f+3),c.b*.88f},warm*.67f);
 return mix(c,z,a);
}
