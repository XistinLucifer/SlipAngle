// Typed view of include/config_defaults.h plus compile-time sanity checks.
// Do not put values here: edit include/config_defaults.h.
#pragma once

#include "VehicleController.h"
#include "config_defaults.h"

namespace cfg {

inline VehicleConfig makeVehicleConfig() {
  using namespace mapping;
  VehicleConfig c;
  c.input = {{kLeftIndicator, kRightIndicator, kHazard, kHeadlights, kReverseLight,
              kAuxServo, kEmergencyStop, kResetLights, kArmA, kArmB, kReverseModifier,
              kSteeringAxis, kThrottleAxis, kBrakeAxis},
             kStickDeadzone,
             kTriggerDeadzone,
             kButtonDebounceMs};
  c.safety = {kEscArmingMs, kFailsafeTimeoutMs, kArmHoldMs, kArmTriggerMax};
  c.esc = {kEscProfile,          kEscNeutralUs,     kEscForwardMaxUs,
           kEscReverseMaxUs,     kEscInverted,      kEscStartOffsetUs,
           kForwardLimit,        kReverseLimit,     kThrottleRampUpPerSec,
           kThrottleRampDownPerSec, kReverseBrakePulseMs, kReverseNeutralMs,
           kReverseSequenceLevel, kDirectionChangeMs};
  c.steering = {kSteerLeftUs,   kSteerCenterUs,    kSteerRightUs,   kSteerTrimUs,
                kSteerReversed, kSteerMaxFraction, kSteerRatePerSec};
  c.aux = {kAuxMinUs, kAuxMaxUs,
           {kAuxPositionsUs[0], kAuxPositionsUs[1], kAuxPositionsUs[2]}};
  c.drift = {kThrottleSensitivity, kThrottleExpo,      kBrakeStrength,
             kSteeringSensitivity, kSteeringExpo,      kGyroAssistGain,
             kGyroReferenceDps,    kGyroAssistLimit,   kGyroMaxYawDps};
  c.lighting = {kBlinkHz, kDecelBrakeLightDrop, kDecelWindowMs, kBrakeLightHoldMs,
                kHazardsOnFailsafe};
  return c;
}

// --- compile-time checks ----------------------------------------------------

constexpr bool isSafeOutputPin(int p) {
  return p == 4 || p == 13 || p == 14 || p == 18 || p == 19 || p == 21 || p == 22 ||
         p == 23 || p == 25 || p == 26 || p == 27 || p == 32 || p == 33;
}

constexpr bool outputPinsValid() {
  const int out[] = {pins::kEsc,           pins::kSteeringServo,  pins::kAuxServo,
                     pins::kHeadlights,    pins::kBrakeLights,    pins::kLeftIndicator,
                     pins::kRightIndicator, pins::kReverseLights, pins::kStatusLed};
  const int n = sizeof(out) / sizeof(out[0]);
  for (int i = 0; i < n; ++i) {
    if (i == n - 1 && out[i] == -1) continue;  // status LED is optional
    if (!isSafeOutputPin(out[i])) return false;
    for (int j = i + 1; j < n; ++j) {
      if (out[i] == out[j]) return false;
    }
  }
  return true;
}

constexpr bool pulseOk(uint16_t us) { return us >= 800 && us <= 2200; }

static_assert(outputPinsValid(), "An output pin is unsafe or used twice");
static_assert(pulseOk(kEscNeutralUs) && pulseOk(kEscForwardMaxUs) &&
                  pulseOk(kEscReverseMaxUs),
              "ESC pulse outside 800-2200 us");
static_assert(kEscReverseMaxUs < kEscNeutralUs && kEscNeutralUs < kEscForwardMaxUs,
              "ESC needs reverse < neutral < forward (use kEscInverted to flip)");
static_assert(pulseOk(kSteerLeftUs) && pulseOk(kSteerCenterUs) && pulseOk(kSteerRightUs),
              "Steering pulse outside 800-2200 us");
static_assert((kSteerLeftUs < kSteerCenterUs && kSteerCenterUs < kSteerRightUs) ||
                  (kSteerLeftUs > kSteerCenterUs && kSteerCenterUs > kSteerRightUs),
              "Steering centre must lie between the endpoints");
static_assert(pulseOk(static_cast<uint16_t>(kSteerCenterUs + kSteerTrimUs)) &&
                  kSteerTrimUs > -200 && kSteerTrimUs < 200,
              "Steering trim must be within +/-200 us");
static_assert(pulseOk(kAuxMinUs) && pulseOk(kAuxMaxUs) && kAuxMinUs <= kAuxMaxUs,
              "Aux servo endpoints invalid");
static_assert(kEscPwmHz >= 40 && kEscPwmHz <= 400 && kServoPwmHz >= 40 &&
                  kServoPwmHz <= 400,
              "PWM frequency must be 40-400 Hz");
static_assert(kForwardLimit >= 0 && kForwardLimit <= 1 && kReverseLimit >= 0 &&
                  kReverseLimit <= 1,
              "Drive limits must be 0..1");
static_assert(kThrottleRampUpPerSec > 0 && kThrottleRampDownPerSec > 0 &&
                  kSteerRatePerSec > 0,
              "Ramp rates must be positive");
static_assert(kFailsafeTimeoutMs >= 100 && kFailsafeTimeoutMs <= 2000,
              "Failsafe timeout must be 100-2000 ms");
static_assert(kArmHoldMs >= 500, "Arm hold must be at least 500 ms");
static_assert(kEscArmingMs >= 1000, "ESC arming needs at least 1 s of neutral");
static_assert(kControlPeriodMs >= 5 && kControlPeriodMs <= 20,
              "Control period must be 5-20 ms");
static_assert(mapping::kArmA != mapping::kArmB, "Arming needs two different buttons");

}  // namespace cfg
