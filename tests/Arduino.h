#pragma once
#include <stdint.h>
#include <cassert>
#define INPUT 0
#define constrain(x,lo,hi) ((x)<(lo)?(lo):((x)>(hi)?(hi):(x)))
static int raw, samples, duty;
void ledcSetup(int channel, int freq, int bits) { assert(channel==0 && freq==50 && bits==14); }
void ledcAttachPin(int pin, int) { assert(pin==3); }
void ledcWrite(int, int value) { duty=value; }
void analogReadResolution(int resolution) { assert(resolution==12); }
int analogRead(int pin) { assert(pin==0); samples++; return raw; }
void pinMode(int, int) {}
