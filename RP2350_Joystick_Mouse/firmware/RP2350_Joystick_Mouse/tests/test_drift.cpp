#include "DriftTracker.h"
#include <cassert>
#include <cstdio>

int main() {
  float x=2048, y=2048;
  DriftTracker dt;
  uint32_t t=0;
  auto reset=[&](){x=y=2048; dt.begin(x,y); t=0;};
  auto run=[&](int ms, int dx, int dy, bool button=false){
    for(int i=0;i<ms;++i) dt.update(t++,2048+dx,2048+dy,button,x,y);
  };
  auto unchanged=[&](){assert(x==2048 && y==2048);};
  reset(); run(60000,1,0); unchanged();
  reset(); run(29999,16,0); unchanged(); run(100,16,0); assert(x==2050 && y==2048);
  reset(); run(20000,16,0); run(1,16,0,true); run(20000,16,0); unchanged();
  reset(); run(60000,70,0); unchanged();
  reset(); run(60000,50,0); unchanged();
  reset(); run(20000,16,0); run(1,800,200); run(20000,16,0); unchanged();
  reset(); run(20000,16,0); t+=500; run(20000,16,0); unchanged();
  reset(); run(15000,-10,0); run(15100,10,0); unchanged();
  reset(); t=0xffffc000u; run(30100,16,0); assert(x==2050 && y==2048);
  reset(); run(600000,30,30); assert(fabsf(hypotf(x-2048,y-2048)-20)<0.001f);
  run(600000,0,0); assert(hypotf(x-2048,y-2048)<2);
  reset(); run(600000,42,0); assert(x==2068); run(600000,54,0); assert(x==2068);
  reset(); run(600000,10,0,true); unchanged();
  printf("DriftTracker assertions passed.\n");
}

