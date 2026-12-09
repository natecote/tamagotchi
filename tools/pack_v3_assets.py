#!/usr/bin/env python3
"""Pack the generated button, snuggle, sky and canopy masters; preserve source alpha."""
import pack_new_assets as base
from PIL import Image
from pathlib import Path
import numpy as np,json,hashlib
R=base.ROOT; M=R/'artwork/masters'
entries=base.base.pieces(Image.open(M/'woodland-buttons.png'),2,3)
frames=[]
for crop,_,_ in entries:
 # Button image content intentionally fills most of the native hit target.
 f=Image.new('RGBA',(80,48));f.alpha_composite(crop.resize((78,46),Image.Resampling.LANCZOS),(1,1));frames.append(f)
base.export('buttons',frames,80,48,b'VUI1','vui')
entries=base.base.pieces(Image.open(M/'owl-snuggles.png'),2,2)
scale=min(100/max(e[0].width for e in entries),76/max(e[0].height for e in entries))
frames=[]
for crop,_,_ in entries:
 f=Image.new('RGBA',(112,96));new=crop.resize((round(crop.width*scale),round(crop.height*scale)),Image.Resampling.LANCZOS)
 f.alpha_composite(new,(56-new.width//2,80-new.height));frames.append(f)
base.export('snuggles',frames,112,96,b'VCP1','vcp')
im=Image.open(M/'evergreen-flight.png').convert('RGBA').resize((320,64),Image.Resampling.LANCZOS)
base.export('canopy',[im],320,64,b'VTR1','vtr')
mask=np.array(im.getchannel('A'))>=128
profile=[108+int(np.flatnonzero(mask[:,x])[0]) if mask[:,x].any() else 172 for x in range(320)]
(R/'firmware/include/Canopy.h').write_text('#pragma once\n#include <stdint.h>\nnamespace forest {\n// Generated from canopy.vtr alpha: scene-space top occupied pixel in each column.\nconstexpr uint8_t CANOPY_TOP[320]={'+','.join(map(str,profile))+'};\n}\n')
im=Image.open(M/'flight-sky.png').convert('RGB').resize((640,172),Image.Resampling.LANCZOS)
q=im.quantize(colors=256,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
base.base.write_asset(base.base.OUT/'flight-sky.vbg',b'VBG1',640,172,1,base.base.palette_data(q),q.tobytes())
q.convert('RGB').save(base.base.PREVIEW/'flight-sky.png')
manifest={p.name:{'bytes':p.stat().st_size,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in sorted(base.base.OUT.iterdir()) if p.is_file() and p.name!='manifest.json' and not p.name.startswith('save-')}
(base.base.OUT/'manifest.json').write_text(json.dumps({'format':3,'files':manifest},indent=2)+'\n')
print('V3 assets exported; canopy collision profile',min(profile),max(profile))
