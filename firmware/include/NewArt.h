#pragma once
#include "Affection.h"
#include "UiCache.h"
Affection affection;
UiCache uiCache;
uint8_t canopyPixels[320*64],buttonPixels[80*48],couplePixels[112*96];
uint16_t canopyPalette[256],buttonPalette[256],couplePalette[256];
int buttonFrame=-1,coupleFrame=-1;
// Feet anchors keep each pose on the branch; omit detached ornaments below it.
constexpr int COUPLE_FOOT[4]={67,61,80,80};
constexpr int COUPLE_HEIGHT[4]={67,61,96,96};
void loadNewArt() {
  File f=SD.open("/forest/canopy.vtr",FILE_READ);
  if(!header(f,"VTR1",320,64,1) || f.read((uint8_t*)canopyPalette,512)!=512 || f.read(canopyPixels,sizeof(canopyPixels))!=sizeof(canopyPixels)) fatal("Treetops could not be read.");
}
void loadButton(int frame) {
  if(buttonFrame==frame)return;
  File f=SD.open("/forest/buttons.vui",FILE_READ);
  if(!header(f,"VUI1",80,48,6) || f.read((uint8_t*)buttonPalette,512)!=512 || !f.seek(528+frame*80*48) || f.read(buttonPixels,sizeof(buttonPixels))!=sizeof(buttonPixels)) fatal("Button artwork could not be read.");
  buttonFrame=frame;
}
void loadCouple(int frame) {
  if(coupleFrame==frame)return;
  File f=SD.open("/forest/snuggles.vcp",FILE_READ);
  if(!header(f,"VCP1",112,96,4) || f.read((uint8_t*)couplePalette,512)!=512 || !f.seek(528+frame*112*96) || f.read(couplePixels,sizeof(couplePixels))!=sizeof(couplePixels)) fatal("Snuggle artwork could not be read.");
  coupleFrame=frame;
}
void canopyBand(int by,int h) {
  auto* pixels=(uint16_t*)stripe.getBuffer();
  for(int y=std::max(by,108);y<std::min(by+h,172);y++)for(int x=0;x<320;x++) {
    uint8_t index=canopyPixels[(y-108)*320+(x+mini.canopyScroll())%320];
    if(index) {uint16_t c=canopyPalette[index];pixels[(y-by)*320+x]=(c>>8)|(c<<8);}
  }
}
void bandLabel(const char* text,int x,int y,int size=1,uint16_t color=CREAM) {
  stripe.setTextSize(size);stripe.setTextColor(color);stripe.setCursor(x,y);stripe.print(text);
}
// Build the complete button pixels off-screen before transferring each stripe.
void button(int x,int y,int w,int h,const char* text,bool selected=false,int skin=-1) {
  int frame=skin<0 ? (selected ? 5 : 4) : skin;loadButton(frame);
  int size=skin>=0 ? 1 : (strlen(text)*12<unsigned(w-8) ? 2 : 1);
  int ty=skin>=0 ? h*65/100 : h*67/100-4*size;
  tft.setClipRect(x,y,w,h);
  for(int by=0;by<h;by+=BAND_H) {
    stripe.fillSprite(INK);auto* pixels=(uint16_t*)stripe.getBuffer();
    for(int yy=0;yy<std::min(BAND_H,h-by);yy++)for(int xx=0;xx<w;xx++) {
      uint8_t index=buttonPixels[((by+yy)*48/h)*80+xx*80/w];
      if(index){uint16_t c=buttonPalette[index];pixels[yy*320+xx]=(c>>8)|(c<<8);}
    }
    bandLabel(text,(w-int(strlen(text))*6*size)/2,ty-by,size);
    stripe.pushSprite(x,y+by);
  }
  tft.clearClipRect();
}
