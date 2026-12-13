#pragma once
#include <stdint.h>
struct USBMock {
  int mutex=0, registrations=0;
  bool ready=true;
  void disconnect(){}
  void connect(){}
  uint8_t registerHIDDevice(const uint8_t*, unsigned, unsigned, unsigned){++registrations;return 4;}
  uint8_t findHIDReportID(uint8_t){return 1;}
  bool HIDReady(){return ready;}
};
extern USBMock USB;
