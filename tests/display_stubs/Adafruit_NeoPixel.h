#pragma once
#include <cstdint>
#define NEO_GRB 0
#define NEO_KHZ800 0
struct Adafruit_NeoPixel{
 uint32_t data[64]={};
 Adafruit_NeoPixel(unsigned,unsigned,unsigned){}
 void begin(){} void show(){} void setBrightness(unsigned){}
 static uint32_t Color(uint8_t r,uint8_t g,uint8_t b){return (uint32_t(r)<<16)|(uint32_t(g)<<8)|b;}
 void clear(){for(auto& c:data)c=0;}void fill(uint32_t c){for(auto& v:data)v=c;}
 void setPixelColor(unsigned i,uint32_t c){if(i<64)data[i]=c;}
};
