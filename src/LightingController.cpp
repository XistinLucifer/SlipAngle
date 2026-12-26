#include "LightingController.h"

#include <math.h>

void LightingController::handleInput(const DriverInput& input, uint32_t nowMs) {
  if (input.resetLightsPressed) {
    resetModes();
    return;
  }
  if (input.headlightPressed) headlights_ = !headlights_;
  if (input.reverseLightPressed) reverseToggle_ = !reverseToggle_;
  if (input.hazardPressed) {
    hazard_ = !hazard_;
    blinkStartMs_ = nowMs;
  }
  if (input.leftPressed) {
    turn_ = turn_ == Turn::Left ? Turn::Off : Turn::Left;
    blinkStartMs_ = nowMs;
  }
  if (input.rightPressed) {
    turn_ = turn_ == Turn::Right ? Turn::Off : Turn::Right;
    blinkStartMs_ = nowMs;
  }
}

void LightingController::resetModes() {
  headlights_ = false;
  hazard_ = false;
  reverseToggle_ = false;
  turn_ = Turn::Off;
}

bool LightingController::blinkOn(uint32_t nowMs) const {
  if (!(cfg_.blinkHz > 0.0f)) return true;
  uint32_t half = static_cast<uint32_t>(500.0f / cfg_.blinkHz);
  if (half == 0) half = 1;
  return ((nowMs - blinkStartMs_) / half) % 2 == 0;
}

LightOutputs LightingController::update(const VehicleLightStatus& status, uint32_t nowMs) {
  // Brake lights on a quick drop of commanded drive.
  const float magnitude = fabsf(status.drive);
  if (magnitude >= decelRef_ || nowMs - decelRefMs_ > cfg_.decelWindowMs) {
    if (decelRef_ - magnitude >= cfg_.decelDrop) {
      decelHolding_ = true;
      decelHoldStartMs_ = nowMs;
    }
    decelRef_ = magnitude;
    decelRefMs_ = nowMs;
  } else if (decelRef_ - magnitude >= cfg_.decelDrop) {
    decelHolding_ = true;
    decelHoldStartMs_ = nowMs;
    decelRef_ = magnitude;
    decelRefMs_ = nowMs;
  }
  if (decelHolding_ && nowMs - decelHoldStartMs_ >= cfg_.brakeHoldMs) {
    decelHolding_ = false;
  }

  const bool failsafeHazard = status.failsafe && cfg_.hazardsOnFailsafe;
  if (failsafeHazard && !failsafeWasActive_) blinkStartMs_ = nowMs;
  failsafeWasActive_ = failsafeHazard;

  const bool on = blinkOn(nowMs);
  const bool hazard = hazard_ || failsafeHazard;

  LightOutputs out;
  out.headlights = headlights_;
  out.brake = status.braking || decelHolding_;
  out.reverse = reverseToggle_ || status.drive < 0.0f;
  out.left = on && (hazard || turn_ == Turn::Left);
  out.right = on && (hazard || turn_ == Turn::Right);
  return out;
}
