#pragma once
#include <Arduino.h>

namespace UserProgram {
#ifdef KOTABIT_SERVO
constexpr auto name = "servo";
constexpr int pin = 3;
inline void begin() {
  ledcSetup(0, 50, 14);
  ledcAttachPin(pin, 0);
  ledcWrite(0, 1229); // 1500 us
}
inline void tick(uint32_t now) {
  static uint32_t last = 0;
  static bool high = false;
  if (now - last < 2000) return;
  last = now;
  high = !high;
  ledcWrite(0, high ? 1393 : 1065); // 1700 / 1300 us
}
#else
constexpr auto name = "core";
inline void begin() {}
inline void tick(uint32_t) {}
#endif
}
