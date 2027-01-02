#include <cassert>
#include <cstdio>
#include <vector>
#include "../RP2350_Joystick_Mouse.ino"

int pins[32], analog[32];
uint32_t clockMs=0;
SerialMock Serial;
USBMock USB;
bool rejectReport=false;
struct Report {int b,x,y,w,p;};
std::vector<Report> reports;
bool tud_hid_mouse_report(uint8_t id,uint8_t b,int8_t x,int8_t y,int8_t w,int8_t p) {
  assert(id==1); if (rejectReport) return false; reports.push_back({b,x,y,w,p}); return true;
}
void run(unsigned ms) { for (unsigned i=0;i<ms;++i) loop(); }
bool seen(int Report::*field, int sign) {
  for (const auto &r: reports) if ((r.*field)*sign > 0) return true;
  return false;
}
void checkPointerSpeed(int x, int y, float expectedX, float expectedY, int buttons=0) {
  analog[A0]=2048+x; analog[A1]=2048+y;
  run(100);  // Let the input filter settle before counting a full second.
  reports.clear();
  run(1000);
  int dx=0, dy=0;
  for (const auto &r:reports) {
    assert(r.b==buttons && !r.w && !r.p);
    dx+=r.x; dy+=r.y;
  }
  // The fractional carry at each end can change the total by one count.
  assert(fabsf(dx-expectedX)<=1 && fabsf(dy-expectedY)<=1);
  analog[A0]=analog[A1]=2048;
  reports.clear();
  run(32);
  assert(reports.empty() && remainderX==0 && remainderY==0);
}
int main() {
  for(auto &p:pins) p=HIGH;
  analog[A0]=analog[A1]=2048;
  setup();
  assert(calibrationOK && USB.registrations==1);
  run(100);assert(reports.empty());
  const float full=625.0f*POINTER_SCALE;
  checkPointerSpeed(1000,0,full,0);
  checkPointerSpeed(0,1000,0,-full);
  checkPointerSpeed(-1000,-1000,-full/sqrtf(2),full/sqrtf(2));
  checkPointerSpeed(535,0,full*powf(0.5f,2.5f),0);  // Halfway past the 7% deadzone.
  checkPointerSpeed(-250,0,-full*powf(180.0f/930.0f,2.5f),0);
  analog[A0]=3048; run(350); assert(seen(&Report::x,+1)); assert(!seen(&Report::p,+1));
  analog[A0]=2048;run(30);reports.clear();run(100);assert(reports.empty());

  pins[D2]=LOW;run(5);pins[D2]=HIGH;run(20);assert(reports.empty());
  pins[D2]=LOW;run(30);assert(reports.back().b==1);
  checkPointerSpeed(1000,0,full,0,Controls::Left);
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
  reports.clear();run(1000);
  int pan=0;
  for(const auto &r:reports) pan+=r.p;
  assert(pan==15);  // Pointer scaling must not slow down D6 scrolling.
  reports.clear();analog[A0]=1048;run(350);assert(seen(&Report::p,-1));
  analog[A0]=2048; analog[A1]=3048; reports.clear();run(350);assert(seen(&Report::w,+1));
  analog[A1]=1048; reports.clear();run(350);assert(seen(&Report::w,-1));
  pins[D6]=HIGH;run(32);reports.clear();run(350);assert(reports.empty());
  analog[A1]=2048;run(32);analog[A1]=3048;run(350);assert(seen(&Report::y,-1));
  analog[A1]=2048;run(32);reports.clear();

  analog[A0]=2060;run(30020);assert(centerX>2048 && centerX<=2050.01);
  assert(reports.empty());
  assert(diag.pointerReports && diag.scrollReports && diag.suppressed);
  assert(diag.busy && diag.queued==diag.attempts-diag.busy);
  assert(diag.reportId==1 && !diag.rejected && !diag.lockMiss);
  USB.ready=false;
  analog[A0]=3500; run(32);  // settle the ADC filter
  const auto before=diag.busy;
  run(1000);
  assert(diag.busy==before+125 && diag.usbDown==0 && reports.empty());
  USB.online=false; run(80);
  assert(diag.usbDown==10 && diag.maxSampleGapMs==1);
  analog[A0]=2048; run(32);
  USB.online=USB.ready=true; run(100);
  assert(reports.empty()); // no stale motion on recovery
  analog[A0]=3500; run(32);
  assert(seen(&Report::x,+1));
  rejectReport=true;
  assert(!sendMouse(0,1,0,0,0) && diag.rejected==1);
  USB.mutex=1;
  assert(!sendMouse(0,1,0,0,0) && diag.lockMiss==1);
  assert(diag.attempts==diag.queued+diag.busy+diag.rejected+diag.lockMiss);
  std::puts("PASS: full sketch: neutral, pointer, click debounce/drag/retry, wheel/auto-repeat/cancel, pan/vertical, release neutral gate, idle drift");
}
