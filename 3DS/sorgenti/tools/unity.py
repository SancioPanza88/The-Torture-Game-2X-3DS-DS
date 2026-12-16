# Extracts sprites (with exact offsets) + scene parameters from the user's copy of the game
import UnityPy,sys,json
from PIL import Image
D=sys.argv[1]; W='/home/claude/work/'
env=UnityPy.load(D); m={}
for o in env.objects:
    if o.type.name!='Sprite' or not o.assets_file.name.startswith('sharedassets'): continue
    d=o.read(); r=d.m_Rect; off=d.m_RD.textureRectOffset
    m[f"{o.assets_file.name}:{o.path_id}"]=dict(name=d.m_Name,w=r.width,h=r.height,ox=off.x,oy=off.y,px=d.m_Pivot.x,py=d.m_Pivot.y,ppu=d.m_PixelsToUnits,file=W+f"spr/{o.assets_file.name.split('.')[0]}_{o.path_id}_{d.m_Name}.png")
json.dump(m,open(W+'sprmeta.json','w'))
print(len(m))
