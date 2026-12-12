#include "../firmware/src/arcade.h"
#include <cassert>
#include <cstring>
#include <cstdio>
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
 azi::Arcade s;s.start(azi::Arcade::SnakeGame,1,0,350);s.input(0);s.input(3);s.tick(350);assert(s.body[0]==19); // fast double turn cannot reverse into neck
 s.tick(3000);assert(s.paused);s.resume(4000);assert(!s.paused);s.stop();assert(!s.active);
 azi::Arcade t;t.start(azi::Arcade::Tetris,42,0,350);memset(t.world+56,2,8);while(t.fits(t.x,t.y+1))t.y++;t.tetrisStep();assert(t.score>=100);
 puts("PASS: six 8x8 games, 60,000 steps, frame bounds, save round-trips and all-byte corruption, heartbeat, snake reversal, Tetris rows");
}
