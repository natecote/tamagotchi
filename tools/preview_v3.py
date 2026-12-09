#!/usr/bin/env python3
"""V3 desktop proof from card binaries. Device font and frame rate may differ."""
from pathlib import Path
import struct,zlib,numpy as np
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parents[1];A=R/'artwork';S=R/'sd-card/forest'
def load(n):
 b=(S/n).read_bytes();magic,w,h,c,_,crc=struct.unpack('<4sHHHHI',b[:16]);assert zlib.crc32(b[16:])==crc
 p=np.frombuffer(b[16:528],dtype='<u2').astype(np.uint32);pal=np.array([((p>>11)*255//31),(((p>>5)&63)*255//63),((p&31)*255//31)],dtype=np.uint8).T
 frames=[]
 for ids in np.frombuffer(b[528:],dtype=np.uint8).reshape(c,h,w):
  rgb=pal[ids]
  if magic!=b'VBG1':rgb=np.dstack([rgb,np.where(ids==0,0,255).astype(np.uint8)])
  frames.append(Image.fromarray(rgb))
 return frames
INK='#19241f';CREAM='#ffebba'
def font(n):return ImageFont.truetype('/System/Library/Fonts/Menlo.ttc',n)
def paste(im,a,x,y):im.paste(a,(round(x),round(y)),a if a.mode=='RGBA' else None)
def txt(im,t,x,y,size=9,color=CREAM):ImageDraw.Draw(im).text((x,y),t,font=font(size),fill=color)
BG=load('forest-day.vbg')[0];SKY=load('flight-sky.vbg')[0];TREE=load('canopy.vtr')[0];BUTTONS=load('buttons.vui');COUPLE=load('snuggles.vcp');OWL=load('adult.vow');BABY=load('tiny.vow')
BIRDS=[load(n+'.vsp') for n in ['sparrow','robin','bluejay']]
def couple(im,f):
 foot=[67,61,80,80][f];height=[67,61,96,96][f]
 paste(im,COUPLE[f].crop((0,0,112,height)),117,166-foot)
def button(im,x,y,w,h,t,frame=4,small=False):
 paste(im,BUTTONS[frame].resize((w,h),Image.Resampling.NEAREST),x,y)
 size=9 if small else 14;d=ImageDraw.Draw(im);length=d.textlength(t,font=font(size));txt(im,t,x+(w-length)/2,y+h*.65-(0 if small else 5),size)
def screen():
 im=Image.new('RGB',(320,240),INK);paste(im,BG.crop((0,0,320,172)),0,20)
 for i,t in enumerate(['Feed','Play','Care','Rest']):button(im,i*80+1,193,78,46,t,i,True)
 for i,t in enumerate(['Food','Joy','Rest']):
  x=i*99+4;txt(im,t,x,4);d=ImageDraw.Draw(im);d.rectangle((x+29,5,x+90,15),outline=CREAM);d.rectangle((x+31,7,x+70,13),fill='#5c8b4a')
 txt(im,'+',306,3);return im
def bubble(im,t):
 w=len(t)*6+16;x=(320-w)//2;ImageDraw.Draw(im).rounded_rectangle((x,28,x+w,50),4,fill=CREAM);txt(im,t,x+8,33,9,INK)
def flight(i=0):
 im=Image.new('RGB',(320,240),INK);paste(im,SKY.crop((i%320,0,i%320+320,172)),0,20)
 shift=(i*3)%320
 paste(im,TREE.crop((shift,0,320,64)),0,128);paste(im,TREE.crop((0,0,shift,64)),320-shift,128)
 paste(im,OWL[[5,14,6,15,7,15,6,14][i%8]],24,55+9*np.sin(i/8))
 for j,x in enumerate([230-i%30*3,340-i%35*4]):paste(im,BIRDS[(i//30+j)%3][(i+j)%3].transpose(Image.Transpose.FLIP_LEFT_RIGHT),x-32,45+j*38)
 txt(im,'Flying lesson',4,4);txt(im,'2 pts  18s',228,4);txt(im,'Flap! Avoid birds and treetops.',5,205)
 button(im,251,193,68,46,'Home');return im
screens=[]
im=screen();paste(im,BABY[3],99,86);bubble(im,'Hi, friend! Come play!');screens.append(('WOODLAND BUTTONS',im))
im=flight();screens.append(('FLY ABOVE THE EVERGREENS',im))
im=screen();couple(im,1);bubble(im,'My favorite place is beside you.');screens.append(('A LITTLE OWL SNUGGLE',im))
im=screen();couple(im,3);bubble(im,'Our little family is growing!');screens.append(('A HEART BEFORE THE EGG',im))
board=Image.new('RGB',(1340,1240),'#efe5c9');txt(board,"FOREST FRIENDS / V3",30,24,30,INK)
txt(board,'Generated woodland artwork + an update to play, care and companionship',30,72,16,INK)
for i,(title,im) in enumerate(screens):
 x=20+(i%2)*660;y=118+(i//2)*545;txt(board,title,x,y,19,INK);paste(board,im.resize((640,480),Image.Resampling.NEAREST),x,y+31)
 im.save(A/f'v3-screen-{i+1}.png')
txt(board,'Actual SD artwork. Desktop preview; physical display validation is separate.',30,1210,14,INK);board.save(A/'v3-design-board.png')
frames=[]
for i in range(120):frames.append(flight(i))
for i in range(100):
 im=screen();f=(i//10)%3 if i<50 else 2+(i//7)%2;couple(im,f)
 bubble(im,'My favorite place is beside you.' if i<50 else 'Our little family is growing!');frames.append(im)
frames[0].save(A/'v3-flight-and-snuggle.gif',save_all=True,append_images=frames[1:],duration=100,loop=0,optimize=True)
print('V3 design board and motion preview generated.')
