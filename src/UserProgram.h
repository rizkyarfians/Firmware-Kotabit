#pragma once
#include <Arduino.h>

namespace UserProgram {
#ifdef KOTABIT_SERVO
constexpr auto name = "jemuran";
constexpr int servoPin = 3, waterPin = 0;
constexpr int inside = 0, outside = 90;
constexpr int wet = 400, dry = 150;
static int angle = inside, target = inside, adc = -1;
static uint32_t sampledAt, movedAt;

inline void writeAngle(int degrees) {
  // MG90S, 50 Hz, 14-bit duty. Map 0..180 degrees to 1000..2000 us.
  uint32_t us = 1000 + (degrees * 1000 + 90) / 180;
  ledcWrite(0, (us * 16384UL + 10000) / 20000);
}

inline void begin() {
  pinMode(waterPin, INPUT);
  analogReadResolution(12);
  ledcSetup(0, 50, 14);
  ledcAttachPin(servoPin, 0);
  writeAngle(angle);
}

inline void tick(uint32_t now, bool logSensor = true) {
  if (adc < 0 || now - sampledAt >= 300) {
    sampledAt = now;
    uint32_t sum = 0;
    for (int i = 0; i < 16; ++i) sum += analogRead(waterPin);
    adc = sum / 16;
    if (adc >= wet) target = inside;
    else if (adc <= dry) target = outside;
    static uint32_t lastLog = 0;
    if (logSensor && now - lastLog >= 2000) {
      lastLog = now;
      Serial.printf("ADC=%d angle=%d target=%d (%s)\n", adc, angle, target,
                    target == inside ? "masuk" : "keluar");
    }
  }
  if (angle != target && now - movedAt >= 15) {
    movedAt = now;
    angle += target > angle ? 1 : -1;
    writeAngle(angle);
  }
}
#else
constexpr auto name = "core";
inline void begin() {}
inline void tick(uint32_t, bool = true) {}
#endif
}
