#pragma once
#include <stdint.h>
#include "melodies.h"
namespace azi {
inline char soundChar(const char* p){
#ifdef ARDUINO
 return pgm_read_byte(p);
#else
 return *p;
#endif
}
struct Note {unsigned hz=0,ms=0;};
class Rtttl {
 const char* cursor=nullptr;unsigned duration=4,octave=6,bpm=63;
 char peek()const{return cursor?soundChar(cursor):0;}
 unsigned number(){unsigned n=0;while(peek()>='0'&&peek()<='9'){n=n*10+peek()-'0';cursor++;if(n>10000){failed=true;return 0;}}return n;}
public:
 bool failed=false;
 bool begin(const char* song){cursor=song;failed=false;duration=4;octave=6;bpm=63;if(!cursor)return false;
  while(peek()&&peek()!=':')cursor++;
  if(!peek())return false;
  cursor++;
  while(peek()&&peek()!=':'){
   char key=peek();cursor++;if(peek()!='=')return false;cursor++;unsigned value=number();
   if(failed)return false;
   if(key=='d'){if(!value||value>64)return false;duration=value;}
   else if(key=='o'){if(value>8)return false;octave=value;}
   else if(key=='b'){if(value<25||value>900)return false;bpm=value;}
   else return false;
   if(peek()==',')cursor++;else if(peek()!=':')return false;
  }
  if(!peek())return false;
  cursor++;return true;
 }
 bool next(Note& note){if(failed||!cursor||!peek())return false;
  unsigned d=duration,o=octave;bool dotted=false;
  if(peek()>='0'&&peek()<='9')d=number();
  if(failed||!d||d>64){failed=true;return false;}
  char ch=peek();if(!ch){failed=true;return false;}cursor++;
  int semitone;switch(ch){case 'c':semitone=0;break;case 'd':semitone=2;break;case 'e':semitone=4;break;case 'f':semitone=5;break;case 'g':semitone=7;break;case 'a':semitone=9;break;case 'b':semitone=11;break;case 'p':semitone=-1;break;default:failed=true;return false;}
  if(peek()=='#'){if(semitone<0||semitone==11){failed=true;return false;}semitone++;cursor++;}
  if(peek()=='.'){dotted=true;cursor++;}
  if(peek()>='0'&&peek()<='9')o=number();
  if(peek()=='.'){if(dotted){failed=true;return false;}dotted=true;cursor++;}
  if(failed||o>8||(peek()!=','&&peek()!=0)){failed=true;return false;}
  if(peek()==',')cursor++;
  static const unsigned frequencies[]={262,277,294,311,330,349,370,392,415,440,466,494};
  note.hz=semitone<0?0:o>=4?frequencies[semitone]<<(o-4):(frequencies[semitone]+(1u<<(3-o)))>>(4-o);
  note.ms=240000u/bpm/d;if(dotted)note.ms+=note.ms/2;
  return true;
 }
};
// Driven by loop(), never delay(). A user action can interrupt a startup tune;
// score feedback cannot interrupt melodies or connection feedback.
class SoundPlayer {
 Rtttl reader;bool active=false,sounding=false,pending=false;unsigned priority=0,hz=0;uint32_t until=0,silenceAt=0;
public:
 bool busy()const{return active;}
 bool play(const char* song,uint32_t now,unsigned importance){if(active&&importance<priority)return false;Rtttl candidate;if(!candidate.begin(song))return false;reader=candidate;active=true;sounding=false;pending=true;until=now;priority=importance;return true;}
 template<class Sink>void tick(uint32_t now,Sink output){
  if(pending){output(0);pending=false;}
  if(!active)return;
  if(sounding&&int32_t(now-silenceAt)>=0){output(0);sounding=false;}
  if(int32_t(now-until)<0)return;
  Note note;if(!reader.next(note)){active=false;output(0);return;}
  hz=note.hz;until=now+note.ms;silenceAt=now+note.ms*9/10;sounding=hz!=0;output(hz);
 }
};
}
