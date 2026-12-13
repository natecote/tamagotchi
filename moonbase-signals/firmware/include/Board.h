#pragma once
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <Preferences.h>
#include <algorithm>
#include "MoonGame.h"

// Wiring for the ESP32-2432S028 resistive-touch CYD.
class Display : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341_2 panel;
  lgfx::Bus_SPI bus;
public:
  uint32_t readRegister(uint8_t cmd,uint8_t n) { return panel.readCommand(cmd,0,n); }
  Display() {
    auto b=bus.config(); b.spi_host=VSPI_HOST; b.spi_mode=0;
    b.freq_write=20000000; b.freq_read=4000000; b.spi_3wire=false;
    b.pin_sclk=14; b.pin_mosi=13; b.pin_miso=12; b.pin_dc=2;
    bus.config(b); panel.setBus(&bus);
    auto p=panel.config(); p.pin_cs=15; p.pin_rst=-1; p.pin_busy=-1;
    p.panel_width=p.memory_width=240; p.panel_height=p.memory_height=320; p.offset_x=0; p.offset_y=0;
    p.invert=true; p.rgb_order=false; p.bus_shared=true;
    panel.config(p); setPanel(&panel);
  }
} tft;
constexpr uint16_t INK=0x10c6, CREAM=0xff7a, GOLD=0xff0c;
constexpr int TOUCH_CS=33, TOUCH_CLK=25, TOUCH_MOSI=32, TOUCH_MISO=39, TOUCH_IRQ=36;
void label(const char* txt,int x,int y,int size=1,uint16_t color=CREAM) {
  tft.setTextColor(color); tft.setTextSize(size); tft.setCursor(x,y); tft.print(txt);
}
// 3-point affine touch calibration handles swapped/reversed axes in board variants.
struct Raw { int x,y; bool down; };
struct Calibration { uint32_t magic; float ax,bx,cx,ay,by,cy; uint32_t crc; } cal{};
uint16_t xpt(uint8_t command) {
  digitalWrite(TOUCH_CS,LOW);
  for(int bit=7;bit>=0;bit--) {
    digitalWrite(TOUCH_CLK,LOW); digitalWrite(TOUCH_MOSI,(command>>bit)&1); delayMicroseconds(1);
    digitalWrite(TOUCH_CLK,HIGH); delayMicroseconds(1);
  }
  uint16_t out=0;
  for(int bit=15;bit>=0;bit--) {
    digitalWrite(TOUCH_CLK,LOW); delayMicroseconds(1); digitalWrite(TOUCH_CLK,HIGH);
    out=uint16_t((out<<1)|digitalRead(TOUCH_MISO)); delayMicroseconds(1);
  }
  digitalWrite(TOUCH_CS,HIGH); return (out>>3)&4095;
}
Raw rawTouch() {
  if(digitalRead(TOUCH_IRQ)) return {0,0,false};
  int xs[5],ys[5];
  xpt(0xd0); xpt(0x90); // discard the first conversions after power down
  for(int i=0;i<5;i++) { xs[i]=xpt(0xd0); ys[i]=xpt(0x90); }
  std::sort(xs,xs+5); std::sort(ys,ys+5);
  return {xs[2],ys[2],!digitalRead(TOUCH_IRQ) && xs[2]>20 && xs[2]<4075 && ys[2]>20 && ys[2]<4075};
}
void initTouch() {
  pinMode(TOUCH_CS,OUTPUT); pinMode(TOUCH_CLK,OUTPUT); pinMode(TOUCH_MOSI,OUTPUT);
  pinMode(TOUCH_MISO,INPUT); pinMode(TOUCH_IRQ,INPUT);
  digitalWrite(TOUCH_CS,HIGH); digitalWrite(TOUCH_CLK,HIGH);
}
bool calibrationValid() {
  if(cal.magic!=0x56435437 || cal.crc!=moon::crc32((uint8_t*)&cal,sizeof(cal)-4)) return false;
  return isfinite(cal.ax)&&isfinite(cal.bx)&&isfinite(cal.cx)&&isfinite(cal.ay)&&isfinite(cal.by)&&isfinite(cal.cy)
    && fabsf(cal.ax*cal.by-cal.bx*cal.ay)>0.0001f;
}
void waitRelease() {
  uint32_t released=0;
  for(;;) {
    bool down=rawTouch().down;
    if(down) released=0; else if(!released) released=millis();
    if(released && millis()-released>100) return;
    delay(10);
  }
}
Raw captureTarget(int x,int y,int number) {
  Serial.printf("Calibration target %d at %d,%d\n",number,x,y);
  waitRelease(); tft.fillScreen(INK);
  label("Touch calibration",50,7,2); label("Press and hold each cross",70,225);
  tft.drawCircle(x,y,11,GOLD); tft.drawFastHLine(x-16,y,33,CREAM); tft.drawFastVLine(x,y-16,33,CREAM);
  char n[8]; snprintf(n,sizeof(n),"%d/4",number); label(n,290,27,1);
  for(;;) {
    Raw a=rawTouch(); if(a.down) {
      delay(90); Raw b=rawTouch();
      if(b.down && abs(a.x-b.x)<90 && abs(a.y-b.y)<90) { waitRelease(); return b; }
    }
    delay(10);
  }
}
void calibrate() {
  for(;;) {
    const int sx[3]={24,296,160}, sy[3]={40,40,204};
    Raw r[3]; for(int i=0;i<3;i++) r[i]=captureTarget(sx[i],sy[i],i+1);
    float x1=r[0].x,y1=r[0].y,x2=r[1].x,y2=r[1].y,x3=r[2].x,y3=r[2].y;
    float d=x1*(y2-y3)+x2*(y3-y1)+x3*(y1-y2); if(fabsf(d)<10000) continue;
    auto fit=[&](const int* s,float& a,float& b,float& c) {
      a=(s[0]*(y2-y3)+s[1]*(y3-y1)+s[2]*(y1-y2))/d;
      b=(s[0]*(x3-x2)+s[1]*(x1-x3)+s[2]*(x2-x1))/d;
      c=(s[0]*(x2*y3-x3*y2)+s[1]*(x3*y1-x1*y3)+s[2]*(x1*y2-x2*y1))/d;
    };
    fit(sx,cal.ax,cal.bx,cal.cx); fit(sy,cal.ay,cal.by,cal.cy);
    Raw check=captureTarget(160,120,4);
    if(fabsf(cal.ax*check.x+cal.bx*check.y+cal.cx-160)>15 || fabsf(cal.ay*check.x+cal.by*check.y+cal.cy-120)>15) {
      tft.fillScreen(INK); label("Let's try those crosses again",10,110); delay(1500); continue;
    }
    cal.magic=0x56435437; cal.crc=moon::crc32((uint8_t*)&cal,sizeof(cal)-4);
    Preferences prefs; if(prefs.begin("moon-touch",false)) { prefs.putBytes("cal",&cal,sizeof(cal)); prefs.end(); }
    break;
  }
}
bool readTap(int& x, int& y) {
  static uint32_t first=0, last=0;
  static bool pressed=false;
  static int tx=0, ty=0;
  auto raw=rawTouch(); const uint32_t now=millis();
  if(raw.down) {
    if(!pressed) { pressed=true; first=now; }
    tx=constrain(lroundf(cal.ax*raw.x+cal.bx*raw.y+cal.cx),0l,319l);
    ty=constrain(lroundf(cal.ay*raw.x+cal.by*raw.y+cal.cy),0l,239l);
    last=now;
  } else if(pressed && now-last>=55) {
    pressed=false;
    if(last-first>=18) { x=tx; y=ty; return true; }
  }
  return false;
}
