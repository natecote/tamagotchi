#!/usr/bin/env python3
"""Extract generated panoramic strips and encode six seasonal backgrounds.
Run after pack_v4_assets.py when rebuilding the complete release from masters.
"""
from pathlib import Path
import numpy as np
from PIL import Image
import struct,zlib,json,hashlib
R=Path(__file__).resolve().parents[1];S=R/'sd-card/forest';M=R/'artwork/masters';N=R/'artwork/native'
metadata={}
for season in ['spring','fall','winter']:
 for light in ['day','night']:
  name=f'{season}-{light}';p=M/f'v5-{name}.png'
  if not p.exists():continue
  im=Image.open(p).convert('RGB');a=np.array(im)
  # Tool output letterboxes the ultra-wide scene; extract the actual scene rows.
  active=np.flatnonzero(np.mean(np.min(a,axis=2)<220,axis=1)>.25)
  assert len(active)>0,name
  top,bottom=int(active[0]),int(active[-1])+1
  assert 6<im.width/(bottom-top)<9,(name,'unexpected panorama bounds',im.size,top,bottom)
  crop=im.crop((0,top,im.width,bottom)).resize((1280,172),Image.Resampling.LANCZOS)
  q=crop.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
  colors=q.getpalette();pal=[]
  for i in range(256):
   rr,gg,bb=colors[i*3:i*3+3];pal.append(((rr>>3)<<11)|((gg>>2)<<5)|(bb>>3))
  body=struct.pack('<256H',*pal)+q.tobytes()
  (S/f'{name}.vbg').write_bytes(struct.pack('<4sHHHHI',b'VBG1',1280,172,1,0,zlib.crc32(body))+body)
  q.convert('RGB').save(N/f'{name}.png')
  metadata[name]={'master':p.name,'scene_box':[0,top,im.width,bottom],'native':[1280,172]}
  print(name,metadata[name])
(R/'artwork/season-extraction.json').write_text(json.dumps(metadata,indent=2)+'\n')
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(S.iterdir()) if p.is_file() and p.name!='manifest.json' and not p.name.startswith('save-')}
(S/'manifest.json').write_text(json.dumps({'format':5,'files':manifest},indent=2)+'\n')
