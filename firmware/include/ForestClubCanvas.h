#pragma once
// Included after the existing display, asset and stripe helpers in main.cpp.
struct ForestClubCanvas {
  int y;
  int height;
  bool crosses(int top,int rows) const { return rows>0 && top<y+height && top+rows>y; }

  void fill(int x,int top,int w,int h,uint16_t color) {
    if(crosses(top,h))stripe.fillRect(x,top-y,w,h,color);
  }
  void rect(int x,int top,int w,int h,uint16_t color) {
    if(crosses(top,h))stripe.drawRect(x,top-y,w,h,color);
  }
  void round(int x,int top,int w,int h,int radius,uint16_t color) {
    if(crosses(top,h))stripe.fillRoundRect(x,top-y,w,h,radius,color);
  }
  void line(int x1,int y1,int x2,int y2,uint16_t color) {
    if(crosses(std::min(y1,y2),abs(y1-y2)+1))stripe.drawLine(x1,y1-y,x2,y2-y,color);
  }
  void circle(int x,int top,int radius,uint16_t color) {
    if(crosses(top-radius,2*radius+1))stripe.fillCircle(x,top-y,radius,color);
  }
  void text(int x,int top,const char* value,uint16_t color,int size=1) {
    if(crosses(top,8*size))bandLabel(value,x,top-y,size,color);
  }
  void icon(int id,int x,int top) {
    if(id>=0 && id<12 && crosses(top,32))
      blitBand(clubIcons+id*1024,clubPalette,32,32,x,top,y,height);
  }
  void owl(int centerX,int footY,bool flying,bool flip=false) {
    if(!crosses(footY-80,96))return;
    // One prepared flying frame for the whole render, no SD reads per stripe.
    if(flying) {
      blitBand(owlPixels,owlPalette,FRAME_W,FRAME_H,centerX-56,footY-80,y,height,flip);
    } else {
      // Preserve a clear perched silhouette if a game shows a landing.
      blitBand(clubPerchedPixels,clubPerchedPalette,FRAME_W,FRAME_H,centerX-56,footY-80,y,height,flip);
    }
  }
  void forest(int camera) {
    camera=Game::clamp(camera,0,worldWidth-320);
    if(!crosses(20,SCENE_H))return;
    ensureWorld(camera);
    int first=std::max(y,20),last=std::min(y+height,20+SCENE_H);
    auto* out=reinterpret_cast<uint16_t*>(stripe.getBuffer());
    for(int row=first;row<last;row++) {
      const uint8_t* src=background+(row-20)*BG_CACHE_W+camera-bgOrigin;
      for(int x=0;x<320;x++){
        uint16_t c=bgPalette[src[x]];
        out[(row-y)*320+x]=(c>>8)|(c<<8);
      }
    }
  }
  void canopy(int scroll,int topY) {
    if(!crosses(topY,64))return;
    auto* out=reinterpret_cast<uint16_t*>(stripe.getBuffer());
    scroll=(scroll%320+320)%320;
    const int first=std::max(y,topY),last=std::min(y+height,topY+64);
    for(int row=first;row<last;row++) for(int x=0;x<320;x++){
      uint8_t id=canopyPixels[(row-topY)*320+(x+scroll)%320];
      if(id) {
        uint16_t c=canopyPalette[id];
        out[(row-y)*320+x]=(c>>8)|(c<<8);
      }
    }
  }
  void bird(int species,int screenX,int centerY,bool flip) {
    if(species<0 || species>=3 || !crosses(centerY-32,64))return;
    SpriteArt* birds[]={&birdArt,&friendArt,&femaleArt};
    auto& bird=*birds[species];
    blitBand(bird.pixels,bird.palette,64,64,screenX-32,centerY-32,y,height,flip);
  }
};
