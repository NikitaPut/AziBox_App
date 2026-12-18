#pragma once
#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "font.h"
#include "layout.h"
// DIN=D2. Default: serpentine rows from top left; adjustable without rewiring.
struct Display {
 Adafruit_NeoPixel leds{64,D2,NEO_GRB+NEO_KHZ800};uint8_t rotation=0;bool serpentine=true,mirrorX=false;
 unsigned physical(unsigned x,unsigned y)const{return azi::matrixIndex(x,y,rotation,serpentine,mirrorX);}
 void begin(){leds.begin();leds.setBrightness(32);leds.clear();leds.show();}
 void brightness(uint8_t value){leds.setBrightness(value);leds.show();}
 void invalidate(){}
 void set(unsigned x,unsigned y,uint32_t c){leds.setPixelColor(physical(x,y),c);}
 void pixels(const uint8_t* p){for(unsigned i=0;i<64;i++)set(i%8,i/8,leds.Color(p[i*3],p[i*3+1],p[i*3+2]));leds.show();}
 void game(const uint8_t* p,const String&,unsigned,bool paused,bool over){static const uint32_t colors[]={0,0x444444,0x00ff40,0xff1030,0xffb000,0xffffff,0x88aaff,0x0080ff,0xa05000,0x80ffb0,0x303040};for(unsigned i=0;i<64;i++)set(i%8,i/8,colors[p[i]<=10?p[i]:0]);if((paused||over)&&millis()%1000<180)set(7,0,over?0xff0000:0xffff00);leds.show();}
 void connectionStatus(){leds.clear();bool blink=millis()%800<400;for(unsigned i=0;i<8;i++){set(i,0,blink?0x0080ff:0);set(i,7,blink?0x0080ff:0);set(0,i,blink?0x0080ff:0);set(7,i,blink?0x0080ff:0);}leds.show();}
 void calibration(){leds.clear();for(unsigned y=0;y<8;y++)set(0,y,0x00ff00);for(unsigned x=0;x<8;x++)set(x,0,0xff0000);for(unsigned x=2;x<8;x++)set(x,4,0xffffff);set(5,2,0xffffff);set(6,3,0xffffff);set(6,5,0xffffff);set(5,6,0xffffff);set(0,0,0xff0000);leds.show();}
 void light(uint8_t r,uint8_t g,uint8_t b){leds.fill(leds.Color(r,g,b));leds.show();}
 void message(const String& text,int offset){leds.clear();int x=8-offset;for(unsigned n=0;n<text.length();){uint8_t ch=text[n++];uint32_t cp=ch;if(ch>=0xc0&&ch<0xe0&&n<text.length())cp=((ch&31)<<6)|(text[n++]&63);else if(ch>=0xe0){cp='?';while(n<text.length()&&(uint8_t(text[n])&0xc0)==0x80)n++;}unsigned idx=cp>=32&&cp<127?cp-32:cp>=0x410&&cp<=0x44f?95+cp-0x410:cp==0x401?159:cp==0x451?160:31;
 for(int j=0;j<8;j++){uint8_t row=pgm_read_byte(&aziFont[idx][j*12/8]);for(int i=0;i<6;i++)if(x+i>=0&&x+i<8&&(row&(1<<(7-i*8/6))))set(x+i,j,0xffb060);}x+=7;}leds.show();}
};
