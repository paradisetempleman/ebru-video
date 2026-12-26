 Cell milk=read(whiteFilm,p);
 if(milk.mass>.001f){
   F density=milk.mass;
   F stripe=milk.hot/density;
   F speed=milk.silk/density;
   F light=sat(.55f+.37f*stripe+.13f*n+.075f*grain);
   C pearl=mix(C{165,201,197},C{253,248,225},light);
   pearl=pearl+C{8,6,3}*G((stripe-.67f)/.13f);
   F redWeight=g.mass;
   F lock=sat(milk.depth/density);
   F mixRatio=density/(density+.39f*redWeight+.032f);
   F alpha=sat(1-expf(-2.19f*density*(.90f+.32f*stripe)));
   alpha=alpha*(.87f+.13f*mixRatio);
   pearl=mix(pearl,C{255,182,130},(.15f+.27f*lock)*(1-mixRatio));
   F head=read(whiteFilm,p+V{-.49f,-.37f}).mass;
   F rim=sat((density-head)*1.82f);
   pearl=pearl+C{19,20,16}*(rim-.26f);
   F b=G((density-.19f)/.176f);
   c=c*(1-.075f*b)+C{8,4,1}*(b*speed);
   F facetX=read(whiteFilm,p+V{.28f,0}).mass-read(whiteFilm,p-V{.28f,0}).mass;
   F facetY=read(whiteFilm,p+V{0,.28f}).mass-read(whiteFilm,p-V{0,.28f}).mass;
   V flow=redCurrent(q);
   F skim=G((facetX+.163f+.054f*flow.x)/.153f)*G((facetY+.24f-.071f*flow.y)/.184f);
   pearl=pearl+C{16,24,21}*(skim*(.44f+.53f*stripe));
   c=mix(c,pearl,alpha);
 }
