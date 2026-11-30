#pragma once
#include <Arduino.h>
#ifdef AZI_TFT
#include <Adafruit_ST7735.h>
#include <qrcode.h>
#include "font.h"
#ifndef AZI_TFT_TAB
#define AZI_TFT_TAB INITR_BLACKTAB
#endif
#endif
struct Display {
#ifdef AZI_TFT
 Adafruit_ST7735 tft=Adafruit_ST7735(D0,D1,D2);
 uint16_t cached[625]={};bool fresh=true;
 void begin(){tft.initR(AZI_TFT_TAB);tft.setRotation(0);tft.setSPISpeed(16000000);tft.fillScreen(0);}
 void invalidate(){fresh=true;}
 void glyph(uint32_t cp,int x,int y,uint16_t color){unsigned idx=cp>=32&&cp<127?cp-32:cp>=0x410&&cp<=0x44f?95+cp-0x410:cp==0x401?159:cp==0x451?160:31;for(int j=0;j<12;j++){uint8_t row=pgm_read_byte(&aziFont[idx][j]);for(int i=0;i<8;i++)if(row&(1<<(7-i)))tft.drawPixel(x+i,y+j,color);}}
 void label(const String& value,int x,int y,uint16_t color=0xffff){for(unsigned n=0;n<value.length();){uint8_t ch=value[n++];uint32_t cp=ch;if(ch>=0xc0&&ch<0xe0&&n<value.length())cp=((ch&31)<<6)|(value[n++]&63);else if(ch>=0xe0){cp='?';while(n<value.length()&&(uint8_t(value[n])&0xc0)==0x80)n++;}if(cp<32)cp=' ';if(x>-8&&x<128)glyph(cp,x,y,color);x+=8;}}
 void qr(const String& code,const String& title,const String& hint){tft.fillScreen(0xffff);QRCode qr;uint8_t bytes[200];unsigned version=code.length()>53?4:3;if(qrcode_initText(&qr,bytes,version,ECC_LOW,code.c_str())!=0){label("QR error",0,50,0);return;}const int scale=3,left=(128-(qr.size+8)*scale)/2;for(unsigned y=0;y<qr.size;y++)for(unsigned x=0;x<qr.size;x++)if(qrcode_getModule(&qr,x,y))tft.fillRect(left+(x+4)*scale,1+(y+4)*scale,scale,scale,0);label(title,0,125,0);label(hint,0,141,0);fresh=true;}
 void connectionStatus(){tft.fillScreen(0);label("Wi-Fi подключён",4,44);label("Ждём приложение",4,66);label("Подождите...",4,90);fresh=true;}
 static uint16_t rgb(uint8_t r,uint8_t g,uint8_t b){return ((r&248)<<8)|((g&252)<<3)|(b>>3);}
 void pixels(const uint8_t* p){for(int i=0;i<625;i++){uint16_t c=rgb(p[i*3],p[i*3+1],p[i*3+2]);if(fresh||cached[i]!=c){tft.fillRect(1+i%25*5,i/25*5,5,5,c);cached[i]=c;}}if(fresh)tft.fillRect(0,125,128,35,0);fresh=false;}
 void game(const uint8_t* p,const String& name,unsigned score,bool paused,bool over){static const uint16_t palette[]={0x0842,0x6b4d,0x4693,0xf9aa,0xff06,0xffff,0xbdf7,0x43ff,0xc3c6,0xa7fc,0x39e7};for(int i=0;i<625;i++){uint16_t c=palette[p[i]<=10?p[i]:0];if(fresh||cached[i]!=c){tft.fillRect(1+i%25*5,i/25*5,5,5,c);cached[i]=c;}}tft.fillRect(0,125,128,35,0);label(name,0,126);label(String(score)+(over?" Конец":paused?" Пауза":""),0,142);fresh=false;}
 void message(const String& value,int offset){tft.fillScreen(0);label(value,128-offset,65);fresh=true;}
 void light(uint8_t r,uint8_t g,uint8_t b){tft.fillScreen(rgb(r,g,b));fresh=true;}
#else
 void begin(){}void invalidate(){}void connectionStatus(){}void qr(const String&,const String&,const String&){}void pixels(const uint8_t*){}void game(const uint8_t*,const String&,unsigned,bool,bool){}void message(const String&,int){}void light(uint8_t,uint8_t,uint8_t){}
#endif
};
