#pragma once
#include <stdint.h>
namespace azi {
struct Snake {
 uint16_t cells[625]={};unsigned length=3,food=0,score=0;int direction=1,pending=1;
 bool active=false,paused=true,over=false,won=false,turned=false;
 uint32_t lastInput=0,lastTick=0;unsigned speed=350;
 void placeFood(unsigned seed){unsigned start=seed%625;for(unsigned n=0;n<625;n++){unsigned p=(start+n)%625;bool occupied=false;for(unsigned i=0;i<length;i++)if(cells[i]==p){occupied=true;break;}if(!occupied){food=p;return;}}}
 void start(unsigned seed,uint32_t now){length=3;cells[0]=312;cells[1]=311;cells[2]=310;score=0;direction=pending=1;active=true;paused=false;over=won=turned=false;lastInput=lastTick=now;placeFood(seed);}
 bool turn(unsigned d){if(d>3||over||turned||int(d)==(direction+2)%4)return false;pending=d;turned=true;return true;}
 void step(unsigned seed){
  if(!active||paused||over)return;
  direction=pending;turned=false;
  int x=cells[0]%25,y=cells[0]/25;const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};x+=dx[direction];y+=dy[direction];
  if(x<0||x>=25||y<0||y>=25){over=true;paused=true;return;}
  unsigned head=y*25+x;bool eat=head==food;unsigned check=length-(eat?0:1);
  for(unsigned i=0;i<check;i++)if(cells[i]==head){over=true;paused=true;return;}
  if(eat){length++;score++;}
  for(unsigned i=length-1;i>0;i--){cells[i]=cells[i-1];}
  cells[0]=head;
  if(length==625){won=over=paused=true;return;}if(eat)placeFood(seed);
 }
 void tick(uint32_t now,unsigned seed){if(!active||paused||over)return;if(uint32_t(now-lastInput)>2500){paused=true;return;}if(uint32_t(now-lastTick)>=speed){lastTick=now;step(seed);}}
};
}
