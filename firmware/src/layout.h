#pragma once
namespace azi {
inline unsigned matrixIndex(unsigned x,unsigned y,unsigned rotation,bool serpentine,bool mirrorX){
 if(mirrorX)x=7-x;
 for(unsigned r=0;r<(rotation%4);r++){unsigned a=x;x=7-y;y=a;}
 return y*8+(serpentine&&(y&1)?7-x:x);
}
}
