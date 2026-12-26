inline C alpha(B*img,F x,F y,int w,int h,F &a){
 if(x<0||x>=w-1||y<0||y>=h-1){a=0;return ivory;}
 int i=x,j=y;F u=x-i,v=y-j;B*p=img+4*(w*j+i);B*q=p+4*w;
 a=((1-v)*((1-u)*p[3]+u*p[7])+v*((1-u)*q[3]+u*q[7]))/255;
 return mix(mix(rgb(p),rgb(p+4),u),mix(rgb(q),rgb(q+4),u),v);
}
