// Converts throttle / brake / reverse commands into an ESC pulse width.
// Pure logic: the caller writes pulseUs() to the PWM pin.
#pragma once

#include <stdint.h>

#include "Types.h"

struct EscConfig {
  EscProfileType profile;
  uint16_t neutralUs;
  uint16_t forwardMaxUs;
  uint16_t reverseMaxUs;
  bool inverted;
  uint16_t startOffsetUs;
  float forwardLimit;
  float reverseLimit;
  float rampUpPerSec;
  float rampDownPerSec;
  uint32_t reverseBrakePulseMs;
  uint32_t reverseNeutralMs;
  float reverseSequenceLevel;
  uint32_t directionChangeMs;
};

struct EscCommand {
  float throttle = 0.0f;  // 0..1, already curved
  float brake = 0.0f;     // 0..1, already scaled by brake strength
  bool reverse = false;   // true: "throttle" means reverse
};

class ESCController {
 public:
  explicit ESCController(const EscConfig& config) : cfg_(config) { forceNeutral(); }

  // motorAllowed == false gives neutral immediately, with no ramp.
  void update(const EscCommand& cmd, bool motorAllowed, uint32_t dtMs);
  void forceNeutral();

  uint16_t pulseUs() const { return pulseUs_; }
  float drive() const { return drive_; }  // -1..1, after ramping
  bool braking() const { return braking_; }
  bool reversing() const { return drive_ < 0.0f; }

 private:
  enum class Phase : uint8_t { Normal, ReverseBrake, ReverseNeutral, Reverse };

  uint16_t pulseFor(float signedLevel) const;  // +forward, -below neutral
  void output(float signedLevel);
  void idle(uint32_t dtMs);
  void updateBrake(float brake);
  void updateForward(float throttle, uint32_t dtMs);
  void updateReverse(float throttle, uint32_t dtMs);

  EscConfig cfg_;
  Phase phase_ = Phase::Normal;
  uint16_t pulseUs_ = 1500;
  float drive_ = 0.0f;
  bool braking_ = false;
  // DoubleTap only: true while a below-neutral pulse is certain to brake
  // (forward was driven since the last brake). Otherwise it might reverse.
  bool brakeIsSafe_ = false;
  bool brakePulseActive_ = false;
  int8_t lastDirection_ = 0;      // +1 forward, -1 reverse
  uint32_t neutralForMs_ = 0;     // time since drive was last non-zero
  uint32_t phaseMs_ = 0;
};
