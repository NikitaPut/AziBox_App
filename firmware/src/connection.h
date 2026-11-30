#pragma once
#include <stdint.h>
namespace azi {
// Association with Wi-Fi is not proof that either controller is ready.
struct Connection {
 enum QR { App, Wifi, Browser, Hidden };
 bool prompting=true,associated=false;
 uint32_t opened=0,joined=0;
 void observe(uint32_t now,unsigned stations){
  if(stations&&!associated){associated=true;joined=now;}
  if(!stations&&associated){associated=false;opened=now;}
 }
 void open(uint32_t now){prompting=true;opened=now;joined=now;}
 void claim(){prompting=false;}
 QR mode(uint32_t now)const{
  if(!prompting)return Hidden;
  if(associated)return uint32_t(now-joined)<8000?App:Browser;
  return (uint32_t(now-opened)/5500)%2?Wifi:App;
 }
};
}
