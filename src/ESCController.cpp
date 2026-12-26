#include "ESCController.h"

#include "MathUtil.h"

using mathutil::clampf;

uint16_t ESCController::pulseFor(float level) const {
  if (level == 0.0f) return cfg_.neutralUs;
  const bool above = (level > 0.0f) != cfg_.inverted;
  const float mag = clampf(level < 0 ? -level : level, 0.0f, 1.0f);
  const uint16_t upper =
      cfg_.forwardMaxUs > cfg_.reverseMaxUs ? cfg_.forwardMaxUs : cfg_.reverseMaxUs;
  const uint16_t lower =
      cfg_.forwardMaxUs > cfg_.reverseMaxUs ? cfg_.reverseMaxUs : cfg_.forwardMaxUs;
  const float span = above ? static_cast<float>(upper - cfg_.neutralUs)
                           : static_cast<float>(cfg_.neutralUs - lower);
  const float offset = clampf(static_cast<float>(cfg_.startOffsetUs), 0.0f, span);
  const float delta = offset + mag * (span - offset);
  const float us = above ? cfg_.neutralUs + delta : cfg_.neutralUs - delta;
  return static_cast<uint16_t>(us + 0.5f);
}

void ESCController::output(float level) { pulseUs_ = pulseFor(level); }

void ESCController::forceNeutral() {
  drive_ = 0.0f;
  braking_ = false;
  brakePulseActive_ = false;
  brakeIsSafe_ = false;
  phase_ = Phase::Normal;
  phaseMs_ = 0;
  neutralForMs_ = 0;  // motor may still be spinning: wait before reversing
  pulseUs_ = cfg_.neutralUs;
}

void ESCController::idle(uint32_t dtMs) {
  if (neutralForMs_ < cfg_.directionChangeMs) neutralForMs_ += dtMs;
}

void ESCController::update(const EscCommand& cmd, bool motorAllowed, uint32_t dtMs) {
  if (!motorAllowed) {
    const uint32_t elapsed = neutralForMs_;
    const int8_t direction = lastDirection_;
    forceNeutral();
    neutralForMs_ = elapsed;
    lastDirection_ = direction;
    idle(dtMs);
    return;
  }

  float throttle = clampf(cmd.throttle, 0.0f, 1.0f);
  float brake = clampf(cmd.brake, 0.0f, 1.0f);
  bool wantReverse = cmd.reverse;
  if (wantReverse && cfg_.profile == EscProfileType::ForwardBrakeOnly) {
    // No reverse on this ESC: a reverse request must never drive forward.
    brake = throttle;
    throttle = 0.0f;
    wantReverse = false;
  }

  if (brake > 0.0f && !wantReverse) {
    updateBrake(brake);
    idle(dtMs);
    return;
  }
  braking_ = false;
  if (brakePulseActive_) {
    // Brake released: a DoubleTap ESC would treat the next pull as reverse.
    brakePulseActive_ = false;
    if (cfg_.profile == EscProfileType::DoubleTap) brakeIsSafe_ = false;
  }

  if (wantReverse) {
    updateReverse(throttle, dtMs);
  } else {
    updateForward(throttle, dtMs);
  }
}

void ESCController::updateBrake(float brake) {
  // Brake always cuts drive at once.
  drive_ = 0.0f;
  phase_ = Phase::Normal;
  braking_ = true;
  bool pulse = false;
  switch (cfg_.profile) {
    case EscProfileType::DoubleTap:
      pulse = brakeIsSafe_;
      break;
    case EscProfileType::ForwardBrakeOnly:
      pulse = true;
      break;
    case EscProfileType::Direct:
      pulse = false;  // below neutral would drive backwards
      break;
  }
  brakePulseActive_ = pulse;
  output(pulse ? -brake : 0.0f);
}

void ESCController::updateForward(float throttle, uint32_t dtMs) {
  phase_ = Phase::Normal;
  float target = throttle * cfg_.forwardLimit;
  if (drive_ < 0.0f) {
    target = 0.0f;  // ramp out of reverse first
  } else if (drive_ == 0.0f && lastDirection_ < 0 &&
             neutralForMs_ < cfg_.directionChangeMs) {
    target = 0.0f;
  }

  const bool slowingDown = (target < drive_ && drive_ > 0.0f) || drive_ < 0.0f;
  drive_ = mathutil::slew(drive_, target,
                          slowingDown ? cfg_.rampDownPerSec : cfg_.rampUpPerSec, dtMs);
  if (drive_ > 0.0f) {
    lastDirection_ = 1;
    neutralForMs_ = 0;
    brakeIsSafe_ = true;
  } else if (drive_ == 0.0f) {
    idle(dtMs);
  } else {
    neutralForMs_ = 0;
  }
  output(drive_);
}

void ESCController::updateReverse(float throttle, uint32_t dtMs) {
  // Stop forward drive and wait before doing anything backwards.
  if (drive_ > 0.0f) {
    drive_ = mathutil::slew(drive_, 0.0f, cfg_.rampDownPerSec, dtMs);
    neutralForMs_ = 0;
    output(drive_);
    return;
  }
  if (throttle <= 0.0f && drive_ == 0.0f) {
    phase_ = Phase::Normal;
    idle(dtMs);
    output(0.0f);
    return;
  }
  if (phase_ == Phase::Normal) {
    if (lastDirection_ >= 0 && neutralForMs_ < cfg_.directionChangeMs) {
      idle(dtMs);
      output(0.0f);
      return;
    }
    phase_ = cfg_.profile == EscProfileType::DoubleTap ? Phase::ReverseBrake
                                                       : Phase::Reverse;
    phaseMs_ = 0;
  }

  switch (phase_) {
    case Phase::ReverseBrake:
      output(-cfg_.reverseSequenceLevel);
      // The ESC has now seen a brake: the next pull below neutral may reverse.
      brakeIsSafe_ = false;
      phaseMs_ += dtMs;
      if (phaseMs_ >= cfg_.reverseBrakePulseMs) {
        phase_ = Phase::ReverseNeutral;
        phaseMs_ = 0;
      }
      return;
    case Phase::ReverseNeutral:
      output(0.0f);
      phaseMs_ += dtMs;
      if (phaseMs_ >= cfg_.reverseNeutralMs) phase_ = Phase::Reverse;
      return;
    default:
      break;
  }

  const float target = -throttle * cfg_.reverseLimit;
  const bool slowingDown = target > drive_;
  drive_ = mathutil::slew(drive_, target,
                          slowingDown ? cfg_.rampDownPerSec : cfg_.rampUpPerSec, dtMs);
  if (drive_ < 0.0f) {
    lastDirection_ = -1;
    neutralForMs_ = 0;
    brakeIsSafe_ = false;
  } else {
    idle(dtMs);
  }
  output(drive_);
}
