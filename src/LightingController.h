// Non-blocking lighting logic. Pure: the caller writes LightOutputs to pins.
#pragma once

#include <stdint.h>

#include "InputMapper.h"

struct LightingConfig {
  float blinkHz;
  float decelDrop;
  uint32_t decelWindowMs;
  uint32_t brakeHoldMs;
  bool hazardsOnFailsafe;
};

struct LightOutputs {
  bool headlights = false;
  bool brake = false;
  bool left = false;
  bool right = false;
  bool reverse = false;
};

struct VehicleLightStatus {
  float drive = 0.0f;    // -1..1, commanded after ramping
  bool braking = false;  // brake command active
  bool failsafe = false; // link lost or emergency stop
};

class LightingController {
 public:
  explicit LightingController(const LightingConfig& config) : cfg_(config) {}

  void handleInput(const DriverInput& input, uint32_t nowMs);
  LightOutputs update(const VehicleLightStatus& status, uint32_t nowMs);
  void resetModes();

 private:
  enum class Turn : uint8_t { Off, Left, Right };

  bool blinkOn(uint32_t nowMs) const;

  LightingConfig cfg_;
  Turn turn_ = Turn::Off;
  bool headlights_ = false;
  bool hazard_ = false;
  bool reverseToggle_ = false;
  bool failsafeWasActive_ = false;
  uint32_t blinkStartMs_ = 0;

  float decelRef_ = 0.0f;
  uint32_t decelRefMs_ = 0;
  uint32_t decelHoldStartMs_ = 0;
  bool decelHolding_ = false;
};
