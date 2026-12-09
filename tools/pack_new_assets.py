#!/usr/bin/env python3
"""Extract transparent generated sprites, align and encode for the ESP32.
No illustration is synthesized here. Masters and their alpha are preserved.
"""
from pathlib import Path
import json,hashlib
import numpy as np
from PIL import Image
import pack_assets as base
ROOT=base.ROOT

def export(name,frames,w,h,magic,ext):
    atlas=Image.new('RGBA',(w*4,h*((len(frames)+3)//4)))
    for i,f in enumerate(frames):
        atlas.alpha_composite(f,((i%4)*w,(i//4)*h))
        f.save(base.PREVIEW/f'{name}-{i:02}.png')
    atlas.save(base.PREVIEW/f'{name}-atlas.png')
    # Composite transparent RGB onto black solely for palette computation.
    black=Image.new('RGBA',atlas.size,(0,0,0,255));black.alpha_composite(atlas)
    q=black.convert('RGB').quantize(colors=255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    pal=Image.new('P',(1,1));pal.putpalette([0,0,0]+q.getpalette()[:765])
    packed=[]
    for i,f in enumerate(frames):
        ids=np.array(q.crop(((i%4)*w,(i//4)*h,(i%4+1)*w,(i//4+1)*h))).astype(np.uint16)+1
        ids[np.array(f.getchannel('A'))<128]=0;packed.append(ids.astype(np.uint8).tobytes())
    base.write_asset(base.OUT/f'{name}.{ext}',magic,w,h,len(frames),base.palette_data(pal),b''.join(packed))

im=Image.open(base.MASTER/'tiny.png');entries=base.pieces(im)
scale=min(36/entries[0][0].height, min(100/e[0].width for e in entries),min(70/e[0].height for e in entries))
frames=[]
for i,(crop,_,_) in enumerate(entries):
    new=crop.resize((round(crop.width*scale),round(crop.height*scale)),Image.Resampling.LANCZOS)
    f=Image.new('RGBA',(112,96));f.alpha_composite(new,(56-new.width//2,80-new.height));frames.append(f)
export('tiny',frames,112,96,b'VOW1','vow')
for name in ['sparrow','robin','bluejay','capybara','female','nest','gameprops']:
    im=Image.open(base.MASTER/f'{name}.png');crops=[entry[0] for entry in base.pieces(im,2,2)]
    maxsize=36 if name in ['sparrow','robin','bluejay'] else 56
    scale=min(maxsize/max(c.width for c in crops),maxsize/max(c.height for c in crops))
    frames=[]
    for i,crop in enumerate(crops):
        if name=='gameprops':scale=[56,24,60,46][i]/max(crop.size)
        new=crop.resize((max(1,round(crop.width*scale)),max(1,round(crop.height*scale))),Image.Resampling.LANCZOS)
        frame=Image.new('RGBA',(64,64))
        # Flight poses center vertically; ground poses share their foot baseline.
        py=32-new.height//2 if i<3 and name in ['sparrow','robin','bluejay','female'] else 56-new.height
        if name=='gameprops':py=32-new.height//2
        frame.alpha_composite(new,(32-new.width//2,py));frames.append(frame)
    export(name,frames,64,64,b'VSP1','vsp')
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(base.OUT.glob('*')) if p.is_file() and p.name!='manifest.json' and not p.name.startswith('save-')}
(base.OUT/'manifest.json').write_text(json.dumps({'format':2,'files':manifest},indent=2)+'\n')
print('Exported new tiny owlet and six visitor/family atlases.')
