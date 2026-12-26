// A round pool with a nonuniform perimeter. Only the white paths are sampled
// from the carved design. Coordinates outside those paths are all wet pigment.
static void seed(){
 constexpr int nr=250,nt=1350;
 for(int j=0;j<nr;j++)for(int i=0;i<nt;i++){
   int id=j*nt+i;
   F u=(i+inkRandom(id,31))/nt;
   F r=sqrtf((j+inkRandom(id,112))/nr),th=(u-.5f)*2*pi;
   F X=cosf(th),Y=sinf(th);
   F turn=.48f*sinf(3*th+3*r)+.34f*cosf(5*th-.56f)+.18f*sinf(9*th+4*r);
   F veil=.32f+.23f*cosf(th*2+2*r)+.28f*sinf(4*th+3*r)+.15f*sinf(th*7-r);
   F local=.58f*noise(X*13+23,Y*13+17)+.36f*noise(21*X-4,21*Y+1)+.15f*noise(52*X,52*Y);
   F bank=1+.046f*turn+.095f*local+.035f*sinf(2*th-.7f);
   F radius=33.92f*r*bank;
   V z{1.04f*X*radius,Y*radius*.969f};

   F m=.84f+.16f*S(.63f,.89f,r);
   F s=r+.053f*turn+.026f*sinf(th*7+r*4);
   F silk=.72f*G((s-.39f)/.041f)+.61f*G((s-.66f)/.016f)+.86f*G((s-.78f)/.029f)
         +.41f*G((s-.905f)/.012f)+.38f*G((s-.24f)/.021f);
   F arrival=27.077f+.245f*(1-r)+.064f*veil+.043f*inkRandom(id,35);
   F rim=S(.76f,.985f,r);
   F mass=m*.144f*bank*bank*(1+.27f*rim);
   red.push_back({z,r,th,mass,arrival,silk,turn,veil});
 }
}
