#include "../firmware/src/arcade.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <algorithm>
struct Cell {int x,y;};
// Independent coordinate model; never uses Arcade::mask/fits to predict a landing.
static void cells(unsigned piece,unsigned rotation,bool normalized,bool centered,Cell (&out)[4]){
 const Cell shapes[7][4]={{{0,0},{1,0},{2,0},{3,0}},{{0,0},{1,0},{0,1},{1,1}},{{1,0},{0,1},{1,1},{2,1}},{{1,0},{2,0},{0,1},{1,1}},{{0,0},{1,0},{1,1},{2,1}},{{0,0},{0,1},{1,1},{2,1}},{{2,0},{0,1},{1,1},{2,1}}};
 memcpy(out,shapes[piece],sizeof(out));
 if(centered&&piece==0)for(auto& c:out)c.y++;
 if(centered&&piece==1)for(auto& c:out)c.x++;
 int side=centered&&piece!=0?3:4;
 if(!(centered&&piece==1))for(unsigned r=0;r<rotation;r++)for(auto& c:out){int old=c.x;c.x=side-1-c.y;c.y=old;}
 if(normalized&&!centered){int minX=4,minY=4;for(auto c:out){minX=std::min(minX,c.x);minY=std::min(minY,c.y);}for(auto& c:out){c.x-=minX;c.y-=minY;}}
}
static bool fits(const azi::Arcade& g,int x,int y,unsigned r){if(x<0||y<0)return false;Cell shape[4];cells(g.piece,r,g.normalizedRotation,g.centeredRotation,shape);for(auto c:shape){int a=x+c.x,b=y+c.y;if(a<0||a>=8||b<0||b>=8||g.world[b*8+a])return false;}return true;}
static unsigned settle(uint8_t* world,const azi::Arcade& g,int x,int y,unsigned rotation){Cell shape[4];cells(g.piece,rotation,g.normalizedRotation,g.centeredRotation,shape);for(auto c:shape){assert(!world[(y+c.y)*8+x+c.x]);world[(y+c.y)*8+x+c.x]=2+g.piece%6;}
 unsigned rows=0;uint8_t result[64]={};int dest=7;for(int row=7;row>=0;row--){bool full=true;for(int col=0;col<8;col++)if(!world[row*8+col])full=false;if(full)rows++;else memcpy(result+(dest--)*8,world+row*8,8);}memcpy(world,result,64);return rows;
}
int main(){unsigned cases=0,locks=0;uint32_t rng=123;
 for(unsigned style:{0u,1u,2u})for(unsigned pattern=0;pattern<24;pattern++)for(unsigned piece=0;piece<7;piece++)for(unsigned r=0;r<4;r++){
  azi::Arcade base;base.start(azi::Arcade::Tetris,123,10000);base.normalizedRotation=style!=0;base.centeredRotation=style==2;base.piece=piece;base.rotation=r;
  memset(base.world,0,64);if(pattern)for(int y=3;y<8;y++)for(int x=0;x<8;x++){rng=rng*1664525u+1013904223u;if((rng>>24)<100)base.world[y*8+x]=8;}
  for(int y=0;y<8;y++)for(int x=0;x<8;x++)if(fits(base,x,y,r)&&!fits(base,x,y+1,r))for(unsigned action=0;action<6;action++){
   azi::Arcade g=base;g.x=x;g.y=y;int ex=x,ey=y;unsigned er=r;
   if(action==0||action==4){unsigned candidate=(r+1)%4;for(int offset:{0,-1,1,-2,2})if(fits(base,x+offset,y,candidate)){ex=x+offset;er=candidate;break;}}
   else if(action==1||action==3){int nx=x+(action==1?1:-1);if(fits(base,nx,y,r))ex=nx;}
   else if(action==2){if(fits(base,x,y+1,r))ey++;}
   else while(fits(base,ex,ey+1,er))ey++;
   uint8_t expected[64];memcpy(expected,base.world,64);
   g.input(action);cases++;
   if(action==5){unsigned rows=settle(expected,base,ex,ey,er);assert(!memcmp(expected,g.world,64));assert(g.score==rows*100);locks++;}
   else{assert(g.x==ex&&g.y==ey&&g.rotation==er);assert(!memcmp(expected,g.world,64));assert(fits(g,ex,ey,er));
    g.lastInput=10000+g.stepMs();g.tick(g.lastInput);
    if(fits(base,ex,ey+1,er)){assert(g.x==ex&&g.y==ey+1&&g.rotation==er);assert(!memcmp(expected,g.world,64));}
    else{unsigned rows=settle(expected,base,ex,ey,er);assert(!memcmp(expected,g.world,64));assert(g.score==rows*100);locks++;}
   }
  }
 }
 // Clear two rows with a square rotated at the very last moment.
 azi::Arcade rows;rows.start(azi::Arcade::Tetris,1,10000);rows.centeredRotation=false;rows.piece=1;rows.x=2;rows.y=6;
 memset(rows.world+48,8,16);rows.world[50]=rows.world[51]=rows.world[58]=rows.world[59]=0;
 rows.input(4);rows.lastInput=rows.lastTick+rows.stepMs();rows.tick(rows.lastInput);assert(rows.score==200);for(auto c:rows.world)assert(c==0);
 // Four rows clear after a rejected sideways shift at the right edge.
 azi::Arcade four;four.start(azi::Arcade::Tetris,1,10000);four.centeredRotation=false;four.piece=0;four.rotation=1;four.x=7;four.y=4;
 memset(four.world+32,8,32);for(int y=4;y<8;y++)four.world[y*8+7]=0;four.input(3);assert(four.x==7);four.tetrisStep();assert(four.score==400);for(auto c:four.world)assert(c==0);
 // Hard drop must fix immediately even during the first second after boot.
 azi::Arcade drop;drop.start(azi::Arcade::Tetris,1,1);drop.centeredRotation=false;drop.piece=1;drop.input(5);assert(drop.world[6*8+2]&&drop.world[7*8+3]);
 // A command after locking can only move the new piece, never the settled cells.
 uint8_t locked[64];memcpy(locked,drop.world,64);drop.input(1);drop.input(4);assert(!memcmp(locked,drop.world,64));
 // Reject invalid active geometry instead of writing over an existing cell.
 azi::Arcade invalid;invalid.start(azi::Arcade::Tetris,1,0);invalid.piece=1;invalid.x=7;invalid.y=7;uint8_t clean[64]={};invalid.tetrisStep();assert(invalid.over&&!memcmp(invalid.world,clean,64));
 printf("PASS: %u last-moment actions, %u exact landings, all 7 shapes / 4 rotations, legacy saves, walls, uneven stacks, row clearing and immediate hard drop\n",cases,locks);
}
