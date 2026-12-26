// Reset-cause reporting and optional battery voltage monitoring.
// The firmware cannot switch power; it only observes and warns.
#pragma once

#include <stdint.h>

class PowerManager {
 public:
  void begin(bool monitorEnabled, int adcPin, float dividerRatio, float lowVolts);
  void update(uint32_t nowMs);
  bool batteryLow() const { return low_; }
  float batteryVolts() const { return volts_; }

 private:
  bool enabled_ = false;
  int pin_ = -1;
  float ratio_ = 1.0f;
  float lowVolts_ = 0.0f;
  float volts_ = 0.0f;
  bool low_ = false;
  uint32_t lastSampleMs_ = 0;
};
