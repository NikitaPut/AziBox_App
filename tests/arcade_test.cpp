#include "../firmware/src/arcade.h"
#include <cassert>
#include <cstring>
int main(){
 for(int k=0;k<6;k++){
  azi::Arcade g;g.start(azi::Arcade::Kind(k),123,0,350);assert(g.active&&!g.over);uint8_t p[625];g.render(p);bool visible=false;for(auto c:p){assert(c<=10);if(c)visible=true;}assert(visible);
  for(int i=0;i<20&&!g.over;i++){g.input(i%6);g.lastInput=i*100;g.tick(i*100);g.render(p);for(auto c:p)assert(c<=10);}
  uint8_t bytes[2600];unsigned n=g.save(bytes,sizeof(bytes));assert(n>0&&n<2600);azi::Arcade restored;assert(restored.load(bytes,n,5000));assert(restored.kind==g.kind&&restored.score==g.score&&restored.paused);uint8_t q[625];restored.render(q);g.render(p);assert(!memcmp(p,q,625));
  assert(!restored.load(bytes,n-1,6000));bytes[1]=99;assert(!restored.load(bytes,n,6000));
 }
 for(int k=0;k<6;k++){azi::Arcade g;g.start(azi::Arcade::Kind(k),999,0);uint8_t pixels[625],save[2600];for(unsigned i=0;i<10000;i++){if(g.over)g.start(azi::Arcade::Kind(k),i+42,i*100);g.input((i*7+3)%6);g.lastInput=i*100;g.tick(i*100);g.render(pixels);for(auto p:pixels)assert(p<=10);if(i%200==0){unsigned n=g.save(save,sizeof(save));azi::Arcade restored;assert(restored.load(save,n,i*100));}}}
 azi::Arcade t;t.start(azi::Arcade::Tetris,42,0);for(int i=0;i<10&&!t.over;i++)t.input(5);assert(t.over||t.world[19*25+3]||t.world[18*25+3]);
 azi::Arcade s;s.start(azi::Arcade::SnakeGame,1,0);s.tick(2600);assert(s.paused);s.resume(3000);assert(!s.paused);s.input(0);s.tick(3400);assert(s.snake.cells[0]==287);
}
