// A moving white ridge presses the adjoining red layer sideways; local
// current is retained between frames so separation is followed by recoil.
static Cell ridge[N][N];
static V memory[N][N],slipSpeed[N][N];
static void trackRidge(){
 copy_n(&whiteFilm[0][0],N*N,&ridge[0][0]);
 smooth(ridge,2);smooth(ridge,3);smooth(ridge,3);
 for(int y=94;y<466;y++)for(int x=94;x<466;x++){
  F dx=ridge[y][x+2].mass-ridge[y][x-2].mass;
  F dy=ridge[y+2][x].mass-ridge[y-2][x].mass;
  V anchor=V{-dx,-dy}*(1.18f/(.52f+ridge[y][x].mass));
  auto& trail=memory[y][x];auto& vel=slipSpeed[y][x];
  for(int j=0;j<6;j++){
   vel=vel+((anchor-trail)*410.f-vel*22.f)*step;
   trail=trail+vel*step;
  }
 }
}
static V pressureAt(V p){
 F x=280+p.x*scale,y=280+p.y*scale;
 if(x<95||x>464||y<95||y>464)return {};
 int i=x,j=y;F u=x-i,v=y-j;
 return (memory[j][i]*(1-u)+memory[j][i+1]*u)*(1-v)
       +(memory[j+1][i]*(1-u)+memory[j+1][i+1]*u)*v;
}
