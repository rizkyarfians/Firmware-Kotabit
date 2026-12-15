#pragma once
#include <Arduino.h>

namespace UserProgram {
constexpr char name[] = "jemuran";
constexpr int servoPin = 3, waterPin = 0;
struct Program {
  uint16_t wet, dry, inside, outside, speed, rules;
  bool valid() const {
    // Low two bits enable wet and dry rules. Upper bits retain block order.
    return dry < wet && wet <= 4095 && inside <= 180 && outside <= 180 &&
           speed >= 10 && speed <= 180 && (rules & 3) && (rules >> 2) < 6;
  }
};
static Program program{400, 150, 0, 90, 67, 3};
static int angle, target, adc = -1;
static uint32_t sampledAt, movedAt, fraction;
static bool movingIn = true;

inline void writeAngle(int degrees) {
  uint32_t us = 1000 + (degrees * 1000 + 90) / 180;
  ledcWrite(0, (us * 16384UL + 10000) / 20000);
}

inline void begin() {
  pinMode(waterPin, INPUT);
  analogReadResolution(12);
  ledcSetup(0, 50, 14);
  ledcAttachPin(servoPin, 0);
  target = angle = program.inside;
  writeAngle(angle);
}

inline void tick(uint32_t now) {
  if (adc < 0 || now - sampledAt >= 300) {
    sampledAt = now;
    uint32_t sum = 0;
    for (int i = 0; i < 16; ++i) sum += analogRead(waterPin);
    adc = sum / 16;
    if ((program.rules & 1) && adc >= program.wet) movingIn = true;
    if ((program.rules & 2) && adc <= program.dry) movingIn = false;
    target = movingIn ? program.inside : program.outside;
  }
  // Limit catch-up after a long web transfer. Never jump to the endpoint.
  uint32_t elapsed = now - movedAt;
  movedAt = now;
  if (angle == target) {
    fraction = 0;
    return;
  }
  fraction += (elapsed > 25 ? 25 : elapsed) * program.speed;
  int steps = fraction / 1000;
  fraction %= 1000;
  if (!steps) return;
  int remaining = target - angle;
  angle += constrain(remaining, -steps, steps);
  writeAngle(angle);
}
}
