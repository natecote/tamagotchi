#include "Board.h"
#include "MoonUi.h"
#include <SPI.h>
#include <SD.h>
#include <esp_system.h>

namespace {
constexpr int BandHeight=24;
constexpr int BackgroundWidth=320;
constexpr int SpriteWidth=moon::ActorWidth, SpriteHeight=moon::ActorHeight;
constexpr unsigned ArtHeader=12;
constexpr uint16_t SpriteKey=0xf81f;
constexpr lgfx::swap565_t DisplaySpriteKey(lgfx::getSwap16(SpriteKey));
constexpr const char* Backgrounds[]={"/moon/moon-home.m565","/moon/crystal-ridge.m565",
                                    "/moon/starfruit.m565","/moon/sleeping-pod.m565",
                                    "/moon/ridge-discovery.m565"};
static_assert(sizeof(Backgrounds)/sizeof(*Backgrounds)==moon::BackdropCount,"Missing scene path");
constexpr const char* Characters[]={"/moon/alien-baby.m565","/moon/alien-grown.m565",
                                    "/moon/alien-friend.m565","/moon/moonbot.m565"};
const char* SaveKeys[]={"a","b"};

SPIClass sdBus(HSPI);
lgfx::LGFX_Sprite band(&tft);
moon::Session session;
lgfx::swap565_t* spritePixels[4]={};
lgfx::rgb565_t sceneStrip[BackgroundWidth*BandHeight];
Preferences storage;
bool storageReady=false;
uint32_t sequence=0;

[[noreturn]] void stopWithMessage(const char* message, const char* help) {
  Serial.printf("BOOT STOP: %s\n",message);
  tft.fillScreen(INK);
  label("Moonbase Signals",57,36,2);
  label(message,14,88);
  label(help,14,116);
  label("Power off before changing the card.",14,187);
  while (true) delay(100);
}

bool validArt(File& file,const char* magic,unsigned width,unsigned height) {
  uint8_t header[ArtHeader];
  if(!file || file.size()!=ArtHeader+width*height*2 ||
     file.read(header,ArtHeader)!=ArtHeader || memcmp(header,magic,4) ||
     unsigned(header[4]+(header[5]<<8))!=width ||
     unsigned(header[6]+(header[7]<<8))!=height) return false;
  uint32_t crc=0xffffffffu;
  uint8_t data[512];
  while(file.available()) {
    const int count=file.read(data,sizeof(data));
    if(count<=0) return false;
    for(int i=0;i<count;i++) {
      crc ^= data[i];
      for (int bit=0;bit<8;bit++) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    }
    yield();
  }
  return ~crc==moon::read32(header+8) && file.seek(ArtHeader);
}

void drawSpritePixels(int x,int y,int width,int height,const lgfx::swap565_t* pixels) {
  band.pushImage(x,y,width,height,pixels,DisplaySpriteKey);
}

bool checkSpriteTransparency(const lgfx::swap565_t* pixels) {
  // Read back the actual display buffer after drawing each sprite. Transparent
  // pixels must preserve the background, and opaque pixels must keep their color.
  constexpr uint16_t background=0x09aa;
  constexpr uint16_t nativeBackground=lgfx::getSwap16(background);
  lgfx::swap565_t actual[SpriteWidth];
  for(int first=0;first<SpriteHeight;first+=BandHeight) {
    const int height=std::min(BandHeight,SpriteHeight-first);
    band.fillRect(0,0,SpriteWidth,height,background);
    drawSpritePixels(0,0,SpriteWidth,height,pixels+first*SpriteWidth);
    for(int row=0;row<height;row++) {
      band.readRect(0,row,SpriteWidth,1,actual);
      for(int x=0;x<SpriteWidth;x++) {
        const uint16_t source=pixels[(first+row)*SpriteWidth+x].raw;
        if(actual[x].raw!=(source==DisplaySpriteKey.raw?nativeBackground:source)) return false;
      }
    }
  }
  return true;
}

void loadArt() {
  for(const auto path:Backgrounds) {
    File file=SD.open(path);
    if(!validArt(file,"MBG1",320,240))
      stopWithMessage("A moon landscape is missing or damaged.","Copy the supplied moon folder to the card.");
  }
  for(unsigned i=0;i<4;i++) {
    File file=SD.open(Characters[i]);
    if(!validArt(file,"MSP1",SpriteWidth,SpriteHeight))
      stopWithMessage("A character is missing or damaged.","Copy the supplied moon folder to the card.");
    const unsigned bytes=SpriteWidth*SpriteHeight*2;
    spritePixels[i]=static_cast<lgfx::swap565_t*>(malloc(bytes));
    if(!spritePixels[i] || file.read(reinterpret_cast<uint8_t*>(spritePixels[i]),bytes)!=bytes)
      stopWithMessage("Cannot load the character art.","Restart the screen and check the microSD.");
    // The card uses little-endian RGB565. Use the sprite buffer's native format
    // for both the pixels and the transparent key before calling pushImage.
    unsigned transparent=0;
    for(unsigned pixel=0;pixel<SpriteWidth*SpriteHeight;pixel++) {
      auto& color=spritePixels[i][pixel];
      if(color.raw==SpriteKey) ++transparent;
      color.raw=lgfx::getSwap16(color.raw);
    }
    if(transparent==0 || transparent==SpriteWidth*SpriteHeight)
      stopWithMessage("Invalid character transparency.","Copy the supplied moon folder to the card.");
    if(!checkSpriteTransparency(spritePixels[i])) {
      Serial.printf("Sprite draw check failed: %s\n",Characters[i]);
      stopWithMessage("Sprite transparency check failed.","Reinstall the Moonbase firmware.");
    }
    Serial.printf("Sprite draw verified: %s (%u transparent pixels)\n",Characters[i],transparent);
  }
  Serial.println("Moon artwork validated: 5 scenes and 4 sprites");
}

bool loadSlot(unsigned slot,moon::Progress& progress,uint32_t& revision) {
  if(!storageReady) return false;
  uint8_t data[moon::SaveBytes];
  const size_t size=storage.getBytesLength(SaveKeys[slot]);
  return (size==moon::SaveBytes || size==moon::BranchSaveBytes || size==moon::LegacySaveBytes) &&
         storage.getBytes(SaveKeys[slot],data,size)==size &&
         moon::decode(data,size,progress,revision);
}

bool commitSave() {
  if(!storageReady) return false;
  uint8_t data[moon::SaveBytes];
  const uint32_t next=sequence+1;
  moon::encode(session.save,next,data);
  if(storage.putBytes(SaveKeys[next&1],data,sizeof(data))!=sizeof(data)) return false;
  sequence=next;
  return true;
}

void loadGame() {
  session.save=moon::Progress::start(esp_random());
  storageReady=storage.begin("moon-progress",false);
  moon::Progress a,b;
  uint32_t sa=0,sb=0;
  const bool va=loadSlot(0,a,sa), vb=loadSlot(1,b,sb);
  if(va||vb) {
    if(vb && (!va || moon::newer(sb,sa))) { session.save=b; sequence=sb; }
    else { session.save=a; sequence=sa; }
    session.speak("Sprout","You made it back!","Any new signals on the board?");
  } else if(storageReady && (storage.isKey("a") || storage.isKey("b"))) {
    // Keep failed records available for recovery instead of writing over them.
    storageReady=false;
  } else session.storageError=!commitSave();
  if(!storageReady) session.storageError=true;
}

struct Canvas {
  int top;
  File& scene;
  bool& failed;
  bool visible(int y,int h) const { return y<top+BandHeight && y+h>top; }

  void fill(int x,int y,int w,int h,uint16_t color) {
    if(visible(y,h)) band.fillRect(x,y-top,w,h,color);
  }
  void rect(int x,int y,int w,int h,uint16_t color) {
    if(visible(y,h)) band.drawRect(x,y-top,w,h,color);
  }
  void round(int x,int y,int w,int h,int radius,uint16_t color) {
    if(visible(y,h)) band.fillRoundRect(x,y-top,w,h,radius,color);
  }
  void shade(int x,int y,int w,int h,uint8_t alpha,uint16_t color) {
    if(visible(y,h)) band.fillRectAlpha(x,y-top,w,h,alpha,color);
  }
  void circle(int x,int y,int r,uint16_t color) {
    if(visible(y-r,2*r+1)) band.fillCircle(x,y-top,r,color);
  }
  void line(int x,int y,int x2,int y2,uint16_t color) {
    if(visible(std::min(y,y2),abs(y-y2)+1)) band.drawLine(x,y-top,x2,y2-top,color);
  }
  void text(int x,int y,const char* s,uint16_t color,int size=1) {
    if(!visible(y,size*8)) return;
    band.setTextSize(size);
    band.setTextColor(color);
    band.setCursor(x,y-top);
    band.print(s);
  }
  void backdrop(unsigned) {
    if(!scene || !scene.seek(ArtHeader+uint32_t(top)*BackgroundWidth*2) ||
       scene.read(reinterpret_cast<uint8_t*>(sceneStrip),sizeof(sceneStrip))!=sizeof(sceneStrip)) {
      failed=true;
      return;
    }
    band.pushImage(0,0,BackgroundWidth,BandHeight,sceneStrip);
  }
  void sprite(unsigned id,int x,int y) {
    if(id>=4 || !visible(y,SpriteHeight)) return;
    const int start=std::max(0,top-y);
    const int end=std::min(SpriteHeight,top+BandHeight-y);
    drawSpritePixels(x,y+start-top,SpriteWidth,end-start,spritePixels[id]+start*SpriteWidth);
  }
};

void render() {
  File scene;
  if(session.page==moon::Page::Home) scene=SD.open(Backgrounds[session.save.site()%2?moon::RidgeArt:moon::HabitatArt]);
  else if(session.page==moon::Page::Chat) scene=SD.open(Backgrounds[moon::HabitatArt]);
  else if(session.page==moon::Page::CareScene) scene=SD.open(Backgrounds[session.napping?moon::NapArt:moon::FeedArt]);
  else if(session.page==moon::Page::Outcome && session.save.site()==1) scene=SD.open(Backgrounds[moon::DiscoveryArt]);
  bool failed=false;
  // Leave the meters and action controls on screen during habitat animation.
  const int first=session.dirty?0:(session.page==moon::Page::Home?BandHeight*2:48);
  const int last=session.dirty?240:(session.page==moon::Page::Home?BandHeight*8:216);
  for(int y=first;y<last;y+=BandHeight) {
    Canvas canvas{y,scene,failed};
    moon::draw(canvas,session);
    if(failed) stopWithMessage("Lost access to moon artwork.","Power off and reseat the microSD.");
    band.pushSprite(0,y);
  }
  session.dirty=false;
  session.motionDirty=false;
}
}

void setup() {
  Serial.begin(115200);
  pinMode(21,OUTPUT);
  digitalWrite(21,LOW);
  for(int pin:{4,16,17}) { pinMode(pin,OUTPUT); digitalWrite(pin,HIGH); }
  tft.init();
  tft.setRotation(7);
  tft.setTextWrap(false);
  digitalWrite(21,HIGH);
  tft.fillScreen(INK);
  label("Moonbase Signals",63,62,2);
  label("Opening the habitat...",89,109);
  initTouch();
  {
    Preferences touch;
    if(touch.begin("moon-touch",true)) {
      touch.getBytes("cal",&cal,sizeof(cal));
      touch.end();
    }
    if(!calibrationValid() && touch.begin("forest-touch",true)) {
      touch.getBytes("cal",&cal,sizeof(cal));
      touch.end();
    }
  }
  const bool held=rawTouch().down;
  if(held || !calibrationValid()) calibrate();
  band.setColorDepth(16);
  band.setPsram(false);
  if(!band.createSprite(320,BandHeight)) stopWithMessage("Unable to start the display buffer.","Restart the screen and try again.");
  band.setTextWrap(false);
  pinMode(5,OUTPUT);
  digitalWrite(5,HIGH);
  sdBus.begin(18,19,23,5);
  Serial.println("Mounting Moonbase microSD");
  bool mounted=false;
  for(uint32_t rate:{20000000u,10000000u,4000000u}) {
    delay(250);
    if(SD.begin(5,sdBus,rate,"/sd",5,false)) { mounted=true; break; }
    SD.end();
  }
  if(!mounted) stopWithMessage("The microSD could not be read.","Try a FAT32 card with the moon folder.");
  loadArt();
  loadGame();
  render();
  Serial.printf("Moonbase Signals ready, %dx%d, %lu bytes free\n",tft.width(),tft.height(),
                static_cast<unsigned long>(ESP.getFreeHeap()));
}

void loop() {
  static uint32_t time=millis(), autoSaved=time;
  const uint32_t now=millis();
  session.tick(now-time);
  time=now;
  int x,y;
  if(readTap(x,y)) session.tap(x,y);
  if(session.writeRequested || now-autoSaved>=60000) {
    const bool failed=!commitSave();
    if(failed!=session.storageError) session.dirty=true;
    session.storageError=failed;
    session.writeRequested=false;
    autoSaved=now;
  }
  if(session.dirty || session.motionDirty) render();
  delay(5);
}
