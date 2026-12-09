#!/usr/bin/env python3
"""Desktop visual proof using the exact indexed SD artwork, not a device capture."""
from pathlib import Path
import struct,zlib, json
import numpy as np
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1];OUT=ROOT/'artwork';SD=ROOT/'sd-card/forest'
def font(n):return ImageFont.truetype('/System/Library/Fonts/Menlo.ttc',n)
INK=(25,36,31); CREAM=(255,235,185); GREEN=(65,99,66); GOLD=(237,202,64)
def asset(name):
 b=(SD/name).read_bytes();magic,w,h,n,_,crc=struct.unpack('<4sHHHHI',b[:16]);assert zlib.crc32(b[16:])==crc
 p=np.frombuffer(b[16:528],dtype='<u2').astype(np.uint32)
 pal=np.array([((p>>11)*255//31),(((p>>5)&63)*255//63),((p&31)*255//31)],dtype=np.uint8).T
 result=[]
 for ids in np.frombuffer(b[528:],dtype=np.uint8).reshape(n,h,w):
  colors=pal[ids]
  if magic!=b'VBG1':colors=np.dstack((colors,np.where(ids==0,0,255).astype(np.uint8)))
  result.append(Image.fromarray(colors))
 return result
BG=asset('forest-day.vbg')[0];OWLS={n:asset(n+'.vow') for n in ['tiny','owlet','adult']};ART={n:asset(n+'.vsp') for n in ['sparrow','robin','bluejay','capybara','female','nest','gameprops']}
def paste(im,art,x,y,flip=False):
 if flip:art=art.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
 im.paste(art,(round(x),round(y)),art)
def owl(im,stage='tiny',frame=0,x=155,y=146,flip=False):paste(im,OWLS[stage][frame],x-56,y-80+20,flip)
def extra(im,name,frame,x,y,flip=False):paste(im,ART[name][frame],x-32,y-56+20,flip)
def text(d,t,x,y,n=9,color=CREAM):d.text((x,y),t,font=font(n),fill=color)
def bubble(im,t,low=False):
 d=ImageDraw.Draw(im);w=min(292,len(t)*6+16);x=(320-w)//2
 y=148 if low else 28;d.rounded_rectangle((x,y,x+w,y+22),4,fill=CREAM,outline=INK);text(d,t,x+8,y+5,9,INK)
def base(camera=0,title=None,hint=None,score=''):
 im=Image.new('RGB',(320,240),INK);im.paste(BG.crop((camera,0,camera+320,172)),(0,20));d=ImageDraw.Draw(im)
 if title:
  text(d,title,4,4);text(d,score,222,4);text(d,hint or '',5,205)
  d.rounded_rectangle((251,195,317,237),5,fill=GREEN,outline=CREAM);text(d,'Home',267,210,11)
 else:
  for i,name in enumerate(['Food','Joy','Rest']):
   x=i*99+4;text(d,name,x,4);d.rectangle((x+29,5,x+90,15),outline=CREAM);d.rectangle((x+31,7,x+77,13),fill=GREEN)
  text(d,'+',306,4)
  for i,name in enumerate(['Feed','Play','Care','Rest']):
   d.rounded_rectangle((i*80+2,195,i*80+77,236),5,fill=GREEN,outline=CREAM);text(d,name,i*80+15,207,14)
 return im

def hide(target=1,stage='tiny',peek=True):
 im=base(title='Hide and seek',hint='Tap a bush. Find me 3 times!',score='1 pts  32s')
 height={'tiny':36,'owlet':52,'adult':64}[stage]
 if peek:owl(im,stage,x=target*107+53,y=93+height)
 for i in range(3):paste(im,ART['gameprops'][0].resize((96,64),Image.Resampling.NEAREST),i*107+5,126)
 return im
screens=[]
im=base();owl(im);extra(im,'sparrow',0,70,69);extra(im,'robin',2,265,92,True);bubble(im,"Hi, friend! Let's explore!");screens.append(('A PUFFY NEW BEGINNING',im))
im=hide();screens.append(('01 / HIDE AND SEEK',im))
im=base(title='Follow the firefly',hint='Tap the glowing fireflies!',score='3 pts  18s');owl(im,'owlet',5,138,125);d=ImageDraw.Draw(im)
paste(im,ART['gameprops'][1],235-32,86-32);d=ImageDraw.Draw(im);d.ellipse((219,70,251,102),outline=GOLD);screens.append(('02 / FOLLOW THE FIREFLY',im))
im=base(120,title='Flying lesson',hint='Tap to flap. Aim for the gaps!',score='2 pts  12s');owl(im,'adult',6,80,114);d=ImageDraw.Draw(im)
x=225;layer=Image.new('RGBA',(320,172));ld=ImageDraw.Draw(layer);ld.rectangle((x,0,x+18,44),fill='#674726');ld.rectangle((x,130,x+18,172),fill='#674726')
for y in range(-8,172,56):paste(layer,ART['gameprops'][2].resize((40,64),Image.Resampling.NEAREST),x-11,y)
# The safe flight gap clips both bark and decorative leaves, matching firmware.
layer.paste((0,0,0,0),(0,44,320,130));paste(im,layer,0,20);screens.append(('03 / FLYING LESSON',im))
im=base();owl(im,'owlet',3);extra(im,'capybara',3,240,146);bubble(im,"Capy: You're the friend part.");screens.append(('TEN CONVERSATIONS WITH CAPY',im))
im=base();owl(im,'adult');extra(im,'bluejay',3,235,146,True);bubble(im,'Jay: Hello, forest friends!');screens.append(('A RARER BLUE JAY VISIT',im))
im=base();owl(im,'adult');extra(im,'female',3,230,146);bubble(im,'An owl friend came to stay!');screens.append(('CARE MILESTONE / COMPANIONS',im))
im=base(290);owl(im,'adult',0,160,146);extra(im,'nest',1,215,92);extra(im,'female',3,215,66);bubble(im,"Let's keep our little egg cozy!",True);screens.append(('CARE MILESTONE / THE NEST',im))
im=base(290);extra(im,'nest',3,215,92);owl(im,'adult',5,265,115);extra(im,'female',0,280,62);bubble(im,'Our baby is in good hands!',True);screens.append(('HATCH / A NEW OWL TO RAISE',im))
board=Image.new('RGB',(1360,1990),(243,232,206));d=ImageDraw.Draw(board)
text(d,"FOREST FRIENDS",38,25,32,INK);text(d,'Forest friends, three games, and a new family story',38,73,18,INK)
text(d,'Actual SD artwork enlarged. Desktop layout preview; device timing and fonts may differ.',38,107,13,INK)
for i,(title,im) in enumerate(screens):
 x=30+(i%2)*660;y=155+(i//2)*350
 text(d,title,x,y,16,INK);board.paste(im.resize((416,312),Image.Resampling.NEAREST),(x,y+27))
 # readable short notes next to each screen
 notes=[['36-pixel baby','48 owl poses','76 total poses'],['Find 3 hiding','places. Peek','clues help.'],['Tap a glow.','Your owl flies','after it.'],['Tap to flap.','Gentle bumps.','30-second round.'],['Visits rotate','through ten','short chats.'],['Lands nearby,','chats, then','flies away.'],['Progress comes','from food, play,','naps and care.'],['Mother flies','to the nest.','Care for the egg.'],['Parents depart.','Family number','increases.']][i]
 for j,line in enumerate(notes):text(d,line,x+430,y+105+j*22,13,INK)
text(d,'MILESTONES / EACH NEW STAGE',690,1570,17,INK)
for j,line in enumerate(['Tiny: 1 nap / 3 games / 1 food','Medium: 3 naps / 12 games / 6 food','        6 care / 10 minutes','Adult: 2 naps / 6 games / 3 food','       3 care / 5 minutes','Pair: 1 nap / 3 games / 2 food','      3 care / 3 minutes','Egg: 2 naps / 4 games / 3 food','     3 care / 5 minutes']):text(d,line,690,1610+j*27,14,INK)
text(d,'First growth: 1 completed nap + 3 completed games + 1 feeding.',38,1940,16,INK)
board.save(OUT/'forest-friends-board.png')
for title,im in screens:im.save(OUT/('expansion-'+str(screens.index((title,im))+1)+'.png'))
# A sprite/motion review sheet shows every newly generated frame at readable scale.
board=Image.new('RGB',(1280,1230),(31,49,39));d=ImageDraw.Draw(board)
text(d,'NEW CHARACTERS / NATIVE SPRITE PROOF',25,20,24)
for row,name in enumerate(['tiny','sparrow','robin','bluejay','capybara','female','nest','gameprops']):
 y=70+row*140;text(d,name.upper(),25,y+40,15)
 frames=OWLS['tiny'] if name=='tiny' else ART[name]
 for col,i in enumerate(([0,3,5,7,9,12] if name=='tiny' else [0,1,2,3])):
  f=frames[i];scale=2;large=f.resize((f.width*scale,f.height*scale),Image.Resampling.NEAREST)
  # crop excess transparent canvas for a compact review row
  large=large.crop(large.getbbox());paste(board,large,190+col*168,y+5)
board.save(OUT/'new-character-poses.png')
# Preview the actual atlas frames over the forest with left/right flight and visiting friends.
frames=[]
for i in range(140):
 im=base();elapsed=i*.1;px=70+(i%100)*1.8
 owl(im,'tiny', [5,14,6,15,7,15,6,14][i%8],px,112)
 extra(im,'sparrow',i%3,350-i*3,60,True)
 if i>35:extra(im,'capybara',3 if i>65 else i%3, max(235,350-(i-35)*4),146)
 if 65<i<110:bubble(im,'Capy: Group hug, everyone!')
 frames.append(im)
frames[0].save(OUT/'forest-friends-preview.gif',save_all=True,append_images=frames[1:],duration=100,loop=0,optimize=True)
print('Saved 9 scene proofs, character poses, overview and animation.')
