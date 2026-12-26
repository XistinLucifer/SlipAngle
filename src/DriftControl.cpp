#include "DriftControl.h"

#include <math.h>

#include "MathUtil.h"

using mathutil::clampf;
using mathutil::expoCurve;

float DriftControl::countersteer(float steering) {
  if (gyro_ == nullptr || !(cfg_.gyroGain > 0.0f) || !(cfg_.gyroReferenceDps > 0.0f)) {
    return 0.0f;
  }
  float yaw = 0.0f;
  if (!gyro_->read(yaw) || !isfinite(yaw)) return 0.0f;
  // Oppose the difference between the yaw asked for and the yaw measured.
  const float error = yaw - steering * cfg_.gyroMaxYawDps;
  const float correction = -cfg_.gyroGain * error / cfg_.gyroReferenceDps;
  return clampf(correction, -cfg_.gyroLimit, cfg_.gyroLimit);
}

DriveCommand DriftControl::compute(const DriverInput& input) {
  DriveCommand out;

  const float steer = clampf(
      expoCurve(clampf(input.steer, -1.0f, 1.0f), cfg_.steeringExpo) *
          cfg_.steeringSensitivity,
      -1.0f, 1.0f);
  out.steering = clampf(steer + countersteer(steer), -1.0f, 1.0f);

  const float brake = clampf(input.brake, 0.0f, 1.0f);
  if (brake > 0.0f && input.reverseModifier) {
    // Reverse: the brake trigger becomes a proportional reverse throttle.
    out.esc.reverse = true;
    out.esc.throttle = expoCurve(brake, cfg_.throttleExpo);
  } else if (brake > 0.0f) {
    out.esc.brake = brake * clampf(cfg_.brakeStrength, 0.0f, 1.0f);  // brake wins
  } else {
    out.esc.throttle = clampf(
        expoCurve(clampf(input.throttle, 0.0f, 1.0f), cfg_.throttleExpo) *
            cfg_.throttleSensitivity,
        0.0f, 1.0f);
  }
  return out;
}
