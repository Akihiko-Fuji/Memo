#pragma once
#include <stdint.h>
#include <algorithm>
using std::min;
using std::max;
template<class T> T constrain(T v,T low,T high){return min(high,max(low,v));}
#define ARDUINO_ARCH_RP2040 1
constexpr int A0=26,A1=27,D2=28,D3=5,D4=6,D5=7,D6=0,LOW=0,HIGH=1,INPUT_PULLUP=2;
extern int pins[32];
extern int analog[32];
extern uint32_t clockMs;
inline void pinMode(int,int){}
inline int digitalRead(int p){return pins[p];}
inline int analogRead(int p){return analog[p];}
inline void analogReadResolution(int){}
inline uint32_t millis(){return clockMs;}
inline void delay(uint32_t t){clockMs+=t;}
struct SerialMock { void begin(int) {} explicit operator bool() const {return false;} template<class... T> void print(T...){} template<class... T> void println(T...){} };
extern SerialMock Serial;
