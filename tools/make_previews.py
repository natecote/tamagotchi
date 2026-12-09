#!/usr/bin/env python3
"""Render previews from the exact indexed SD assets and the C++ game's motion trace."""
from pathlib import Path
import struct,zlib,csv,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'artwork';SD=ROOT/'sd-card/forest'
FONT='/System/Library/Fonts/Menlo.ttc'
def font(n):
 try:return ImageFont.truetype(FONT,n)
 except OSError:return ImageFont.load_default(size=n)
def asset(name):
 b=(SD/name).read_bytes();magic,w,h,n,_,crc=struct.unpack('<4sHHHHI',b[:16]);assert zlib.crc32(b[16:])==crc
 p=np.frombuffer(b[16:528],dtype='<u2').astype(np.uint32)
 pal=np.array([((p>>11)*255//31),(((p>>5)&63)*255//63),((p&31)*255//31)],dtype=np.uint8).T
 indices=np.frombuffer(b[528:],dtype=np.uint8).reshape((n,h,w)); result=[]
 for ids in indices:
  colors=pal[ids]
  if magic==b'VOW1':colors=np.dstack((colors,np.where(ids==0,0,255).astype(np.uint8)))
  result.append(Image.fromarray(colors))
 return result
BG=[asset('forest-day.vbg')[0],asset('forest-night.vbg')[0]]
OWL=[asset('owlet.vow'),asset('adult.vow')]
INK=(25,36,31);CREAM=(255,235,185);GREEN=(65,99,66)
def centered(d,text,xy,n=12,fill=CREAM):
 d.text(xy,text,font=font(n),fill=fill,anchor='mm')
def screen(stage=0,x=155,y=146,camera=0,frame=0,mirror=False,night=False,bubble='Hi, friend!',boot=False):
 im=Image.new('RGB',(320,240),INK);im.paste(BG[int(night)].crop((camera,0,camera+320,172)),(0,20))
 owl=OWL[stage][frame]
 if mirror:owl=owl.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
 im.paste(owl,(round(x)-camera-56,round(y)-80+20),owl)
 d=ImageDraw.Draw(im)
 if boot:
  d.rounded_rectangle((30,34,290,99),8,fill=INK)
  centered(d,'Forest',(160,55),23);centered(d,'Friends',(160,83),23)
  centered(d,'Tap to begin',(160,213),15);return im
 if bubble:
  width=min(292,len(bubble)*6+16); bx=max(4,min(316-width,round(x)-camera-width//2));by=round(y)-80-28
  if by<4:by=min(144,round(y)-80+82);bx=max(4,min(316-width,round(x)-camera-width))
  d.rounded_rectangle((bx,by+20,bx+width,by+42),4,fill=CREAM,outline=INK)
  centered(d,bubble,(bx+width/2,by+31),10,INK)
 for i,name in enumerate(['Food','Joy','Rest']):
  xx=i*99+4;d.text((xx,5),name,font=font(9),fill=CREAM);d.rectangle((xx+29,5,xx+90,15),outline=CREAM);d.rectangle((xx+31,7,xx+75,13),fill=(93,140,75))
 d.text((306,4),'+',font=font(12),fill=CREAM)
 for i,name in enumerate(['Feed','Play','Care','Rest']):
  d.rounded_rectangle((i*80+2,195,i*80+77,236),5,fill=GREEN,outline=(125,144,115));centered(d,name,(i*80+40,216),15)
 return im
for stage in range(2):screen(stage=stage).save(OUT/('owlet-screen.png' if stage==0 else 'adult-screen.png'))
screen(stage=1,x=505,y=86,camera=320,night=True,frame=9,bubble='Goodnight.').save(OUT/'perch-screen.png')
screen(stage=0,night=True,boot=True).save(OUT/'boot-screen.png')
# Review board with enlarged native pixels. UI typography is a desktop approximation.
board=Image.new('RGB',(1360,1380),(243,232,206));d=ImageDraw.Draw(board)
centered(d,"FOREST FRIENDS",(680,42),32,INK)
centered(d,'Native game art | owlet + mature great horned owl',(680,82),16,INK)
for i,stage in enumerate(range(2)):
 centered(d,['OWLET','MATURE OWL'][i],(350+i*660,120),17,INK)
 board.paste(screen(stage).resize((640,480),Image.Resampling.NEAREST),(30+i*660,142))
centered(d,'THE FOREST EXTENDS BEYOND THE SCREEN — FLY LEFT AND RIGHT',(680,658),17,INK)
board.paste(BG[0].resize((1280,344),Image.Resampling.NEAREST),(40,685))
poses=[0,3,4,5,6,7,8,9]; names=['Idle','Wave','Takeoff','Wings up','Glide','Wings down','Land','Sleep']
for stage in range(2):
 y=1060+stage*140;d.text((20,y+40),['Young','Adult'][stage],font=font(14),fill=INK)
 for i,f in enumerate(poses):
  tile=OWL[stage][f];x=102+i*155;board.paste(tile,(x,y),tile);centered(d,names[i],(x+56,y+110),13,INK)
board.save(OUT/'artwork-board.png')
trace=Path(sys.argv[1]) if len(sys.argv)>1 else None
if trace and trace.exists():
 frames=[]
 for row in csv.reader(trace.open()):
  stage,x,y,camera,f,mirror,night=row
  caption='Hi, friend!' if int(f) in [2,3] else ('Goodnight.' if int(f)==9 else '')
  frames.append(screen(int(stage),float(x),float(y),int(camera),int(f),bool(int(mirror)),bool(int(night)),caption))
 frames[0].save(OUT/'flight-preview.gif',save_all=True,append_images=frames[1:],duration=90,loop=0,optimize=True)
 print('Animation frames:',len(frames))
print('Previews generated from SD binaries.')
