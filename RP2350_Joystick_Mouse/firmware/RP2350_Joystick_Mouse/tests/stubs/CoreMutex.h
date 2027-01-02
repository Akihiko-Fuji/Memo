#pragma once
struct CoreMutex {
  bool acquired;
  explicit CoreMutex(int* mutex): acquired(*mutex==0) {}
  explicit operator bool() const {return acquired;}
};
