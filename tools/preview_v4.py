#!/usr/bin/env python3
"""Desktop proof composed from final on-card indexed art; not a device recording."""
from pathlib import Path
import struct,zlib,json,math
import numpy as np
from PIL import Image,ImageDraw,ImageFont
R=Path(__file__).resolve().parents[1];A=R/'artwork';S=R/'sd-card/forest'
def load(n):
 b=(S/n).read_bytes();magic,w,h,c,_,crc=struct.unpack('<4sHHHHI',b[:16]);assert zlib.crc32(b[16:])==crc
 p=np.frombuffer(b[16:528],dtype='<u2').astype(np.uint32);pal=np.array([((p>>11)*255//31),(((p>>5)&63)*255//63),((p&31)*255//31)],dtype=np.uint8).T
 result=[]
 for ids in np.frombuffer(b[528:],dtype=np.uint8).reshape(c,h,w):
  rgb=pal[ids]
  if magic!=b'VBG1':rgb=np.dstack([rgb,np.where(ids==0,0,255).astype(np.uint8)])
  result.append(Image.fromarray(rgb))
 return result
INK='#19241f';CREAM='#ffebba';GOLD='#e9c156'
def font(n):return ImageFont.truetype('/System/Library/Fonts/Menlo.ttc',n)
def paste(im,a,x,y):im.paste(a,(round(x),round(y)),a if a.mode=='RGBA' else None)
def txt(im,t,x,y,size=9,color=CREAM):ImageDraw.Draw(im).text((x,y),t,font=font(size),fill=color)
BG=load('forest-day.vbg')[0];BUTTONS=load('buttons.vui');NEEDS=load('needs.vow');OWL=load('adult.vow');JAY=load('bluejay.vsp');WOOD=load('woodpecker.vsp')
def button(im,x,y,w,h,t,frame=4,small=False):
 paste(im,BUTTONS[frame].resize((w,h),Image.Resampling.NEAREST),x,y)
 size=8 if small else (12 if len(t)*12<w-8 else 9);length=ImageDraw.Draw(im).textlength(t,font=font(size));txt(im,t,x+(w-length)/2,y+h*.65-(0 if small else 5),size)
def gear(im):
 d=ImageDraw.Draw(im);d.ellipse((304,5,314,15),fill=GOLD)
 for i in range(8):
  a=i*math.pi/4;x=309+round(math.cos(a)*6);y=10+round(math.sin(a)*6);d.rectangle((x-1,y-1,x+1,y+1),fill=GOLD)
 d.ellipse((307,8,311,12),fill=INK)
def screen(camera=0,values=(80,85,90)):
 im=Image.new('RGB',(320,240),INK);paste(im,BG.crop((camera,0,camera+320,172)),0,20)
 for i,t in enumerate(['Feed','Play','Care','Rest']):button(im,i*80+1,193,78,46,t,i,True)
 for i,(t,v) in enumerate(zip(['Food','Joy','Rest'],values)):
  x=i*99+4;txt(im,t,x,5,8);d=ImageDraw.Draw(im);d.rectangle((x+29,5,x+90,15),outline=CREAM)
  d.rectangle((x+31,7,x+31+int(v*.57),13),fill='#ef8052' if v<=15 else GOLD if v<=35 else '#5c8b4a')
  txt(im,str(v),x+56,5,8,INK);txt(im,str(v),x+55,4,8)
 gear(im);return im
def bubble(im,t,y=28):
 w=len(t)*6+16;x=(320-w)//2;ImageDraw.Draw(im).rounded_rectangle((x,y,x+w,y+22),4,fill=CREAM);txt(im,t,x+8,y+5,9,INK)
def owl(im,x=155,y=146,camera=0,frame=0):paste(im,OWL[frame],x-camera-56,y-80+20)
scenes=[]
im=screen(values=(20,72,83));paste(im,NEEDS[4],99,86);bubble(im,'My tummy is rumbling!');scenes.append(('HUNGRY: TIME TO FEED',im))
im=screen(values=(74,18,82));paste(im,NEEDS[5],99,86);bubble(im,"I'm bored. Let's play!");scenes.append(('BORED: TIME TO PLAY',im))
im=screen(600);owl(im,770,113,600);paste(im,JAY[3],218,110);bubble(im,'Jay: Squirrel buried his breakfast.');scenes.append(('TWENTY BLUE-JAY GOSSIP STORIES',im))
im=screen();owl(im,frame=3);paste(im,WOOD[3],198,105);bubble(im,'Owl: Shoo! Try the next tree!');scenes.append(('A NOISY WOODPECKER VISIT',im))
im=screen(960);owl(im,1140,91,960);bubble(im,'What a lovely landing spot!',148);scenes.append(('STUMPS, A ROCK AND A HOLLOW LOG',im))
im=Image.new('RGB',(320,240),INK);txt(im,'Save and shut down',46,14,18);txt(im,'Progress saves before the screen sleeps.',34,58,6);txt(im,'Touch the screen to wake it again.',50,80,6);txt(im,'A little power is still used in sleep.',38,102,6)
button(im,4,135,153,58,'Shut down');button(im,163,135,153,58,'Back');scenes.append(('SETTINGS: SAVE AND SHUT DOWN',im))
board=Image.new('RGB',(1340,2020),'#efe5c9');txt(board,"FOREST FRIENDS / V4",30,22,30,INK)
txt(board,'A bigger forest, expressive needs and a little woodland gossip',30,70,17,INK)
paste(board,BG,30,115);txt(board,'1280 x 172 pixels: twice the previous landscape width, with four new landing spots',30,300,16,INK)
for i,(title,im) in enumerate(scenes):
 x=20+i%2*660;y=350+i//2*540;txt(board,title,x,y,17,INK);paste(board,im.resize((640,480),Image.Resampling.NEAREST),x,y+28);im.save(A/f'v4-screen-{i+1}.png')
txt(board,'Actual SD artwork; desktop font approximation. Hardware and touch-to-wake await installation.',30,1990,13,INK);board.save(A/'v4-design-board.png')
# A short map tour plus visible hungry/bored and wave poses at native device resolution.
frames=[]
for camera in list(range(0,961,12))+list(range(960,-1,-12)):
 im=screen(camera);owl(im,camera+155,146,camera,[5,14,6,15,7,15,6,14][len(frames)%8]);frames.append(im)
for _,im in scenes[:5]:frames.extend([im]*12)
frames[0].save(A/'v4-forest-preview.gif',save_all=True,append_images=frames[1:],duration=120,loop=0,optimize=True)
print('V4 scene board, six native screens and map-tour GIF written.')
