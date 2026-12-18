#include "../firmware/src/arcade.h"
#include "../firmware/src/display.h"
#include <cassert>
#include <cstdio>
#include <cstring>
int main(){
 for(int kind=0;kind<6;kind++){
  azi::Arcade g;g.start(azi::Arcade::Kind(kind),1,0);memset(g.world,0,64);g.x=3;g.y=4;
  if(kind==azi::Arcade::SnakeGame){g.body[0]=35;g.body[1]=43;g.body[2]=51;g.dir=g.nextDir=0;g.input(1);g.snakeStep();assert(g.body[0]==36);g.input(0);g.snakeStep();g.input(3);g.snakeStep();assert(g.body[0]%8==3);}
  else{g.input(1);assert(g.x==4);g.input(3);assert(g.x==3);}
 }
 for(unsigned rotation=0;rotation<4;rotation++)for(bool rows:{false,true})for(bool mirror:{false,true}){
  Display d;d.rotation=rotation;d.serpentine=rows;d.mirrorX=mirror;
  azi::Arcade g;g.start(azi::Arcade::Arkanoid,1,0);uint8_t before[64],after[64];g.render(before);g.input(1);g.render(after);
  assert(before[58]==2&&before[61]==0&&after[58]==0&&after[61]==2);
  d.game(after,"",0,false,false);
  for(unsigned x=0;x<8;x++)assert((d.leds.data[d.physical(x,7)]==0x00ff40)==(x>=3&&x<=5));
 }
 puts("PASS: all six firmware direction handlers, right increases X / left decreases X; Arkanoid paddle and all 16 configured panel orientations");
}
