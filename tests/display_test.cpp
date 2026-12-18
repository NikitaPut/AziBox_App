#include "../firmware/src/display.h"
#include "../firmware/src/arcade.h"
#include <cassert>
#include <cstdio>
#include <cstring>
// Independent coordinate definition of a panel mounted with rotation/reflection.
static unsigned wired(unsigned x,unsigned y,unsigned rotation,bool rows,bool mirror){
 if(mirror)x=7-x;unsigned a=x,b=y;
 switch(rotation){case 1:a=7-y;b=x;break;case 2:a=7-x;b=7-y;break;case 3:a=y;b=7-x;break;}
 return b*8+(rows&&b%2?7-a:a);
}
static void image(const Display& d,uint32_t* out){for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++)out[y*8+x]=d.leds.data[wired(x,y,d.rotation,d.serpentine,d.mirrorX)];}
int main(){unsigned frames=0;
 for(unsigned r=0;r<4;r++)for(bool rows:{false,true})for(bool mirror:{false,true}){
  Display d;d.rotation=r;d.serpentine=rows;d.mirrorX=mirror;bool visited[64]={};uint8_t rgb[192];
  for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++){auto p=d.physical(x,y);assert(p==wired(x,y,r,rows,mirror)&&!visited[p]);visited[p]=true;unsigned i=y*8+x;rgb[i*3]=i+1;rgb[i*3+1]=3;rgb[i*3+2]=5;}
  d.pixels(rgb);uint32_t logical[64];image(d,logical);for(unsigned i=0;i<64;i++)assert(logical[i]==Adafruit_NeoPixel::Color(i+1,3,5));
  d.calibration();image(d,logical);for(unsigned x=0;x<8;x++)assert(logical[x]==0xff0000);for(unsigned y=1;y<8;y++)assert(logical[y*8]==0x00ff00);assert(logical[4*8+7]==0xffffff);
  // Every row of real UTF-8 text scrolls left by exactly one cell, including Cyrillic.
  for(const char* word:{"привет","Привет","АБВГДЕЁ","Hello"}){
   uint32_t previous[64]={};bool lit=false;
   for(int offset=0;offset<65;offset++){d.message(word,offset);image(d,logical);if(offset)for(unsigned y=0;y<8;y++)for(unsigned x=0;x<7;x++)assert(logical[y*8+x]==previous[y*8+x+1]);for(auto c:logical)if(c)lit=true;memcpy(previous,logical,sizeof(previous));frames++;}
   assert(lit);
  }
  // Vertical snake uses the exact same physical mapper as text and drawings.
  azi::Arcade g;g.start(azi::Arcade::SnakeGame,1,0);memset(g.world,0,64);g.body[0]=34;g.body[1]=42;g.body[2]=50;g.dir=g.nextDir=0;
  for(unsigned step=0;step<20;step++){g.snakeStep();uint8_t pixels[64];g.render(pixels);d.game(pixels,"",0,false,false);image(d,logical);unsigned lit=0;for(unsigned i=0;i<64;i++)if(logical[i]){assert(i%8==2);lit++;}assert(lit==3&&!g.over);}
 }
 // Reproduce the user's two-column symptom when zigzag is selected for straight wiring.
 Display wrong;wrong.serpentine=true;wrong.leds.clear();for(unsigned y=0;y<8;y++)wrong.set(2,y,0xffffff);
 for(unsigned y=0;y<8;y++)assert(wrong.leds.data[y*8+(y%2?5:2)]==0xffffff);
 Display straight;straight.serpentine=false;wrong.message("привет",12);straight.message("привет",12);
 for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++)assert(wrong.leds.data[y*8+x]==straight.leds.data[y*8+(y%2?7-x:x)]);
 uint32_t reversed[64];memcpy(reversed,wrong.leds.data,sizeof(reversed));wrong.message("привет",13);
 for(unsigned y=0;y<8;y++)if(y%2){for(unsigned x=1;x<8;x++)assert(wrong.leds.data[y*8+x]==reversed[y*8+x-1]);}else{for(unsigned x=0;x<7;x++)assert(wrong.leds.data[y*8+x]==reversed[y*8+x+1]);}
 puts("PASS: 16 panel orientations, all 64 LEDs, calibration, 4160 real text frames and vertical snake; alternating-row fault reproduced");
}
