#pragma once
#include <stdint.h>
namespace azi {
// Association with Wi-Fi is not proof that either controller is ready.
struct Connection {
 enum QR { Wifi, Connected, Browser, Hidden };
 bool prompting=true,associated=false;
 uint32_t joined=0;
 void observe(uint32_t now,unsigned stations){
  if(stations&&!associated){associated=true;joined=now;}
  if(!stations&&associated)associated=false;
 }
 void open(uint32_t now){prompting=true;joined=now;}
 void claim(){prompting=false;}
 QR mode(uint32_t now)const{
  if(!prompting)return Hidden;
  if(associated)return uint32_t(now-joined)<8000?Connected:Browser;
  return Wifi;
 }
};
}
