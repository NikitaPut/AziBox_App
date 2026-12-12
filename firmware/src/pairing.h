#pragma once
#include <stdint.h>
namespace azi {
struct PairingWindow {
 uint32_t nonce=0,started=0,touchSince=0;bool tracking=false;bool pending=false,confirmed=false,armed=false;
 bool expired(uint32_t now) const {return uint32_t(now-started)>=45000;}
 bool start(uint32_t token,uint32_t now,bool touched){if((pending||confirmed)&&!expired(now))return false;nonce=token?token:1;started=now;pending=true;confirmed=false;tracking=false;armed=!touched;return true;}
 void observe(uint32_t now,bool touched){if(!pending)return;if(expired(now)){pending=false;confirmed=false;return;}if(!touched){armed=true;tracking=false;}else if(armed){if(!tracking){tracking=true;touchSince=now;}else if(uint32_t(now-touchSince)>=35){confirmed=true;pending=false;}}}
 bool matches(uint32_t token,uint32_t now)const{return token&&token==nonce&&!expired(now);}
};
}
