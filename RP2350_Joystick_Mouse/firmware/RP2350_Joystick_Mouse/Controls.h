#pragma once
#include <Arduino.h>

struct Controls {
  enum : uint8_t { Left=1, Right=2, Up=4, Down=8, Scroll=16 };
  const uint8_t pins[5] = {D2, D3, D4, D5, D6};
  uint8_t raw = 0, held = 0;
  uint32_t changed[5] = {}, since = 0;
  int lastDir = 0;
  bool repeating = false;

  void begin() { for (auto pin : pins) pinMode(pin, INPUT_PULLUP); }
  void poll(uint32_t now) {
    for (int i=0; i<5; ++i) {
      const uint8_t bit = 1u << i;
      const bool pressed = digitalRead(pins[i]) == LOW;
      if (pressed != bool(raw & bit)) { raw ^= bit; changed[i] = now; }
      if (pressed != bool(held & bit) && now - changed[i] >= 12u) held ^= bit;
    }
  }
  bool busy() const { return (raw | held) != 0; }
  int wheelTick(uint32_t now) {
    const int dir = int(bool(held & Up)) - int(bool(held & Down));
    if (dir != lastDir) {
      lastDir = dir; since = now; repeating = false;
      return dir;
    }
    if (dir && now - since >= (repeating ? 90u : 350u)) {
      repeating = true; since = now;
      return dir;
    }
    return 0;
  }
};
