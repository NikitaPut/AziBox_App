#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace azi {
constexpr size_t side=25, pixels=side*side, frameBytes=pixels*3, hexLength=frameBytes*2, maxFrames=8;
inline int nibble(char c) {
 if(c>='0'&&c<='9') return c-'0';
 if(c>='a'&&c<='f') return c-'a'+10;
 if(c>='A'&&c<='F') return c-'A'+10;
 return -1;
}
inline bool decode(const char* s,size_t len,uint8_t* out) {
 if(len!=hexLength) return false;
 // Validate before changing the previous frame.
 for(size_t i=0;i<len;i++) if(nibble(s[i])<0) return false;
 for(size_t i=0;i<frameBytes;i++) out[i]=(nibble(s[2*i])<<4)|nibble(s[2*i+1]);
 return true;
}
inline void upgradeLegacy(const uint8_t* source,uint8_t* out){
 memset(out,0,frameBytes);
 for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++)memcpy(out+((y+4)*side+x+4)*3,source+(y*16+x)*3,3);
}
inline bool number(const char* s,unsigned low,unsigned high,unsigned &out) {
 if(!s||!*s) return false;
 unsigned v=0;
 for(;*s;s++){if(*s<'0'||*s>'9')return false; v=v*10+(*s-'0');if(v>high)return false;}
 if(v<low)return false;
 out=v;
 return true;
}
}
