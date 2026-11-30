#include <cassert>
#include <cstdint>
#include "../firmware/src/connection.h"
int main(){
 azi::Connection c;using C=azi::Connection;
 assert(c.mode(0)==C::App);assert(c.mode(5500)==C::Wifi);assert(c.mode(11000)==C::App);
 c.observe(12000,1);assert(c.mode(12000)==C::App);assert(c.mode(19999)==C::App);assert(c.mode(20000)==C::Browser);
 c.claim();assert(c.mode(20000)==C::Hidden);c.observe(30000,0);assert(c.mode(30000)==C::Hidden);
 c.open(31000);assert(c.mode(31000)==C::App);c.observe(32000,1);assert(c.mode(40000)==C::Browser);
 c.observe(41000,0);assert(c.mode(41000)==C::App);assert(c.mode(46500)==C::Wifi);
 c.open(UINT32_MAX-100);c.observe(UINT32_MAX-90,1);assert(c.mode(8000)==C::Browser);
}
