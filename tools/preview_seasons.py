#!/usr/bin/env python3
"""Show all eight seasonal maps and native-size landing proofs from SD binaries."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import numpy as np,struct,zlib,json
R=Path(__file__).resolve().parents[1];S=R/'sd-card/forest';A=R/'artwork'
def load(n):
 b=(S/n).read_bytes();m,w,h,count,_,crc=struct.unpack('<4sHHHHI',b[:16]);assert zlib.crc32(b[16:])==crc
 p=np.frombuffer(b[16:528],dtype='<u2').astype(np.uint32);pal=np.array([(p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31],dtype=np.uint8).T
 ids=np.frombuffer(b[528:528+w*h],dtype=np.uint8).reshape(h,w);rgb=pal[ids]
 if m!=b'VBG1':rgb=np.dstack([rgb,np.where(ids==0,0,255).astype(np.uint8)])
 return Image.fromarray(rgb)
font=lambda n:ImageFont.truetype('/System/Library/Fonts/Menlo.ttc',n)
board=Image.new('RGB',(1340,1810),'#efe5c9');d=ImageDraw.Draw(board)
d.text((30,20),"FOREST FRIENDS / THE SEASONS",font=font(29),fill='#19241f')
d.text((30,65),'Spring > Summer > Fall > Winter. A new season at each milestone.',font=font(17),fill='#19241f')
frames=[];owl=load('owlet.vow');proofs=Image.new('RGB',(1280,4*172),'#19241f')
for i,(name,asset) in enumerate([('Spring','spring'),('Summer','forest'),('Fall','fall'),('Winter','winter')]):
 for j,light in enumerate(['day','night']):
  im=load(f'{asset}-{light}.vbg');y=108+i*410+j*194
  d.text((30,y),name.upper()+' / '+light.upper(),font=font(16),fill='#19241f');board.paste(im,(30,y+22))
  scene=im.crop((0,0,320,172)).convert('RGBA');scene.alpha_composite(owl,(155-56,146-80));frames.extend([scene.convert('RGB')]*12)
  if j==0:
   proof=im.convert('RGBA')
   for x,y0 in [(280,106),(505,86),(770,113),(950,111),(1140,91)]:proof.alpha_composite(owl,(x-56,y0-80))
   proofs.paste(proof.convert('RGB'),(0,i*172))
d.text((30,1770),'Actual 1280 x 172 indexed game backgrounds. Summer retains the original art.',font=font(14),fill='#19241f')
board.save(A/'v5-seasons-board.png');proofs.save(A/'v5-landing-proof.png')
frames[0].save(A/'v5-seasons-preview.gif',save_all=True,append_images=frames[1:],duration=150,loop=0,optimize=True)
print('Season guide, landing proof and day/night preview generated.')
