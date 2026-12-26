// RC servo-style pulses on one LEDC channel (Arduino-ESP32 2.x API).
#pragma once

#include <stdint.h>

class PwmOutput {
 public:
  void begin(int pin, uint8_t channel, uint32_t hz, uint8_t bits, uint16_t initialUs);
  void writeUs(uint16_t us);

 private:
  uint32_t dutyFor(uint16_t us) const;

  uint8_t channel_ = 0;
  uint32_t hz_ = 50;
  uint8_t bits_ = 16;
  bool ready_ = false;
};
