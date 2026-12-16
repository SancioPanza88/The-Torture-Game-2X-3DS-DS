import os
A='/home/claude/port/assets/'; order=[('UI','ui'),('LOGO','logo'),('TOOLS','tools'),('BRUSH','brush'),('ART','art'),('ART2','art2'),('ROOM','room'),('SKIN0','body_skin'),('MUSCLE0','body_muscle'),('BONE0','body_bone'),('SOUND','sound')]
o=open('/home/claude/port/romfs/data.bin','wb'); rows=[]
for n,f in order: b=open(A+f+'.bin','rb').read(); rows.append((n,o.tell(),len(b))); o.write(b)
open('/home/claude/port/src/gen/pack.inc','w').write('struct PackE{int id;u32 off,size;};\nstatic const PackE PACK[]={'+','.join('{%s,%d,%d}'%('TX_'+n if n!='SOUND' else '-1',a,s) for n,a,s in rows)+'};\n#define NPACK %d\n#define PACK_TOTAL %d\n'%(len(rows),sum(r[2] for r in rows)))
