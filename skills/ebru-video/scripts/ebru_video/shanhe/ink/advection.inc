#include "coords.inc"
// Integrate surface current from free-surface acceleration. Use a damped
// pressure gradient and carry the previous wake even after the needle lifts.
static V current[H][W],memory[H][W];
static F opacity[H][W],tempOil[H][W];
inline void coverage(F t){
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
   V at=advectedPosition(i,j,t);F x=at.x,y=at.y;
   F value=0;
   if(x>0&&x<1280&&y>0&&y<720){
    value=sat(sampleGrid(wide,x,y)*1.74f+sampleGrid(small,x,y)*.52f);
    if(t>16.73f&&t<20.79f) value=max(value,sat(lake::read({x,y}).mass));
    if(t>18.29f&&x>650) value=max(value,sat(pick({x,y}).mass));
   }
   opacity[j][i]=value;
 }
 for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++)
   tempOil[j][i]=(opacity[j][i-2]+4*opacity[j][i-1]+6*opacity[j][i]+4*opacity[j][i+1]+opacity[j][i+2])*.0625f;
 for(int j=2;j<H-2;j++)for(int i=2;i<W-2;i++)
   oil[j][i]=sat((tempOil[j-2][i]+4*tempOil[j-1][i]+6*tempOil[j][i]+4*tempOil[j+1][i]+tempOil[j+2][i])*.089f);
}
