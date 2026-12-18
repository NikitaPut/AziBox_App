#pragma once
#include <cstdint>
#include <string>
using String=std::string;
#define PROGMEM
#define D2 4
inline uint8_t pgm_read_byte(const uint8_t* p){return *p;}
inline unsigned long millis(){return 500;}
