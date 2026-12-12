#pragma once
#include <stdint.h>
namespace azi {
// Gather tap groups without blocking. Pairing owns the sensor while pending.
struct TouchControls {
 enum {Hold=6};
 bool raw=false,stable=false,held=false,blocked=false;
 unsigned clicks=0;uint32_t changedAt=0,pressedAt=0,releasedAt=0;
 void cancel(bool down,uint32_t now){raw=stable=down;held=false;blocked=down;clicks=0;changedAt=pressedAt=releasedAt=now;}
 unsigned update(bool down,uint32_t now){
  if(down!=raw){raw=down;changedAt=now;}
  if(raw!=stable&&uint32_t(now-changedAt)>=30){stable=raw;if(stable){pressedAt=now;held=false;}else{if(!held&&!blocked&&clicks<5)clicks++;blocked=false;held=false;releasedAt=now;}}
  if(stable&&!blocked&&!held&&uint32_t(now-pressedAt)>=700){held=true;clicks=0;return Hold;}
  if(!stable&&clicks&&uint32_t(now-releasedAt)>=350){unsigned result=clicks;clicks=0;return result;}
  return 0;
 }
};
}
