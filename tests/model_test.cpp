#include "../firmware/src/model.h"
#include <cassert>
#include <string>
#include <array>
int main(){
 uint8_t old[768];memset(old,42,sizeof(old));uint8_t upgraded[azi::frameBytes];azi::upgradeLegacy(old,upgraded);for(auto v:upgraded)assert(v==42);assert(azi::side==8&&azi::frameBytes==192);
 std::array<uint8_t,azi::frameBytes> frame{};frame.fill(42);
 std::string hex(azi::hexLength,'f');assert(azi::decode(hex.c_str(),hex.size(),frame.data()));for(auto b:frame)assert(b==255);
 hex[100]='z';assert(!azi::decode(hex.c_str(),hex.size(),frame.data()));for(auto b:frame)assert(b==255);
 assert(!azi::decode("00",2,frame.data()));unsigned n=0;
 assert(!azi::number("-1",0,7,n));assert(!azi::number("8",0,7,n));assert(!azi::number("",0,7,n));assert(!azi::number("99999999999999999999",0,7,n));
 assert(!azi::number("4294967297",1,2000000000,n));
 assert(azi::number("7",0,7,n)&&n==7);assert(!azi::number("99",100,2000,n));assert(azi::number("100",100,2000,n));
}
