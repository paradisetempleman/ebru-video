// Thin layers shear past the loaded centre. The outer lanes diverge and
// fold back at the waterline. No registration against a bounding rectangle.
    F m=g.load*surface;
    F current=1-expf(-contact*2.18f);
    F crest=S(.77f,.978f,r),lane=sat((r-.77f)/.23f);
    F e=crest*current,tau=contact;
    F taper=1-expf(-contact*1.48f);
    F side=G((dy+.062f)/.292f)*S(.52f,1.f,dx);
    F spur=G((dy-.263f)/.113f)*S(.37f,.86f,dx);
    F left=G((dy+.212f)/.285f)*S(-.4f,-.94f,dx);
    F foot=G((dx+.42f)/.32f)*S(.41f,.89f,dy);
    F leaf=G((dx-.36f)/.31f)*S(-.42f,-.94f,dy);
    F split=.46f+.54f*cosf(14.2f*lane+2.1f*g.eddy+.43f*tau+dy*1.4f);
    F stripe=G((lane-.68f+.067f*g.eddy)/.119f)+.81f*G((lane-.939f-.036f*g.drift)/.052f);
    F tangent=1.36f*sinf(2.7f*lane+3.12f*b+.97f*tau)+1.21f*g.eddy;
    F pull=((side*31.5f+spur*14-18.f*left)*(.62f+.38f*lane)+5*foot-6*leaf)*taper;
    F scatter=1.54f+1.25f*sin(5.16f*b+.64f*contact)+1.18f*g.drift;
    V turn{dx*scatter+dy*tangent,dy*scatter-dx*tangent};
    V freeFlow{pull+3*dx+2.6f*split*dx,3.16f*dy+foot*8.f-left*6.f-3*leaf};
    V fluid=redCurrent(center+p+freeFlow)-redCurrent(center);
    F diffusion=.35f+.65f*current;
    F dye=crest*diffusion*(.28f+.27f*stripe);
    // Route material along streamlines. Only thin fractions go beyond the
    // edge, with one tapered branch streaming off each active cusp.
    F xrun=pull*(.84f+.24f*split);
    F yrun=freeFlow.y+xrun*(.12f+.22f*sinf(3.44f*lane+dy*2.46f+.68f*tau));
    F thread=1-.54f*sat((side+spur+.46f*left)*1.12f)*taper;
    V strand=p+V{xrun+4*dx+1.55f*split,yrun}*current+fluid*(1.42f*current)+turn*current;
    V branch=p+V{xrun*.82f,yrun*.73f-.305f*xrun}*current+fluid*current;
    // The flow at a trailing tip is nearly parallel, narrowing the strand.
    F q=1-thread;
    F along=.074f*(strand.x-32*dx);
    F trail=5.8f*sinf(along+1.86f*lane+1.3f*dy+tau*.81f)-6.3f*along;
    strand.y+=(trail+8.f*dy-strand.y)*(q*.93f);
    branch.y+=(trail+11.f*dy-4.f-branch.y)*(q*.76f);
    if(dye>.00001f){
      F pool=m*dye*(.33f+.72f*stripe);
      deposit(top,strand,{pool*.66f,pool*.32f,pool*.061f,0});
      deposit(top,branch,{pool*.34f,pool*.22f,pool*.036f,0});
      dye=pool/m;
    }
    F hook=.7f+.36f*sin(2.19f*lane+1.72f*b);
    V body=p+(turn*.75f+V{.115f*pull*hook,.188f*yrun}+fluid*.87f)*e;
    // Stretched jets from the trailing perimeter. These preserve neighbouring
    // pigment lanes along a common streamline while the leading edge narrows.
    F bank=G((r-.941f)/.061f)*taper;
    if(bank>.001f){
      F a1=G((dy+.37f)/.36f)*S(.47f,1.03f,dx);
      F a2=G((dy-.24f)/.39f)*S(-.34f,-.99f,dx);
      F a3=G((dx-.14f)/.49f)*S(.43f,1.f,dy);
      F w1=sin((lane-.5f)*12.8f+1.29f*b+g.eddy);
      F ext=bank*(.76f+.24f*w1);
      V move{(38*a1-21*a2+21*a3)*ext,(-13*a1+13*a2+7*a3)*ext};
      V jet=body+move+(redCurrent(center+body+move)-redCurrent(center+body))*(3.8f*ext);
      jet.y+=move.x*(.27f*sinf(.105f*body.x+move.x*.096f+.81f*tau+2.21f*lane)+.19f*g.eddy);
      F share=(.07f+.21f*a1+.24f*a2+.20f*a3)*bank;
      F z=m*share;
      deposit(top,jet,{z,z*.41f,z*.067f,0});
      dye+=share;
    }
    F grainEdge=noise(1.37f*body.x+18,1.42f*body.y+41);
    F cut=S(.68f,.995f,r);
    body=body+V{grainEdge,noise(.77f*body.y,.83f*body.x)}*(1.54f*cut*roll);
    // Split an outer fraction into laminae of unequal thickness. Their
    // lateral shear is evaluated in the moving material frame.
    F fold=S(.55f,.968f,r)*taper;
    F u=r+.071f*g.eddy+.057f*g.drift+.008f*grainEdge;
    F fold1=.5f+.5f*sinf(67*u+1.64f*g.eddy-.42f*tau);
    F fold2=.5f+.5f*sinf(122*u+4*g.drift+.19f*tau);
    F splitFlow=fold*(.26f*fold1+.18f*fold2);
    F load=m*max(.001f,1-dye);
    if(splitFlow>0){
      V echo=body+(freeFlow*.18f+turn*.64f+V{dx,dy}*(1.42f*fold2)+fluid*1.67f)*current;
      F qm=splitFlow*load;
      deposit(top,echo,{qm,qm*.17f,qm*.057f,0});
      load-=qm;
    }
    tone=sat(tone+fold*(.82f*fold1-.48f)+.15f*roll*grainEdge);
    F topSilk=fold*G((fold2-.96f)/.058f);
    // The compressed high-density shore is darker and warmer than
    // the thinning wake. Coherent interleaved mineral threads carry the pull.
    F rollLine=.158f*g.dest.y+.083f*g.dest.x+.64f*g.eddy+.49f*g.drift+1.12f*b;
    F threadLight=G((sinf(rollLine*2.36f+1.78f*g.eddy)-.978f)/.166f);
    F silt=.5f+.5f*cosf(3.37f*rollLine+1.21f*g.eddy);
    tone=sat(tone+.19f*(silt-.46f));
    V opposite=pressureAt(body);
    body=body+opposite;
    tone=sat(tone-.11f*opposite.norm());
    deposit(top,body,{load,load*tone,load*(g.silk*(.092f+.33f*free+.45f*crest)+.43f*topSilk+threadLight*(.075f+.32f*free)),0});
  }
