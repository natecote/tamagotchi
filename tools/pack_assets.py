#!/usr/bin/env python3
"""Export generated art into the small indexed, CRC-protected device format.
Only atlas extraction, frame alignment, native-size resampling and format conversion.
Requires Pillow and numpy. Run from any directory; preserves all source masters.
"""
from pathlib import Path
from collections import deque
import struct, zlib, json, hashlib
import numpy as np
from PIL import Image, ImageDraw, ImageFont
ROOT=Path(__file__).resolve().parents[1]
MASTER=ROOT/'artwork/masters'; OUT=ROOT/'sd-card/forest'; PREVIEW=ROOT/'artwork/native'
OUT.mkdir(parents=True,exist_ok=True); PREVIEW.mkdir(parents=True,exist_ok=True)
W,H=112,96
NAMES=['idle','blink','wave-low','wave-high','takeoff','fly-up','fly-level','fly-down','landing','sleep','eat','preen','happy','head-tilt','fly-rise','fly-fall']
EYES={'adult':{5:(260,219),6:(266,172),7:(248,158),14:(275,187),15:(255,130)},
      'owlet':{5:(255,226),6:(246,186),7:(240,170),14:(250,169),15:(239,121)}}

def pieces(im,columns=4,rows=4):
    """Keep connected feathers together even when a generated pose crosses a grid line."""
    a=np.array(im); mask=a[:,:,3]>=128; visited=np.zeros(mask.shape,bool); groups=[[] for _ in range(columns*rows)]
    ih,iw=mask.shape
    for y,x in zip(*np.where(mask)):
        if visited[y,x]:continue
        visited[y,x]=True; todo=[(int(y),int(x))]; pts=[]
        while todo:
            yy,xx=todo.pop();pts.append((yy,xx))
            for dy,dx in ((-1,0),(1,0),(0,-1),(0,1),(-1,-1),(-1,1),(1,-1),(1,1)):
                ny,nx=yy+dy,xx+dx
                if 0<=ny<ih and 0<=nx<iw and mask[ny,nx] and not visited[ny,nx]:
                    visited[ny,nx]=True;todo.append((ny,nx))
        if len(pts)<8:continue
        pp=np.array(pts); cy,cx=pp.mean(axis=0); col=min(columns-1,int(cx/(iw/columns)));row=min(rows-1,int(cy/(ih/rows)))
        groups[row*columns+col].append(pp)
    results=[]
    for i,g in enumerate(groups):
        assert g, f'missing cell {i}'
        pts=np.concatenate(g); ymin,xmin=pts.min(axis=0); ymax,xmax=pts.max(axis=0)+1
        # Keep the source alpha inside the object's bounds; other cells are not included.
        crop=im.crop((int(xmin),int(ymin),int(xmax),int(ymax)))
        results.append((crop,int(xmin),int(ymin)))
    return results

def palette_data(pal):
    colors=pal.getpalette()[:768]; colors+= [0]*(768-len(colors))
    words=[]
    for i in range(256):
        r,g,b=colors[i*3:i*3+3];words.append(((r>>3)<<11)|((g>>2)<<5)|(b>>3))
    return struct.pack('<256H',*words)

def write_asset(path,magic,width,height,count,palette,indices):
    body=palette+indices; header=struct.pack('<4sHHHHI',magic,width,height,count,0,zlib.crc32(body))
    path.write_bytes(header+body)

def owl(stage):
    im=Image.open(MASTER/(stage+'.png'))
    assert im.mode=='RGBA' and im.getchannel('A').getextrema()[0]==0, 'A real transparent master is required'
    entries=pieces(im)
    scale=(64 if stage=='adult' else 52)/entries[0][0].height
    frames=[]; metadata=[]
    for i,(crop,x0,y0) in enumerate(entries):
        new=crop.resize((max(1,round(crop.width*scale)),max(1,round(crop.height*scale))),Image.Resampling.LANCZOS)
        if i in EYES[stage]:
            ex,ey=EYES[stage][i];gx=round((i%4)*im.width/4)+ex;gy=round((i//4)*im.height/4)+ey
            px=84-round((gx-x0)*scale);py=52-round((gy-y0)*scale)
        else:
            mask=np.array(crop.getchannel('A'))>=128
            yy,xx=np.where(mask[max(0,crop.height-18):,:]); footx=float(xx.mean()) if len(xx) else crop.width/2
            px=56-round(footx*scale);py=80-new.height
        assert px>=0 and py>=0 and px+new.width<=W and py+new.height<=H, (stage,i,px,py,new.size)
        frame=Image.new('RGBA',(W,H));frame.alpha_composite(new,(px,py));frames.append(frame)
        frame.save(PREVIEW/(stage+'-'+NAMES[i]+'.png'))
        metadata.append({'frame':i,'name':NAMES[i],'source_box':[x0,y0,crop.width,crop.height],'offset':[px,py]})
    atlas=Image.new('RGBA',(W*4,H*4))
    for i,f in enumerate(frames):atlas.alpha_composite(f,((i%4)*W,(i//4)*H))
    atlas.save(PREVIEW/(stage+'-atlas.png'))
    # Palette index 0 is exclusively transparency. Quantize visible art into 255 colors.
    rgb=atlas.convert('RGB').quantize(colors=255,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    original=rgb.getpalette(); pal=Image.new('P',(1,1));pal.putpalette([0,0,0]+original[:765])
    packed=[]
    for i,f in enumerate(frames):
        tile=rgb.crop(((i%4)*W,(i//4)*H,(i%4+1)*W,(i//4+1)*H))
        ids=np.array(tile).astype(np.uint16)+1;ids[np.array(f.getchannel('A'))<128]=0
        packed.append(ids.astype(np.uint8).tobytes())
    write_asset(OUT/(stage+'.vow'),b'VOW1',W,H,16,palette_data(pal),b''.join(packed))
    (PREVIEW/(stage+'-frames.json')).write_text(json.dumps(metadata,indent=2)+'\n')

for stage in ['adult','owlet']:owl(stage)
for mode in ['day','night']:
    source=MASTER/('forest-'+mode+'.png')
    if not source.exists():continue
    im=Image.open(source).convert('RGB').resize((640,172),Image.Resampling.LANCZOS)
    q=im.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    q.convert('RGB').save(PREVIEW/('forest-'+mode+'.png'))
    write_asset(OUT/('forest-'+mode+'.vbg'),b'VBG1',640,172,1,palette_data(q),q.tobytes())
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(OUT.glob('*')) if p.is_file() and p.name!='manifest.json'}
(OUT/'manifest.json').write_text(json.dumps({'format':1,'files':manifest},indent=2)+'\n')
print(json.dumps(manifest,indent=2))
