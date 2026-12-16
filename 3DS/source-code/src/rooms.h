#pragma once
// the two extra rooms are computed from the original wall: its stains and lighting survive, the surface changes
static inline int rhash(int a,int b){unsigned h=a*374761393u+b*668265263u;h=(h^(h>>13))*1274126177u;return (h>>16)&255;}
static inline void roomPix(int kind,int x,int y,int ppu,int&r,int&g,int&b){ // x,y in pixels, 0..255 colours in and out
	int l=(r*77+g*150+b*29)>>8,red=r-((g+b)>>1);if(red<0)red=0;int noise=(rhash(x,y)&15)-7;
	if(kind==1){ // hospital tiles
		int T=ppu*21/100,tx=x/T,ty=y/T,ix=x%T,iy=y%T;int v=150+(rhash(tx,ty)>>3)+noise/2;bool gr=ix==0||iy==0||(ppu>100&&(ix==1||iy==1));if(gr)v=92;else if(ix==(ppu>100?2:1)||iy==(ppu>100?2:1))v+=20;
		int k=96+l*5/2;if(k>256)k=256;v=v*k>>8;r=v-4;g=v+2;b=v;r+=red/2;g-=red*2/3;b-=red*2/3;}
	else if(kind==2){ // bricks
		int H=ppu*11/100,W=ppu*28/100,row=y/H,xx=x+(row&1?W/2:0),bx=xx/W,ix=xx%W,iy=y%H;int m=ppu>100?2:1,h=rhash(bx,row);int k=110+l*5/2;if(k>270)k=270;
		if(ix<m||iy<m){r=96;g=90;b=84;}else{r=128+(h>>2)+noise;g=60+(h>>4)+noise/2;b=44+(h>>5)+noise/2;if(iy==m){r+=16;g+=10;b+=8;}}
		r=r*k>>8;g=g*k>>8;b=b*k>>8;}
	if(r<0)r=0;if(g<0)g=0;if(b<0)b=0;if(r>255)r=255;if(g>255)g=255;if(b>255)b=255;
}
