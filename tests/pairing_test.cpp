#include "../firmware/src/pairing.h"
#include <cassert>
#include <cstdio>
int main(){azi::PairingWindow p;assert(p.start(123,100,true));p.observe(200,true);assert(!p.confirmed);assert(!p.start(222,300,false));p.observe(400,false);p.observe(500,true);assert(!p.confirmed);p.observe(540,true);assert(p.confirmed&&p.matches(123,600)&&!p.matches(222,600));assert(!p.matches(123,45100));assert(p.start(456,46000,false));p.observe(91000,false);assert(!p.pending&&!p.confirmed);assert(p.start(789,0xfffffff0u,false));p.observe(20,true);p.observe(60,true);assert(p.confirmed&&p.matches(789,60));puts("PASS: physical pairing, already-held sensor, concurrent requests, nonce, expiry and clock rollover");}
