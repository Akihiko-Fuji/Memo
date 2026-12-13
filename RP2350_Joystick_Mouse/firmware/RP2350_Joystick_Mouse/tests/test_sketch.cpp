#include <cassert>
#include <cstdio>
#include <vector>
#include "../RP2350_Joystick_Mouse_v04/RP2350_Joystick_Mouse_v04.ino"

int pins[32], analog[32];
uint32_t clockMs=0;
SerialMock Serial;
USBMock USB;
struct Report {int b,x,y,w,p;};
std::vector<Report> reports;
bool tud_hid_mouse_report(uint8_t id,uint8_t b,int8_t x,int8_t y,int8_t w,int8_t p) {
  assert(id==1); reports.push_back({b,x,y,w,p}); return true;
}
void run(unsigned ms) { for (unsigned i=0;i<ms;++i) loop(); }
bool seen(int Report::*field, int sign) {
  for (const auto &r: reports) if ((r.*field)*sign > 0) return true;
  return false;
}
int main() {
  for(auto &p:pins) p=HIGH;
  analog[A0]=analog[A1]=2048;
  setup();
  assert(calibrationOK && USB.registrations==1);
  run(100);assert(reports.empty());
  analog[A0]=3048; run(350); assert(seen(&Report::x,+1)); assert(!seen(&Report::p,+1));
  analog[A0]=2048;run(30);reports.clear();run(100);assert(reports.empty());

  pins[D2]=LOW;run(5);pins[D2]=HIGH;run(20);assert(reports.empty());
  pins[D2]=LOW;run(30);assert(reports.back().b==1);
  pins[D3]=LOW;run(30);assert(reports.back().b==3);
  pins[D2]=HIGH;run(30);assert(reports.back().b==2);
  pins[D3]=HIGH;USB.ready=false;run(35);assert(reports.back().b==2);
  USB.ready=true;run(12); assert(reports.back().b==0);

  reports.clear();pins[D4]=LOW;run(45);assert(reports.size()==1 && reports[0].w==1);
  run(450);assert(reports.size()>=3);
  pins[D5]=LOW;run(35);reports.clear();run(450);assert(reports.empty());
  pins[D4]=HIGH;run(35);assert(reports.back().w==-1);
  pins[D5]=HIGH;run(35);

  pins[D6]=LOW;run(32);reports.clear();
  analog[A0]=3048;run(350);assert(seen(&Report::p,+1));
  for(const auto &r:reports) assert(!r.x&&!r.y&&!r.w);
  reports.clear();analog[A0]=1048;run(350);assert(seen(&Report::p,-1));
  analog[A0]=2048; analog[A1]=3048; reports.clear();run(350);assert(seen(&Report::w,+1));
  analog[A1]=1048; reports.clear();run(350);assert(seen(&Report::w,-1));
  pins[D6]=HIGH;run(32);reports.clear();run(350);assert(reports.empty());
  analog[A1]=2048;run(32);analog[A1]=3048;run(350);assert(seen(&Report::y,-1));
  analog[A1]=2048;run(32);reports.clear();

  analog[A0]=2060;run(30020);assert(centerX>2048 && centerX<=2050.01);
  assert(reports.empty());
  std::puts("PASS: full sketch: neutral, pointer, click debounce/drag/retry, wheel/auto-repeat/cancel, pan/vertical, release neutral gate, idle drift");
}
