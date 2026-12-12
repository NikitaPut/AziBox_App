#include "../firmware/src/sound.h"
#include "../firmware/src/controls.h"
#include <cassert>
#include <cstdio>
#include <vector>
int main(){
 azi::Rtttl r;azi::Note n;
 assert(r.begin("test:d=4,o=5,b=120:c,c#.,8p,c.6,8d6."));
 assert(r.next(n)&&n.hz==524&&n.ms==500);assert(r.next(n)&&n.hz==554&&n.ms==750);assert(r.next(n)&&n.hz==0&&n.ms==250);assert(r.next(n)&&n.hz==1048&&n.ms==750);assert(r.next(n)&&n.hz==1176&&n.ms==375);assert(!r.next(n));
 assert(!r.begin("bad"));assert(!r.begin("bad:d=0,o=5,b=120:c"));assert(!r.begin("bad:d=4,o=9,b=120:c"));assert(!r.begin("bad:d=4,o=5,b=0:c"));
 for(unsigned i=0;i<azi::melodyCount;i++){assert(r.begin(azi::melody(i)));unsigned notes=0;while(r.next(n)){assert(n.ms>0&&n.ms<10000&&n.hz<16000);assert(++notes<500);}assert(notes>5);assert(!r.failed);}
 for(auto song:{azi::soundOn,azi::soundOff,azi::soundDouble,azi::soundTriple}){assert(r.begin(song));unsigned notes=0;while(r.next(n))notes++;assert(notes>=2&&!r.failed);}
 azi::SoundPlayer player;std::vector<unsigned> emitted;auto sink=[&](unsigned hz){emitted.push_back(hz);};
 assert(player.play("t:d=4,o=5,b=120:c,d",0,1));player.tick(0,sink);assert(emitted.back()==524);assert(!player.play(azi::soundScore,10,0));player.tick(449,sink);assert(emitted.back()==524);player.tick(450,sink);assert(emitted.back()==0);player.tick(500,sink);assert(emitted.back()==588);player.tick(950,sink);assert(emitted.back()==0);player.tick(1000,sink);assert(!player.busy());
 assert(player.play("t:d=4,o=5,b=120:c",0xffffff00u,1));player.tick(0xffffff00u,sink);player.tick(0x000000c2u,sink);assert(emitted.back()==0);player.tick(0x000000f4u,sink);assert(!player.busy());
 assert(player.play(azi::melody(0),10,1));player.tick(10,sink);assert(player.play(azi::soundOn,20,2));player.tick(20,sink);assert(emitted.back()==524);
 azi::TouchControls c;
 for(unsigned clicks=1;clicks<=5;clicks++){c=azi::TouchControls();unsigned t=0;for(unsigned k=0;k<clicks;k++){assert(c.update(true,t)==0);assert(c.update(true,t+40)==0);assert(c.update(false,t+80)==0);assert(c.update(false,t+120)==0);t+=180;}assert(c.update(false,t+400)==clicks);assert(!c.update(false,t+800));}
 c=azi::TouchControls();c.update(true,0);c.update(true,40);assert(c.update(true,740)==azi::TouchControls::Hold);assert(c.update(true,900)==0);assert(c.update(false,950)==0);assert(c.update(false,990)==0);assert(c.update(false,1500)==0);
 c=azi::TouchControls();c.update(true,0xffffff00u);c.update(true,0xffffff28u);c.update(false,0xffffff50u);c.update(false,0xffffff78u);assert(c.update(false,0x000000d6u)==1);
 c=azi::TouchControls();c.update(true,0);c.update(false,10);assert(!c.update(false,500));
 c=azi::TouchControls();c.update(true,0);c.update(true,40);c.cancel(true,100);assert(!c.update(true,900));assert(!c.update(false,950));assert(!c.update(false,990));assert(!c.update(false,1500));
 puts("PASS: original melodies, RTTTL notes/pauses/dots, invalid input, nonblocking playback, priorities, millis rollover, 1–5 clicks, hold, debounce and pairing cancellation");
}
