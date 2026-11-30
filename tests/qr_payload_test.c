#include <assert.h>
#include <string.h>
#include "qrcode.h"
int main(void){
 const char* codes[]={"azibox://ffffffff/0123456789abcdef01234567","WIFI:T:WPA;S:AziBox-ffffffff;P:0123456789abcdef01234567;;","http://192.168.4.1/#0123456789abcdef01234567"};
 for(unsigned i=0;i<3;i++){uint8_t buffer[200];QRCode q;unsigned v=strlen(codes[i])>53?4:3;assert(qrcode_getBufferSize(v)<=sizeof(buffer));assert(qrcode_initText(&q,buffer,v,ECC_LOW,codes[i])==0);assert((q.size+8)*3<=128);assert(1+(q.size+8)*3<=125);}
}
