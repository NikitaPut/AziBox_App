#include "../firmware/src/snake.h"
#include <cassert>
int main(){
 azi::Snake s;s.start(313,0);assert(s.food==313);assert(!s.turn(3));assert(s.turn(0));assert(!s.turn(2));s.step(1);assert(s.cells[0]==287&&s.direction==0);s.step(2);assert(s.cells[0]==262);
 s.start(313,0);s.step(1);assert(s.length==4&&s.score==1&&s.cells[0]==313);for(unsigned i=0;i<s.length;i++)assert(s.food!=s.cells[i]);
 s.start(1,0);for(int i=0;i<13;i++)s.step(2);assert(s.over&&s.paused);
 s.start(1,0);s.tick(2600,1);assert(s.paused&&!s.over&&s.cells[0]==312);
 s.start(1,0);s.paused=true;s.step(2);assert(s.cells[0]==312);
 // Moving into a vacated tail is legal, into a body segment is not.
 s.start(1,0);s.length=4;s.cells[0]=26;s.cells[1]=27;s.cells[2]=52;s.cells[3]=51;s.direction=s.pending=2;s.step(1);assert(!s.over&&s.cells[0]==51);
 s.start(1,0);s.length=4;s.cells[0]=26;s.cells[1]=51;s.cells[2]=52;s.cells[3]=27;s.direction=s.pending=2;s.step(1);assert(s.over);
}
