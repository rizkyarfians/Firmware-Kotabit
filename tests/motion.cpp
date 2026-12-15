#include "UserProgram.h"
using namespace UserProgram;

int main() {
  assert(program.valid());
  program.speed = 0;
  assert(!program.valid());
  program.speed = 181;
  assert(!program.valid());
  program.speed = 45;
  program.wet = 150;
  assert(!program.valid());
  program.wet = 400;
  begin();
  raw = 151;
  tick(0);
  assert(angle==0 && duty==819 && samples==16);
  raw = 150;
  for (uint32_t t=1; t<=1299; t++) tick(t);
  assert(angle==45 && target==90 && samples==80);
  raw = 399;
  for (uint32_t t=1300; t<=2299; t++) tick(t);
  assert(angle==90 && duty==1229);
  raw = 400;
  program.speed = 180;
  for (uint32_t t=2300; t<=2899; t++) tick(t);
  assert(angle==0 && target==0);
  program.rules = 1;
  raw = 0;
  tick(3200);
  assert(target==0);
  program.rules = 3;
  tick(UINT32_MAX - 4);
  tick(5);
  assert(angle>0 && angle<=7);
}
