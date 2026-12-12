// Note sequences recovered verbatim from the user-provided matrixAlfa1.bin.
// SHA256 2d1b5c9778ce844d715e4f81c277d8b23da44281f35ce57364473c701dba70f8
#pragma once
#ifdef ARDUINO
#include <pgmspace.h>
#define AZI_SOUND_FLASH PROGMEM
#else
#define AZI_SOUND_FLASH
#endif
namespace azi {
static const char soundTriple[] AZI_SOUND_FLASH = "s:d=32,o=5,b=100:c,f,f#";
static const char soundDouble[] AZI_SOUND_FLASH = "s:d=32,o=5,b=100:c,f";
static const char soundOff[] AZI_SOUND_FLASH = "scale_down:d=32,o=5,b=100:b,a#,g#,f#,e,d#,c#,c";
static const char soundOn[] AZI_SOUND_FLASH = "scale_up:d=32,o=5,b=100:c,c#,d#,e,f#,g#,a#,b";
static const char tune0[] AZI_SOUND_FLASH = "The Simpsons:d=4,o=5,b=160:c.6,e6,f#6,8a6,g.6,e6,c6,8a,8f#,8f#,8f#,2g";
static const char tune1[] AZI_SOUND_FLASH = "TakeOnMe:d=4,o=4,b=160:8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5,8f#5,8e5,8f#5,8f#5,8f#5,8d5,8p,8b,8p,8e5,8p,8e5,8p,8e5,8g#5,8g#5,8a5,8b5,8a5,8a5,8a5,8e5,8p,8d5,8p,8f#5,8p,8f#5,8p,8f#5,8e5,8e5";
static const char tune2[] AZI_SOUND_FLASH = "Looney:d=4,o=5,b=140:32p,c6,8f6,8e6,8d6,8c6,a.,8c6,8f6,8e6,8d6,8d#6,e.6,8e6,8e6,8c6,8d6,8c6,8e6,8c6,8d6,8a,8c6,8g,8a#,8a,8f";
static const char tune3[] AZI_SOUND_FLASH = "Entertainer:d=4,o=5,b=140:8d,8d#,8e,c6,8e,c6,8e,2c.6,8c6,8d6,8d#6,8e6,8c6,8d6,e6,8b,d6,2c6,p,8d,8d#,8e,c6,8e,c6,8e,2c.6,8p,8a,8g,8f#,8a,8c6,e6,8d6,8c6,8a,2d6";
static const char tune4[] AZI_SOUND_FLASH = "20thCenFox:d=16,o=5,b=140:b,8p,b,b,2b,p,c6,32p,b,32p,c6,32p,b,32p,c6,32p,b,8p,b,b,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,b,32p,g#,32p,a,32p,b,8p,b,b,2b,4p,8e,8g#,8b,1c#6,8f#,8a,8c#6,1e6,8a,8c#6,8e6,1e6,8b,8g#,8a,2b";
static const char tune5[] AZI_SOUND_FLASH = "ducktales:d=4,o=3,b=112:8e6,8e6,16p,16g6,8b6,g#6,p,8e6,8d6,8c6,8d6,8e6,8d6,8c6,8d6,8e6,8e6,16p,16g6,8b6,g#6,p,8e6,8d6,8c6,8d6,8e6,8d6,8c6,8g6,8e6,8e6";
static const char tune6[] AZI_SOUND_FLASH = "smario2:d=4,o=5,b=125:8g,16c,8e,8g.,16c,8e,16g,16c,16e,16g,8b,a,8p,16c,8g,16c,8e,8g.,16c,8e,16g,16c#,16e,16g,8b,a,8p,16b,8c6,16b,8c6,8a.,16c6,8b,16a,8g,16f#,8g,8e.,16c,8d,16e,8f,16e,8f,8b.4,16e,8d.,c";
static const char tune7[] AZI_SOUND_FLASH = "MissionImp:d=16,o=6,b=95:32d,32d#,32d,32d#,32d,32d#,32d,32d#,32d,32d,32d#,32e,32f,32f#,32g,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,g,8p,g,8p,a#,p,c7,p,g,8p,g,8p,f,p,f#,p,a#,g,2d,32p,a#,g,2c#,32p,a#,g,2c,a#5,8c,2p,32p,a#5,g5,2f#,32p,a#5,g5,2f,32p,a#5,g5,2e,d#,8d";
static const char tune8[] AZI_SOUND_FLASH = "StarWars:d=4,o=5,b=45:32p,32f#,32f#,32f#,8b.,8f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32c#6,8b.6,16f#.6,32e6,32d#6,32e6,8c#.6";
static const unsigned melodyCount=9;
inline const char* melody(unsigned index){switch(index){
case 0:return tune0;
case 1:return tune1;
case 2:return tune2;
case 3:return tune3;
case 4:return tune4;
case 5:return tune5;
case 6:return tune6;
case 7:return tune7;
case 8:return tune8;
default:return tune0;}}
static const char soundScore[] AZI_SOUND_FLASH="score:d=32,o=5,b=120:e";
static const char soundConnected[] AZI_SOUND_FLASH="connected:d=16,o=5,b=120:c,e,g";
}
