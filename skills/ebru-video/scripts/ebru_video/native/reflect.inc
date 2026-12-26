   // Perspective compresses the far ripples. The reflected sky, sun glints
   // and refracted colour all use the same slope at the same point in time.
   F far=ss(720,0,y);
   F steep=ss(1.4f,3.36f,t);
   F dd=1+(1-steep)*.00054f*(y-360);
   F U=640+(u-640)/(dd*.65f+.35f),V0=232+(v-232)/dd;
   Normal N=facet(U,V0*(1.21f+.21f*far));
   F wind=ss(6.9,2.07,t)*.52f+.30f;
   F hx=wind*N.sx,hy=wind*N.sy;
   Normal detail=facet(U*2.73f+22+12*hx,V0*3.14f+67+19*hy);
   F sx=hx+.145f*detail.sx,sy=hy+.135f*detail.sy;
   F rwave=r+3.5f*N.h+12*hx;
   F arc=rwave-344-164*(t-1.82f);
   F pulse=(.89f*gauss(arc/24)-.66f*gauss((arc+35)/21)+.43f*gauss((arc+69)/23))*perturb;
   F norm=1/(r+.05f);
   sx+=pulse*.069f*dx*norm;
   sy+=pulse*.105f*dy*1.56f*norm;
   F wx=1.97f*hx+.051f*pulse,wy=1.56f*hy+.064f*pulse;
   F vx=(640-x)*.00042f,vy=.81f-.31f*steep;
   F vz=max(.103f,.455f+.30f*steep+(y-330)*.00058f);
   F inv=1/sqrtf(vx*vx+vy*vy+vz*vz);
   vx*=inv;vy*=inv;vz*=inv;
   F nz=1/sqrtf(1+sx*sx+sy*sy);
   F incidence=sat(nz*(vz-vx*sx-vy*sy));
   F rx=-2*incidence*sx*nz-vx,ry=-2*incidence*sy*nz-vy,rz=2*incidence*nz-vz;
   F cosine=sqrtf(1.f-sq(.75019f)*(1-incidence*incidence));
   F sr=(incidence-1.333f*cosine)/(incidence+1.333f*cosine);
   F pr=(cosine-1.333f*incidence)/(cosine+1.333f*incidence);
   F fres=.5f*(sr*sr+pr*pr);
   F skyband=ss(-.19f,.19f,rz);
   F hazy=gauss((rz-.12f)/.30f);
   RGB env=mix(RGB{10,38,47},mix(RGB{239,238,215},RGB{112,177,205},ss(.14f,.69f,rz)),skyband);
   F cloud=noise(rx*3+2,rz*5-.08f*t);
   env=env+RGB{19,21,25}*(cloud*skyband);
   // Distant long soft source and a much narrower specular sun.
   F specX=(rx+.109f),specY=(rz-.407f-.22f*steep);
   F highlight=gauss(specX/.235f)*gauss(specY/.115f);
   F disc=gauss(specX/.042f)*gauss(specY/.034f);
   F reflection=ss(.72f,.085f,rz+.12f*cloud)*ss(-.15f,.04f,rz)*gauss((rx+.05f)/.48f);
   F gloss=ss(6.81,3.4,t)*(.18f+.81f*far)*gauss((x-423)/268);
   F clear=ss(2.55,7.5,t);
   F eta=.75019f;
   F bend=(sqrtf(1-eta*eta*(1-incidence*incidence))-eta*incidence)*nz;
   F path=(151+2.8f*N.h)/(eta*vz+bend);
   F tx=U+(sx*bend-vx*eta)*path,ty=V0+(sy*bend-vy*eta)*path;
   // There is no visible tiled floor in the deep shot. Diffuse transmission
   // samples an oblique illumination gradient at the refracted location.
   F beam=gauss((tx-449-.29f*ty)/373)*gauss((ty-168)/604);
   F ca=ss(7.62f,3.85f,t)*(.45f*beam+.08f*noise(tx*.0036f,ty*.0031f)-.24f);
   F depth=sat(.32f+.38f*y/720+.038f*N.h+.13f*hx);
   RGB deep=mix(RGB{1,147,164},RGB{2,45,78},depth);
   RGB jade=mix(RGB{35,161,170},RGB{144,198,182},clear);
   RGB transmitted=mix(deep,jade,.19f+.50f*clear);
   transmitted=transmitted+RGB{21,45,42}*((.47f+.27f*ss(632,338,r))*ca+.32f*sy+.16f*sx);
   // Through-water parallax. A shallow cool wedge below the bright window
   // turns with the refracted ray and falls off with optical path length.
   F a=tx-.31f*ty-301.f;
   F bed=gauss(a/244.f)*gauss((ty-140)/486.f);
   F k=.66f+.24f*noise(.0031f*tx+.0017f*ty,.0028f*ty-.0018f*tx+.065f*t);
   F caustic=bed*expf(-path*.0026f)*(.62f+k*.54f);
   F deepSide=gauss((tx+.29f*ty-1097)/388);
   F active=ss(7.67f,3.49f,t);
   transmitted=transmitted+RGB{36,82,66}*(active*caustic)+RGB{8,28,14}*(active*(-.65f*deepSide));
   // Evaluate illumination through a second depth. The two refracted
   // coordinates separate most when the viewing angle is shallow.
   F ex=U+2.14f*(tx-U),ey=V0+2.14f*(ty-V0);
   F pane=gauss((ex-.196f*ey-316)/231)*gauss((ey-55)/465);
   F fall=expf(-path*.0046f);
   F softKey=.72f+.12f*noise(.0031f*ex+.0014f*ey,.0021f*ey-.001f*ex);
   transmitted=transmitted+RGB{42,77,61}*(active*(1.27f*fall*pane*softKey-.134f*depth));
   if(active>.001f){
     F near=flux::light(tx,ty,path*.85f);
     F deepFlux=flux::at(ex,ey,2)-1;
     F focused=active*(.31f*near+.24f*tanhf(1.83f*deepFlux))*(.42f+.61f*bed);
     transmitted=transmitted+RGB{13,28,26}*focused;
   }
   // Path length selectively attenuates returning light. At grazing
   // incidence the deep colour recedes beneath sky reflected by the facet.
   F lensDepth=active*sat((path-143)/95);
   transmitted=mix(transmitted,RGB{3,61,89},.19f*lensDepth);
   transmitted=transmitted+RGB{27,39,32}*(active*fall*pane*(.53f+.69f*sy));
   // Integrate along the actual sight line rather than projecting a
   // second sharp copy of the illumination onto the moving surface.
   if(active>.001f){
    F chord=0;
    for(int j=0;j<3;j++){
     F k=.55f+.51f*j;
     F xs=U+k*(tx-U), ys=V0+k*(ty-V0);
     F weight=gauss((xs-.294f*ys-394)/314)*gauss((ys-141)/538);
     chord+=weight*(.61f+.39f*flux::at(xs,ys,j))*expf(-path*k*.0028f);
    }
    transmitted=transmitted+RGB{13,31,20}*(active*(chord*.47f-.169f));
   }
   if(t<3.52f && r<855.f){
    F ax=(sx*bend-vx*eta)/(eta*vz+bend);
    F ay=(sy*bend-vy*eta)/(eta*vz+bend);
    F depth=crossing::depth((U-610)*.83f,(V0-251)*.86f,ax,ay);
    F optic=(1-expf(-2.81f*depth))*ss(3.52f,2.24f,t)*ss(855,674,r);
    F energy=flux::at(tx,ty,2);
    RGB dye=mix(RGB{4,33,71},RGB{7,109,155},sat(energy*.64f-.13f+sy));
    transmitted=mix(transmitted,dye,.73f*optic);
   }
   F contact=gauss((r-342+7*N.h)/66)*perturb;
   transmitted=mix(transmitted,RGB{5,57,86},(.36f+.26f*ss(2.22f,3.5f,t))*gauss((dx+42*hx)/327)*gauss((dy-29*hy)/201)*ss(5,2.1f,t));
   RGB c=mix(transmitted,env,sat(.008f+.81f*fres+.105f*sqrtf(fres)+.052f*reflection));
   c=c+RGB{214,237,230}*(.061f*reflection+.013f*hazy+.029f*pulse+.012f*contact);
   c=c+RGB{255,240,201}*(gloss*(.18f*highlight+1.64f*disc+.29f*gauss(specX/.096f)*gauss(specY/.073f)));
   c=c+RGB{91,144,148}*(.035f*contact*gauss((sy-.14f)/.022f));
   // A shallow moving band of subsurface light follows the refraction.
   F axis=gauss((r-308-165*(t-1.74f)+6*N.h)/51);
   c=c+RGB{76,121,110}*(.124f*axis*perturb*(.52f+pulse));
   F air=ss(18,-635,y);
   c=mix(c,RGB{175,206,202}+RGB{62,37,13}*gauss((x-458)/260),air*.87f);
