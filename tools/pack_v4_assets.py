#!/usr/bin/env python3
"""Pack generated v4 art, compose the wider map and export matching landing anchors."""
import pack_v3_assets as prior
from PIL import Image
import numpy as np,json,hashlib
base=prior.base;R=base.ROOT;M=R/'artwork/masters';N=R/'artwork/native';S=R/'sd-card/forest'
# Original exporter above restores the source 640px forest before each v4 build.
original={name:Image.open(N/f'forest-{name}.png').convert('RGB') for name in ['day','night']}
crops=[e[0] for e in base.base.pieces(Image.open(M/'v4-owl-needs.png'),2,3)]
frames=[]
for i,c in enumerate(crops):
 h=[36,52,64][i//2];w=round(c.width*h/c.height);im=c.resize((w,h),Image.Resampling.LANCZOS)
 f=Image.new('RGBA',(112,96));f.alpha_composite(im,(56-w//2,80-h));frames.append(f)
base.export('needs',frames,112,96,b'VOW1','vow')
crops=[e[0] for e in base.base.pieces(Image.open(M/'v4-woodpecker.png'),2,2)]
scale=min(40/max(c.width for c in crops),40/max(c.height for c in crops));frames=[]
for i,c in enumerate(crops):
 im=c.resize((round(c.width*scale),round(c.height*scale)),Image.Resampling.LANCZOS)
 f=Image.new('RGBA',(64,64));f.alpha_composite(im,(32-im.width//2,32-im.height//2 if i<3 else 56-im.height));frames.append(f)
base.export('woodpecker',frames,64,64,b'VSP1','vsp')
crops=[e[0] for e in base.base.pieces(Image.open(M/'v4-landing-places.png'),2,2)]
landings=[];props=[]
for i,c in enumerate(crops):
 w=[84,92,110,76][i];im=c.resize((w,round(c.height*w/c.width)),Image.Resampling.LANCZOS)
 x=[280,770,950,1140][i];top=146-im.height
 alpha=np.array(im.getchannel('A'))>=128
 # Flat standing surface at the center, three pixels inside its top edge.
 rows=[int(np.flatnonzero(alpha[:,xx])[0]) for xx in range(w//2-3,w//2+4)]
 y=top+max(rows)+3
 landings.append({'name':['Mossy stump','Sun-warmed rock','Hollow log','Tall stump'][i],'x':x,'y':y,'left':x-w//2,'top':top,'width':w,'height':im.height})
 props.append(im)
header='''#pragma once
#include <stdlib.h>
namespace forest {
struct Landing {int x,y,left,top,width,height;};
constexpr Landing LANDINGS[]={'''+','.join('{'+','.join(str(l[k]) for k in ['x','y','left','top','width','height'])+'}' for l in landings)+'''};
inline const Landing* landingAt(int x,int y) {
 for(const auto& p:LANDINGS)if(x>=p.left-6 && x<=p.left+p.width+6 && y>=p.y-12 && y<=146)return &p;
 return nullptr;
}
}
'''
(R/'firmware/include/Landings.h').write_text(header)
(R/'artwork/landing-spots.json').write_text(json.dumps(landings,indent=2)+'\n')
for name in ['day','night']:
 im=Image.new('RGB',(1280,172));im.paste(original[name],(0,0))
 # Native-size extraction aligns the continuation's moss surface with GROUND_Y.
 extension=Image.open(M/f'v4-forest-extension-{name}.png').convert('RGB').resize((640,185),Image.Resampling.LANCZOS).crop((0,0,640,172))
 im.paste(extension,(640,0))
 for l,prop in zip(landings,props):im.paste(prop,(l['left'],l['top']),prop)
 q=im.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
 base.base.write_asset(S/f'forest-{name}.vbg',b'VBG1',1280,172,1,base.base.palette_data(q),q.tobytes())
 q.convert('RGB').save(N/f'forest-{name}.png')
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(S.iterdir()) if p.is_file() and p.name!='manifest.json' and not p.name.startswith('save-')}
(S/'manifest.json').write_text(json.dumps({'format':4,'files':manifest},indent=2)+'\n')
print('V4 packed: 1280 x 172 day/night, six needs poses, woodpecker; landings:',landings)
