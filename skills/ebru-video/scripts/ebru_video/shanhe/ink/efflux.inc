   F drain=S(17.56f,18.54f,t);
   F edge=crest+drain*(.93f+.081f*f+.11f*sinf(5*w+age));
   F breakup=S(.04f,-.06f,edge);
   c=mix(c,plume,sat(S(.09f,.31f,age)*max(rip,S(.31,.8,age))*breakup*(1-hole)));
