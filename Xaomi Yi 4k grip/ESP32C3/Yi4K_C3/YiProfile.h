#pragma once
#include <stdint.h>

// Bench profile based on the public protocol example by binloan:
// https://github.com/binloan/hid_camerashutter/blob/master/hid_camerashutter.ino
// These are test values, not a claim that all YI firmware requires this address.
namespace yi {
constexpr char name[] = "XiaoYi_RC";
// Normal displayed order, also the order required by esp_iface_mac_addr_set.
// The nRF52 and NimBLE HCI buffers use the reverse byte order.
constexpr uint8_t testBT[6] = {0x04,0xE6,0x76,0x00,0x88,0xA8};
constexpr uint8_t adv[] = {
    2,0x01,0x06,                                  // flags
    3,0x19,0xC1,0x03,                             // appearance
    9,0x02,0x12,0x18,0x0F,0x18,0x0A,0x18,0xF5,0xFE,
    5,0x16,0x0A,0x18,0x00,0x01,
    7,0x08,'X','i','a','o','Y','i'               // Shortened Local Name
};
constexpr uint8_t rsp[] = {
    10,0x09,'X','i','a','o','Y','i','_','R','C'   // Complete Local Name
};
static_assert(sizeof(adv)==31 && sizeof(rsp)==11, "Legacy advertising sizes");
constexpr uint8_t reportId = 3;
constexpr uint8_t shutter = 0x40, mode = 0x80;
constexpr uint32_t holdMs = 100, debounceMs = 25;
// A two-byte Consumer Control input. No keyboard or pointer reports.
static uint8_t hidMap[] = {
    0x05,0x0C, 0x09,0x01, 0xA1,0x01, 0x85,reportId,
    0x15,0x00, 0x25,0x01, 0x75,0x01,
    0x95,0x06, 0x81,0x03,                          // bits 0..5 unused
    0x09,0xEA, 0x09,0xE9, 0x95,0x02, 0x81,0x02,  // bits 6 and 7
    0x95,0x08, 0x81,0x03, 0xC0                    // upper byte unused
};
inline bool hciMatches(const uint8_t *hci, const uint8_t *normal) {
    for (int i=0; i<6; i++) if (hci[i]!=normal[5-i]) return false;
    return true;
}
struct Button {
    uint8_t pin;
    bool raw=false, stable=false;
    uint32_t last=0;
    void reset(bool pressed, uint32_t t) {
        raw=stable=pressed;
        last=t;
    }
    bool pressedEdge(bool pressed, uint32_t t) {
        if (raw!=pressed) { raw=pressed; last=t; }
        if (stable==raw || uint32_t(t-last)<debounceMs) return false;
        stable=raw;
        return stable;
    }
};
}
