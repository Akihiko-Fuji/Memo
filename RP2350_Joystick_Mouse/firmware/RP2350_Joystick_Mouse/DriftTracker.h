#pragma once
#include <stdint.h>
#include <math.h>

// 起動時の中心を固定の基準とし、連続した無操作期間だけ補正する。
// 12 bit ADC / 各軸レンジ 1000 / 不感帯 70 カウント用。履歴は RAM のみ。
class DriftTracker {
  static constexpr uint32_t WINDOW_MS = 5000;
  static constexpr unsigned WINDOWS = 6;
  float bootX = 0, bootY = 0;
  float xs[WINDOWS] = {}, ys[WINDOWS] = {};
  uint32_t since = 0, last = 0, sumX = 0, sumY = 0, n = 0;
  unsigned windows = 0;

  void clear() { windows = n = sumX = sumY = 0; }
  static float distance2(float x, float y) { return x*x + y*y; }

public:
  void begin(float x, float y) {
    bootX = x;
    bootY = y;
    clear();
  }

  // ボタンは生入力とデバウンス後の両方を含め、押されていれば学習を中断する。
  void update(uint32_t now, int x, int y, bool anyButton, float &cx, float &cy) {
    if (anyButton || distance2(x-cx, y-cy) > 45*45 ||
        distance2(x-bootX, y-bootY) > 48*48) {
      clear();
      return;
    }
    if ((windows || n) && now-last > 100) clear();  // 長い欠測は無操作扱いにしない
    last = now;
    if (!n) since = now;
    sumX += x;
    sumY += y;
    ++n;
    if (now-since < WINDOW_MS) return;
    xs[windows] = (float)sumX/n;
    ys[windows] = (float)sumY/n;
    n = sumX = sumY = 0;
    if (++windows < WINDOWS) return;

    clear();
    float mx = 0, my = 0;
    for (unsigned i = 0; i < WINDOWS; ++i) { mx += xs[i]; my += ys[i]; }
    mx /= WINDOWS;
    my /= WINDOWS;
    for (unsigned i = 0; i < WINDOWS; ++i) {
      if (distance2(xs[i]-mx, ys[i]-my) > 6*6) return;
    }

    // 2 未満の揺れは無視。平均との差の 1/4、1 回につき最大 2。
    const float d = sqrtf(distance2(mx-cx, my-cy));
    if (d < 2) return;
    const float gain = fminf(0.25f, 2.0f/d);
    const float dx = cx + (mx-cx)*gain - bootX;
    const float dy = cy + (my-cy)*gain - bootY;
    const float total = sqrtf(distance2(dx, dy));
    const float scale = total > 20 ? 20.0f/total : 1.0f;
    cx = bootX + dx*scale;
    cy = bootY + dy*scale;
  }
};

