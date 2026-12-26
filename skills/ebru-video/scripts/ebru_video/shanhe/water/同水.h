// Material coordinates are attached to the lake, not to camera pixels.
struct Parcel{F h,x,y,c;V drift,shear;};
static Parcel* field82;
extern "C" void current82(Parcel* s){field82=s;}
inline Parcel parcel(V p){
 F u=clamp((p.x+170)*.4f,0.f,574.999f),v=clamp((p.y+60)*.4f,0.f,350.999f);
 int i=u,j=v;u-=i;v-=j;
 F* f=(F*)(field82+576*j+i);Parcel a;
 for(int k=0;k<8;k++)((F*)&a)[k]=lerp(lerp(f[k],f[8+k],u),lerp(f[4608+k],f[4616+k],u),v);
 // Use the band-limited orbit, not the noisy near-surface transport as a whole.
 #ifdef DISTANT
 a.drift={a.drift.x*.23f,a.drift.y*.106f};a.shear={a.shear.x*.19f,a.shear.y*.083f};
 #endif
 return a;
}
inline F gray82(C a){return .24f*a.r+.66f*a.g+.10f*a.b;}
inline V limit82(V q,F k){return q*(k/sqrtf(k*k+q.x*q.x+q.y*q.y));}
static thread_local F flash82=0;
