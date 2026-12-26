#include "SteeringController.h"

#include "MathUtil.h"

using mathutil::clampf;

SteeringController::SteeringController(const SteeringConfig& config)
    : cfg_(config), pulseUs_(0) {
  pulseUs_ = pulseFor(0.0f);
}

uint16_t SteeringController::pulseFor(float position) const {
  const float p = cfg_.reversed ? -position : position;
  const float span = p < 0 ? static_cast<float>(cfg_.centerUs) - cfg_.leftUs
                           : static_cast<float>(cfg_.rightUs) - cfg_.centerUs;
  const float us = cfg_.centerUs + cfg_.trimUs + p * span;
  // Trim can never push the servo past the configured endpoints.
  const float lo = cfg_.leftUs < cfg_.rightUs ? cfg_.leftUs : cfg_.rightUs;
  const float hi = cfg_.leftUs < cfg_.rightUs ? cfg_.rightUs : cfg_.leftUs;
  return static_cast<uint16_t>(clampf(us, lo, hi) + 0.5f);
}

void SteeringController::update(float command, uint32_t dtMs) {
  const float limit = clampf(cfg_.maxFraction, 0.0f, 1.0f);
  const float target = command == command ? clampf(command, -limit, limit) : 0.0f;
  position_ = mathutil::slew(position_, target, cfg_.ratePerSec, dtMs);
  pulseUs_ = pulseFor(position_);
}

uint16_t AuxServo::pulseUs() const {
  return static_cast<uint16_t>(
      clampf(cfg_.positionsUs[index_], cfg_.minUs, cfg_.maxUs));
}
