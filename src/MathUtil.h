#pragma once

#include <math.h>
#include <stdint.h>

namespace mathutil {

inline float clampf(float v, float lo, float hi) {
  if (!(v >= lo)) return lo;  // also catches NaN
  return v > hi ? hi : v;
}

// Removes the deadzone and rescales so output still reaches +/-1.
inline float deadzone(float v, float dz) {
  const float mag = fabsf(v);
  if (!(mag > dz)) return 0.0f;
  const float out = clampf((mag - dz) / (1.0f - dz), 0.0f, 1.0f);
  return v < 0 ? -out : out;
}

// Blend of linear and cubic response. Input and output in -1..1.
inline float expoCurve(float v, float expo) {
  const float e = clampf(expo, 0.0f, 1.0f);
  return (1.0f - e) * v + e * v * v * v;
}

inline float slew(float current, float target, float ratePerSec, uint32_t dtMs) {
  const float step = ratePerSec * (static_cast<float>(dtMs) / 1000.0f);
  if (target > current + step) return current + step;
  if (target < current - step) return current - step;
  return target;
}

}  // namespace mathutil
