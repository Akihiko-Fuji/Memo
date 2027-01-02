#pragma once
#include <stdint.h>
#define TUD_HID_REPORT_DESC_MOUSE(...) 1
#define HID_REPORT_ID(x) (x)
inline void tud_task(){}
bool tud_hid_mouse_report(uint8_t,uint8_t,int8_t,int8_t,int8_t,int8_t);

#include "USB.h"
inline bool tud_ready(){return USB.online;}
inline bool tud_hid_ready(){return USB.ready;}
