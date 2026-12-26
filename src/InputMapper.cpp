#include "InputMapper.h"

#include "MathUtil.h"

uint32_t Debouncer::update(uint32_t raw, uint32_t nowMs, uint32_t debounceMs) {
  for (uint8_t i = 0; i < static_cast<uint8_t>(Button::Count); ++i) {
    const uint32_t bit = 1UL << i;
    if (raw & bit) {
      stable_ |= bit;
      lastSeen_[i] = nowMs;
    } else if ((stable_ & bit) && nowMs - lastSeen_[i] >= debounceMs) {
      stable_ &= ~bit;
    }
  }
  return stable_;
}

void Debouncer::reset(uint32_t heldMask) {
  stable_ = heldMask;
  for (auto& t : lastSeen_) t = 0;
}

float InputMapper::axisValue(const ControllerState& s, Axis a) const {
  float v = 0.0f;
  float lo = 0.0f;
  switch (a) {
    case Axis::LeftX:
      v = s.leftX;
      lo = -1.0f;
      break;
    case Axis::RightX:
      v = s.rightX;
      lo = -1.0f;
      break;
    case Axis::L2:
      v = s.l2;
      break;
    case Axis::R2:
      v = s.r2;
      break;
  }
  if (v != v) return 0.0f;  // invalid reads as released / centred
  return mathutil::clampf(v, lo, 1.0f);
}

DriverInput InputMapper::update(const ControllerState& state, uint32_t nowMs) {
  if (needsSync_) {
    debouncer_.reset(state.buttons);
    previous_ = state.buttons;
    needsSync_ = false;
  }
  const uint32_t held = debouncer_.update(state.buttons, nowMs, cfg_.debounceMs);
  const uint32_t rising = held & ~previous_;
  previous_ = held;

  const InputMapping& m = cfg_.map;
  DriverInput in;
  in.steer = mathutil::deadzone(axisValue(state, m.steering), cfg_.stickDeadzone);
  in.throttle = mathutil::clampf(
      mathutil::deadzone(axisValue(state, m.throttle), cfg_.triggerDeadzone), 0.0f, 1.0f);
  in.brake = mathutil::clampf(
      mathutil::deadzone(axisValue(state, m.brake), cfg_.triggerDeadzone), 0.0f, 1.0f);
  in.reverseModifier = (held & buttonBit(m.reverseModifier)) != 0;
  in.armButtons = (held & buttonBit(m.armA)) && (held & buttonBit(m.armB));
  in.emergencyStop = state.pressed(m.emergencyStop);
  in.leftPressed = rising & buttonBit(m.leftIndicator);
  in.rightPressed = rising & buttonBit(m.rightIndicator);
  in.hazardPressed = rising & buttonBit(m.hazard);
  in.headlightPressed = rising & buttonBit(m.headlights);
  in.reverseLightPressed = rising & buttonBit(m.reverseLight);
  in.auxPressed = rising & buttonBit(m.auxServo);
  in.resetLightsPressed = rising & buttonBit(m.resetLights);
  return in;
}
