// Steering servo (rate limited, trimmed, clamped) and the auxiliary servo.
#pragma once

#include <stdint.h>

struct SteeringConfig {
  uint16_t leftUs;
  uint16_t centerUs;
  uint16_t rightUs;
  int16_t trimUs;
  bool reversed;
  float maxFraction;
  float ratePerSec;
};

class SteeringController {
 public:
  explicit SteeringController(const SteeringConfig& config);

  // command: -1 (left) .. 1 (right)
  void update(float command, uint32_t dtMs);
  uint16_t pulseUs() const { return pulseUs_; }
  float position() const { return position_; }

 private:
  uint16_t pulseFor(float position) const;

  SteeringConfig cfg_;
  float position_ = 0.0f;
  uint16_t pulseUs_;
};

struct AuxServoConfig {
  uint16_t minUs;
  uint16_t maxUs;
  uint16_t positionsUs[3];
};

class AuxServo {
 public:
  explicit AuxServo(const AuxServoConfig& config) : cfg_(config) {}

  void nextPosition() { index_ = (index_ + 1) % 3; }
  uint16_t pulseUs() const;

 private:
  AuxServoConfig cfg_;
  uint8_t index_ = 0;
};
