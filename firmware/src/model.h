#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace azi {
constexpr size_t side=8, pixels=side*side, frameBytes=pixels*3, hexLength=frameBytes*2, maxFrames=8;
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
 for(unsigned y=0;y<side;y++)for(unsigned x=0;x<side;x++)memcpy(out+(y*side+x)*3,source+((y*16/side)*16+x*16/side)*3,3);
}
inline bool number(const char* s,unsigned low,unsigned high,unsigned &out) {
 if(!s||!*s) return false;
 unsigned v=0;
 for(;*s;s++){if(*s<'0'||*s>'9')return false; unsigned digit=*s-'0';if(v>high/10||(v==high/10&&digit>high%10))return false;v=v*10+digit;}
 if(v<low)return false;
 out=v;
 return true;
}
}
