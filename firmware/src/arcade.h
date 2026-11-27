#pragma once
#include "snake.h"
#include <stdint.h>
#include <string.h>
namespace azi {
// Palette indices: 0 background, 1 wall, 2 player, 3 enemy, 4 prize,
// 5 shot, 6 ladder, 7 base, 8 brick, 9 active block, 10 ghost.
struct Arcade {
 enum Kind {SnakeGame,Tetris,Arkanoid,Air,Tanks,Runner};
 Snake snake;
 uint8_t world[625]={},shots[625]={};
 Kind kind=SnakeGame;bool active=false,paused=true,over=false,won=false;
 unsigned score=0,level=1,speed=350;uint32_t lastInput=0,lastTick=0,rng=1;
 int x=12,y=22,dir=0,ballX=12,ballY=20,vx=1,vy=-1,lives=3,piece=0,rotation=0,enemyX=22,enemyY=1;unsigned ticks=0;
 uint32_t random(){rng=rng*1664525u+1013904223u;return rng;}
 static const char* name(Kind k){const char* names[]={"snake","tetris","arkanoid","air","tanks","runner"};return names[unsigned(k)<6?k:0];}
 static bool parse(const char* s,Kind &k){for(int i=0;i<6;i++)if(!strcmp(s,name(Kind(i)))){k=Kind(i);return true;}return false;}
 bool solid(int px,int py)const{return px<0||px>=25||py<0||py>=25||world[py*25+px]==1||world[py*25+px]==8;}
 static uint16_t shape(int p){const uint16_t a[]={0x000f,0x0066,0x0072,0x0036,0x0063,0x0071,0x0074};return a[p%7];}
 bool block(int px,int py,int rot)const{uint16_t m=shape(piece);for(int i=0;i<rot%4;i++){uint16_t n=0;for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(m&(1u<<(a*4+b)))n|=1u<<(b*4+3-a);m=n;}return m&(1u<<(py*4+px));}
 bool fits(int nx,int ny,int nr)const{for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(block(b,a,nr)&&(nx+b<0||nx+b>=10||ny+a>=20||(ny+a>=0&&world[(ny+a)*25+nx+b])))return false;return true;}
 void spawn(){piece=random()%7;rotation=0;x=3;y=0;if(!fits(x,y,rotation)){over=paused=true;}}
 void start(Kind k,uint32_t seed,uint32_t now,unsigned ms=350){
  kind=k;active=true;paused=over=won=false;score=0;level=1;speed=ms;rng=seed?seed:1;lastInput=lastTick=now;ticks=0;lives=3;dir=0;x=12;y=22;enemyX=22;enemyY=1;ballX=12;ballY=20;vx=1;vy=-1;memset(world,0,sizeof(world));memset(shots,0,sizeof(shots));
  if(k==SnakeGame){snake.start(random(),now);snake.speed=ms;}
  if(k==Tetris)spawn();
  if(k==Arkanoid){for(int j=2;j<7;j++)for(int i=1;i<24;i++)world[j*25+i]=8;}
  if(k==Tanks){x=11;y=22;for(int j=4;j<21;j+=4)for(int i=2;i<23;i++)if(i%5!=0)world[j*25+i]=8;world[24*25+12]=7;}
  if(k==Runner){x=2;y=23;for(int j=6;j<=24;j+=6)for(int i=0;i<25;i++)world[j*25+i]=1;for(int j=4;j<24;j++)if(j%6!=0||j<24)world[j*25+(j<12?4:20)]=6;for(int j=0;j<4;j++){int gy=5+j*6;for(int i=8;i<18;i+=4)world[gy*25+i]=4;}enemyX=22;enemyY=23;}
 }
 void end(bool victory=false){over=paused=true;won=victory;}
 void stop(){active=false;paused=true;snake.active=false;}
 void input(unsigned key){
  if(!active||paused||over)return;
  if(kind==SnakeGame){if(key<4)snake.turn(key);return;}
  if(kind==Tetris){if(key==1||key==3){int nx=x+(key==1?1:-1);if(fits(nx,y,rotation))x=nx;}else if(key==0||key==4){if(fits(x,y,(rotation+1)%4))rotation=(rotation+1)%4;}else if(key==2){if(fits(x,y+1,rotation))y++;}else if(key==5){while(fits(x,y+1,rotation))y++;lockPiece();}return;}
  if(kind==Arkanoid){if(key==3&&x>2)x-=2;if(key==1&&x<22)x+=2;return;}
  const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
  if(kind==Air){if(key<4){x+=dx[key];y+=dy[key];if(x<1)x=1;if(x>23)x=23;if(y<12)y=12;if(y>23)y=23;}if(key==4)shots[(y-1)*25+x]=5;return;}
  if(kind==Tanks){if(key<4){dir=key;int nx=x+dx[key],ny=y+dy[key];if(!solid(nx,ny)&&!(nx==enemyX&&ny==enemyY)&&world[ny*25+nx]!=7){x=nx;y=ny;}}if(key==4){int px=x+dx[dir],py=y+dy[dir];if(px>=0&&px<25&&py>=0&&py<25)shots[py*25+px]=dir+1;}return;}
  if(kind==Runner){int nx=x,ny=y;if(key==1)nx++;if(key==3)nx--;if(key==0&&(world[y*25+x]==6||(y>0&&world[(y-1)*25+x]==6)))ny--;if(key==2&&y<24&&world[(y+1)*25+x]==6)ny++;if(key==4||key==5){int hx=x+(key==4?-1:1),hy=y+1;if(hx>0&&hx<24&&hy<24&&world[hy*25+hx]==1){world[hy*25+hx]=0;shots[hy*25+hx]=12;}}if(nx>=0&&nx<25&&ny>=0&&ny<24&&!solid(nx,ny)){x=nx;y=ny;}}
 }
 void lockPiece(){for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(block(b,a,rotation)&&y+a>=0&&y+a<20)world[(y+a)*25+x+b]=8;
  for(int row=19;row>=0;row--){bool full=true;for(int col=0;col<10;col++)if(!world[row*25+col])full=false;if(full){for(int r=row;r>0;r--)for(int c=0;c<10;c++)world[r*25+c]=world[(r-1)*25+c];for(int c=0;c<10;c++)world[c]=0;score+=100;row++;}}level=score/500+1;spawn();}
 void step(){ticks++;
  if(kind==Tetris){if(fits(x,y+1,rotation))y++;else lockPiece();return;}
  if(kind==Arkanoid){int nx=ballX+vx,ny=ballY+vy;if(nx<0||nx>=25){vx=-vx;nx=ballX+vx;}if(ny<0){vy=1;ny=1;}if(ny>=25){if(--lives==0){end();return;}ballX=x;ballY=20;vy=-1;return;}
   if(world[ny*25+nx]==8){world[ny*25+nx]=0;score+=10;vy=-vy;ny=ballY;}
   if(vy>0&&ny>=22&&ny<=23&&nx>=x-2&&nx<=x+2){vy=-1;ny=21;vx=nx<x?-1:1;}ballX=nx;ballY=ny;bool remains=false;for(int i=0;i<625;i++)if(world[i]==8)remains=true;if(!remains)end(true);return;}
  if(kind==Air){
   for(int j=0;j<25;j++)for(int i=0;i<25;i++)if(shots[j*25+i]==5){shots[j*25+i]=0;if(j>0){if(world[(j-1)*25+i]==3){world[(j-1)*25+i]=0;score+=10;}else shots[(j-1)*25+i]=5;}}
   if(ticks%3==0){for(int j=24;j>=0;j--)for(int i=0;i<25;i++)if(world[j*25+i]==3){world[j*25+i]=0;if(j<24)world[(j+1)*25+i]=3;}world[1+random()%23]=3;}
   for(int j=y-1;j<=y;j++)for(int i=x-1;i<=x+1;i++)if(j>=0&&world[j*25+i]==3){world[j*25+i]=0;if(--lives<=0){lives=0;end();return;}}level=score/100+1;return;}
  if(kind==Tanks){
   uint8_t next[625]={};const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
   for(int i=0;i<625;i++)if(shots[i]){int d=shots[i]-1,px=i%25+dx[d],py=i/25+dy[d];if(px<0||px>=25||py<0||py>=25)continue;int pos=py*25+px;
    if(world[pos]==8){world[pos]=0;continue;}if(world[pos]==7){end();continue;}if(px==enemyX&&py==enemyY){score+=100;enemyX=1+random()%23;enemyY=1;continue;}if(px==x&&py==y){if(--lives<=0){lives=0;end();return;}continue;}next[pos]=shots[i];}
   memcpy(shots,next,625);if(ticks%3==0){int nx=enemyX,ny=enemyY+1;if(ny>23){ny=1;nx=1+random()%23;}if(!solid(nx,ny)){enemyX=nx;enemyY=ny;}else{nx=enemyX+(random()%2?1:-1);if(!solid(nx,enemyY))enemyX=nx;}}
   if(ticks%4==0&&enemyY<24)shots[(enemyY+1)*25+enemyX]=3;
   if(enemyX==x&&enemyY==y){if(--lives<=0){lives=0;end();return;}enemyY=1;}level=score/500+1;return;}
  if(kind==Runner){
   if(world[y*25+x]==4){world[y*25+x]=0;score+=10;}
   if(y<23&&!solid(x,y+1)&&world[y*25+x]!=6&&world[(y+1)*25+x]!=6)y++;
   for(int i=0;i<625;i++)if(shots[i]>0&&--shots[i]==0){world[i]=1;if(i==y*25+x)end();}
   if(ticks%3==0){if(enemyY<23&&!solid(enemyX,enemyY+1)&&world[enemyY*25+enemyX]!=6)enemyY++;else{int nx=enemyX+(x<enemyX?-1:1);if(!solid(nx,enemyY))enemyX=nx;else if(world[enemyY*25+enemyX]==6&&enemyY>0)enemyY--;}}
   if(enemyX==x&&enemyY==y)end();bool gold=false;for(int i=0;i<625;i++)if(world[i]==4)gold=true;if(!gold)end(true);return;}
 }
 void tick(uint32_t now){if(!active||paused||over)return;if(now-lastInput>2500){paused=true;return;}if(kind==SnakeGame){snake.lastInput=now;snake.tick(now,random());score=snake.score;over=snake.over;won=snake.won;paused=snake.paused;return;}unsigned ms=kind==Tetris?speed:(kind==Runner?180:kind==Arkanoid?90:130)*speed/350;if(ms<50)ms=50;if(now-lastTick>=ms){lastTick=now;step();}}
 void pause(){paused=true;snake.paused=true;}
 void resume(uint32_t now){if(!active||over)return;paused=false;lastTick=lastInput=now;snake.paused=false;snake.lastTick=snake.lastInput=now;}
 void render(uint8_t* out)const{
  memset(out,0,625);if(kind==SnakeGame){for(unsigned i=0;i<snake.length;i++)out[snake.cells[i]]=2;out[snake.cells[0]]=9;if(!snake.won)out[snake.food]=4;return;}
  memcpy(out,world,625);
  if(kind==Tetris){for(int j=0;j<20;j++){out[j*25+11]=1;for(int i=0;i<10;i++)out[j*25+i]=world[j*25+i];}for(int a=0;a<4;a++)for(int b=0;b<4;b++)if(block(b,a,rotation)&&x+b>=0&&x+b<10&&y+a>=0&&y+a<20)out[(y+a)*25+x+b]=9;return;}
  if(kind==Arkanoid){for(int i=x-2;i<=x+2;i++)if(i>=0&&i<25)out[22*25+i]=2;out[ballY*25+ballX]=5;return;}
  if(kind==Air){for(int i=x-1;i<=x+1;i++)out[y*25+i]=2;out[(y-1)*25+x]=2;for(int i=0;i<625;i++)if(shots[i])out[i]=5;return;}
  out[y*25+x]=2;out[enemyY*25+enemyX]=3;if(kind==Tanks)for(int i=0;i<625;i++)if(shots[i])out[i]=5;
 }
 // Explicit, versioned portable save. No raw struct or padding is exposed.
 unsigned save(uint8_t* b,unsigned cap)const{
  if(cap<2600)return 0;unsigned n=0;auto byte=[&](unsigned v){b[n++]=v&255;};auto wordValue=[&](unsigned v){byte(v);byte(v>>8);};
  byte(1);byte(kind);byte(over);byte(won);wordValue(score);wordValue(level);wordValue(speed);
  const int values[]={x,y,dir,ballX,ballY,vx+2,vy+2,lives,piece,rotation,enemyX,enemyY};for(int v:values)wordValue(v+16);
  wordValue(ticks);wordValue(rng);wordValue(rng>>16);for(unsigned i=0;i<625;i++)byte(world[i]);for(unsigned i=0;i<625;i++)byte(shots[i]);
  wordValue(snake.length);wordValue(snake.food);byte(snake.direction);byte(snake.pending);byte(snake.turned);wordValue(snake.score);for(unsigned i=0;i<snake.length;i++)wordValue(snake.cells[i]);return n;
 }
 bool load(const uint8_t* b,unsigned size,uint32_t now){
  unsigned n=0;bool valid=true;auto byte=[&]()->unsigned{if(n>=size){valid=false;return 0;}return b[n++];};auto wordValue=[&](){unsigned lo=byte();return lo|(byte()<<8);};
  if(byte()!=1)return false;static Arcade a;unsigned k=byte();if(k>5)return false;a.kind=Kind(k);a.over=byte();a.won=byte();a.score=wordValue();a.level=wordValue();a.speed=wordValue();
  int* values[]={&a.x,&a.y,&a.dir,&a.ballX,&a.ballY,&a.vx,&a.vy,&a.lives,&a.piece,&a.rotation,&a.enemyX,&a.enemyY};for(int* v:values)*v=int(wordValue())-16;a.vx-=2;a.vy-=2;
  a.ticks=wordValue();unsigned lo=wordValue();a.rng=lo|(wordValue()<<16);for(int i=0;i<625;i++){a.world[i]=byte();if(a.world[i]>10)valid=false;}for(int i=0;i<625;i++){a.shots[i]=byte();if(a.shots[i]>12)valid=false;}
  a.snake.length=wordValue();a.snake.food=wordValue();a.snake.direction=byte();a.snake.pending=byte();a.snake.turned=byte();a.snake.score=wordValue();if(a.snake.length<3||a.snake.length>625)return false;for(unsigned i=0;i<a.snake.length;i++){a.snake.cells[i]=wordValue();if(a.snake.cells[i]>=625)valid=false;}
  if(!valid||n!=size||a.x<-3||a.x>=25||a.y<0||a.y>=25||a.dir>3||a.ballX<0||a.ballX>=25||a.ballY<0||a.ballY>=25||a.enemyX<0||a.enemyX>=25||a.enemyY<0||a.enemyY>=25||a.vx<-1||a.vx>1||a.vy<-1||a.vy>1||a.lives<0||a.lives>3||a.piece>6||a.rotation>3||a.speed<100||a.speed>800||a.snake.food>=625||a.snake.direction>3||a.snake.pending>3)return false;
  if(a.kind==Tetris){if(a.x>9||a.y>19||(!a.over&&!a.fits(a.x,a.y,a.rotation)))return false;}else if(a.x<0)return false;
  if(a.kind==Air&&(a.x<1||a.x>23||a.y<12||a.y>23))return false;
  if(a.kind==Runner&&a.y>23)return false;
  if(a.kind==Arkanoid&&(a.x<2||a.x>22))return false;
  if(a.kind==Tanks)for(auto v:a.shots)if(v>4)return false;
  a.active=true;a.paused=true;a.lastInput=a.lastTick=now;a.snake.active=true;a.snake.paused=true;a.snake.over=a.over;a.snake.won=a.won;a.snake.speed=a.speed;a.snake.lastTick=a.snake.lastInput=now;*this=a;return true;
 }
};
}
