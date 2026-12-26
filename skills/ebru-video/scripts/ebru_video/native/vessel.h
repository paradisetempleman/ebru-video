// Shared public mesh pass. The film or host supplies its own surface,
// camera and optional spray callback. Local x points towards the bow.
#include "flotation.h"
#include "materials.h"
#include "mesh.h"
#include "punt.h"
template<class Surface>
static void vessel(U* dst,int width,int height,F t,Camera cam,Surface onWater){
 for(bool mirror:{true,false}){
  Punt actor(cam,t,width);
  actor.mirror=mirror;
  if(!mirror){
   actor.light=true;actor.body();actor.light=false;
   actor.cast(dst,width,height);
   onWater();
  }
  actor.body();
  actor.blend(dst,width,height,mirror?.53f:1.f);
 }
}
