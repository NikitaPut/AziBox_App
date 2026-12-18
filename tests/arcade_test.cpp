#include "../firmware/src/arcade.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <initializer_list>
int main(){
 for(int k=0;k<6;k++){
  azi::Arcade g;g.start(azi::Arcade::Kind(k),123,0,350);assert(g.active&&!g.over);
  struct Guard {uint8_t a=42,p[64]={},b=73;} p,q;
  uint8_t bytes[300];
  for(unsigned i=0;i<10000;i++){
   if(g.over)g.start(azi::Arcade::Kind(k),i+42,i*100,350);
   g.input((i*7+3)%6);g.lastInput=i*100;g.tick(i*100);g.render(p.p);assert(p.a==42&&p.b==73);for(auto c:p.p)assert(c<=10);
   if(i%17==0){unsigned n=g.save(bytes,sizeof(bytes));assert(n==300);azi::Arcade restored;assert(restored.load(bytes,n,i*100));assert(restored.paused&&restored.kind==g.kind&&restored.score==g.score);restored.render(q.p);assert(!memcmp(p.p,q.p,64));assert(q.a==42&&q.b==73);
    uint8_t copy[300];memcpy(copy,bytes,300);for(unsigned at=0;at<300;at++){copy[at]^=1;assert(!restored.load(copy,300,i*100));copy[at]^=1;}assert(!restored.load(bytes,299,i*100));
   }
  }
 }
 azi::Arcade s;s.start(azi::Arcade::SnakeGame,1,0,350);s.input(0);s.input(3);s.tick(700);assert(s.body[0]==19); // fast double turn cannot reverse into neck
 s.tick(3000);assert(s.paused);s.resume(4000);assert(!s.paused);s.stop();assert(!s.active);
 azi::Arcade t;t.start(azi::Arcade::Tetris,42,0,350);memset(t.world+56,2,8);while(t.fits(t.x,t.y+1))t.y++;t.tetrisStep();assert(t.score>=100);
 // Old saved Tetris rotations keep their original occupied cells.
 azi::Arcade old;old.start(azi::Arcade::Tetris,1,0);old.normalizedRotation=false;old.centeredRotation=false;old.piece=0;old.rotation=1;old.x=2;old.y=0;
 uint8_t legacy[300],before[64],after[64];old.render(before);assert(old.save(legacy,300)==300&&legacy[265]==0);azi::Arcade legacyLoaded;assert(legacyLoaded.load(legacy,300,100));legacyLoaded.render(after);assert(!memcmp(before,after,64));
 // Snake wraps in all four directions; hitting its body still ends the game.
 for(unsigned d=0;d<4;d++){azi::Arcade g;g.start(azi::Arcade::SnakeGame,1,0);memset(g.world,0,64);g.dir=g.nextDir=d;
  const uint8_t heads[]={3,31,59,24},tails[]={11,30,51,25},ends[]={59,24,3,31};
  g.body[0]=heads[d];g.body[1]=tails[d];g.body[2]=tails[d]+(d==0?8:d==1?-1:d==2?-8:1);
  g.snakeStep();assert(!g.over&&g.body[0]==ends[d]);}
 azi::Arcade hit;hit.start(azi::Arcade::SnakeGame,1,0);hit.body[0]=31;hit.body[1]=24;hit.body[2]=25;hit.snakeStep();assert(hit.over);
 // Every game is slower, including old app speed choices, and each tick advances at most once.
 for(int k=0;k<6;k++)for(unsigned ms:{200u,350u,500u}){azi::Arcade g;g.start(azi::Arcade::Kind(k),123,0,ms);assert(g.stepMs()>=2*ms);g.lastInput=g.stepMs()-1;g.tick(g.lastInput);assert(g.ticks==0);g.lastInput=g.stepMs();g.tick(g.lastInput);assert(g.ticks==1);g.tick(g.lastInput);assert(g.ticks==1);}
 // Arkanoid holds each position for the entire interval, without speeding up with the score.
 azi::Arcade ball;ball.start(azi::Arcade::Arkanoid,1,0,350);unsigned interval=ball.stepMs();assert(interval==700);ball.score=9999;assert(ball.stepMs()==interval);
 int bx=ball.ballX,by=ball.ballY;ball.lastInput=699;ball.tick(699);assert(ball.ballX==bx&&ball.ballY==by);ball.lastInput=700;ball.tick(700);assert(ball.ballX==bx+1&&ball.ballY==by-1);
 ball.lastInput=2000;unsigned ticks=ball.ticks;ball.tick(2000);assert(ball.ticks==ticks+1);ball.tick(2000);assert(ball.ticks==ticks+1);
 // Rotation near the right edge succeeds by shifting the piece back into the board.
 azi::Arcade turn;turn.start(azi::Arcade::Tetris,1,0);turn.piece=0;turn.rotation=1;turn.x=5;turn.y=0;assert(turn.fits(5,0));turn.input(4);assert(turn.rotation==2&&turn.x==4&&turn.fits(turn.x,turn.y));
 azi::Arcade vertical;vertical.start(azi::Arcade::SnakeGame,1,0);memset(vertical.world,0,64);vertical.dir=vertical.nextDir=0;
 for(int step=0;step<24;step++){vertical.snakeStep();assert(!vertical.over);if(step>=2)for(unsigned j=1;j<vertical.length;j++){assert(vertical.body[j]%8==vertical.body[0]%8);assert((vertical.body[j]/8+7)%8==vertical.body[j-1]/8);}}
 azi::Arcade square;square.start(azi::Arcade::Tetris,1,0);square.piece=1;for(unsigned r=0;r<4;r++){square.rotation=r;assert(square.mask()==0x0066);}
 puts("PASS: six 8x8 games, 60,000 steps, frame bounds, save round-trips and all-byte corruption, heartbeat, snake reversal, Tetris rows");
}
