// Turns raw controller reports into driver intentions, using the button
// mapping and deadzones from the configuration. Also debounces buttons.
#pragma once

#include "Types.h"

struct InputMapping {
  Button leftIndicator, rightIndicator, hazard, headlights, reverseLight;
  Button auxServo, emergencyStop, resetLights, armA, armB, reverseModifier;
  Axis steering, throttle, brake;
};

struct InputConfig {
  InputMapping map;
  float stickDeadzone;
  float triggerDeadzone;
  uint32_t debounceMs;
};

struct DriverInput {
  float steer = 0.0f;     // -1 .. 1
  float throttle = 0.0f;  // 0 .. 1
  float brake = 0.0f;     // 0 .. 1
  bool reverseModifier = false;
  bool armButtons = false;     // both arm buttons held
  bool emergencyStop = false;  // held (not debounced: acts on first sample)
  // One-shot press events
  bool leftPressed = false;
  bool rightPressed = false;
  bool hazardPressed = false;
  bool headlightPressed = false;
  bool reverseLightPressed = false;
  bool auxPressed = false;
  bool resetLightsPressed = false;
};

// Presses register immediately; releases must be stable for debounceMs.
class Debouncer {
 public:
  uint32_t update(uint32_t raw, uint32_t nowMs, uint32_t debounceMs);
  void reset(uint32_t heldMask = 0);

 private:
  uint32_t stable_ = 0;
  uint32_t lastSeen_[static_cast<uint8_t>(Button::Count)] = {};
};

class InputMapper {
 public:
  explicit InputMapper(const InputConfig& config) : cfg_(config) {}

  DriverInput update(const ControllerState& state, uint32_t nowMs);
  // Call when the link is lost. Buttons already held on reconnect must not
  // count as new presses.
  void reset() { needsSync_ = true; }

 private:
  float axisValue(const ControllerState& s, Axis a) const;

  InputConfig cfg_;
  Debouncer debouncer_;
  uint32_t previous_ = 0;
  bool needsSync_ = true;
};
