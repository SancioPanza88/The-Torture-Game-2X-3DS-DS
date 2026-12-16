static void render(const Spr&S,int ppu,const char*dir){
	const int AA=3,W=(int)ceilf(S.w*ppu),H=(int)ceilf(S.h*ppu);std::vector<uint8_t>o(W*H*4);auto map=[&](v3 q)->Sc{Sc s;v3 p=q;if(S.tilt)p=rx(p,S.tilt);if(S.yaw)p=ry(p,S.yaw);s.p=p;S.fn(s);return s;};
	const v3 L=nrm({-.45f,.75f,.65f}),L2=nrm({.8f,.1f,.5f}),V(0,0,1),Hv=nrm(L+V);const f E=.0012f;
	#pragma omp parallel for schedule(dynamic,2)
	for(int y=0;y<H;y++)for(int x=0;x<W;x++){v3 C;f A=0;for(int j=0;j<AA;j++)for(int i=0;i<AA;i++){v3 p((x+(i+.5f)/AA)/ppu-S.px*S.w,(H-y-(j+.5f)/AA)/ppu-S.py*S.h,.8f);f t=0;Sc h;bool hit=false;for(int k=0;k<110&&t<1.7f;k++){h=map(p-t*V);if(h.d<.0008f){hit=true;break;}t+=h.d*.85f;}if(!hit)continue;
			v3 q=p-t*V;auto D=[&](v3 a){return map(a).d;};v3 n=nrm({D(q+v3(E,0,0))-D(q-v3(E,0,0)),D(q+v3(0,E,0))-D(q-v3(0,E,0)),D(q+v3(0,0,E))-D(q-v3(0,0,E))});v3 tp=q;if(S.tilt)tp=rx(tp,S.tilt);if(S.yaw)tp=ry(tp,S.yaw);Mat m=mat(h.m,h.c,tp,n);
			if(m.bump>0){v3 e=m.bs*tp;f b0=vn(e);v3 g(vn(e+v3(.4f,0,0))-b0,vn(e+v3(0,.4f,0))-b0,vn(e+v3(0,0,.4f))-b0);n=nrm(n-(m.bump*3.2f)*g);}
			f ao=1;if(S.ao){ao=0;for(int k=1;k<=4;k++){f s=.014f*k;ao+=(s-D(q+s*n))/(1<<k)/s;}ao=cl(1-1.25f*ao);}f sh=1;for(f s=.01f;s<.5f;){f d=D(q+s*L);if(d<.0007f){sh=0;break;}sh=fminf(sh,9*d/s);s+=fmaxf(d,.008f);}sh=cl(sh);
			f nl=cl(dot(n,L)*(1-m.soft)+m.soft),n2=cl(dot(n,L2)),rim=powf(1-cl(dot(n,V)),3);f spc=powf(cl(dot(n,Hv)),m.gl)*m.sp*sh;v3 c=(.24f*ao+.95f*nl*(.25f+.75f*sh)+.16f*n2)*m.c+spc*v3(1,.97f,.9f)+(.10f*rim*ao)*v3(.8f,.85f,1.f);if(h.m==GLOW)c=m.c;
			c={powf(cl(c.x),.86f),powf(cl(c.y),.86f),powf(cl(c.z),.86f)};C=C+c;A+=1;}
		uint8_t*d=&o[(y*W+x)*4];if(A>0){C=(255.f/A)*C;f gr=(hs(x,y,5)-.5f)*9;d[0]=cl(C.x+gr,0,255);d[1]=cl(C.y+gr,0,255);d[2]=cl(C.z+gr,0,255);}d[3]=(int)(A*255/(AA*AA)+.5f);}
	std::string fn=std::string(dir)+"/"+S.name+".rgba";FILE*F=fopen(fn.c_str(),"wb");int hd[2]={W,H};fwrite(hd,4,2,F);fwrite(o.data(),1,o.size(),F);fclose(F);printf("%s %g %g %g %g\n",S.name,S.w,S.h,S.px,S.py);}
