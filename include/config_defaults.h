// =============================================================================
//  SlipAngle - THE configuration file.
//
//  Every pin, pulse width, curve, timing and safety setting lives here.
//  src/Config.h only turns these values into typed structs and rejects unsafe
//  combinations at compile time.
//
//  "ASSUMED" = a conservative guess that you must check against your hardware.
// =============================================================================
#pragma once

#include <stdint.h>

#include "Types.h"

namespace cfg {

// ---------------------------------------------------------------------------
// GPIO (ESP32-WROVER-E). Avoids 6-11 (flash), 16-17 (PSRAM), 34-39 (input
// only) for outputs, and the strapping pins 0, 2, 5, 12, 15.
// ---------------------------------------------------------------------------
namespace pins {
constexpr int kEsc = 25;             // ESC signal. Add 10k pull-down to GND.
constexpr int kSteeringServo = 26;   // Servo 1 signal
constexpr int kAuxServo = 27;        // Servo 2 signal
constexpr int kHeadlights = 18;      // MOSFET gate
constexpr int kBrakeLights = 19;     // MOSFET gate
constexpr int kLeftIndicator = 21;   // MOSFET gate
constexpr int kRightIndicator = 22;  // MOSFET gate
constexpr int kReverseLights = 23;   // MOSFET gate
constexpr int kStatusLed = 13;       // Small LED + resistor. -1 = not fitted
constexpr int kImuSda = 32;          // Reserved for a future MPU6050/ICM
constexpr int kImuScl = 33;          // Reserved for a future MPU6050/ICM
constexpr int kBatteryAdc = 34;      // Input only. Used only if monitoring is on
constexpr int kForgetKeysButton = 0; // On-board BOOT button (read only)
}  // namespace pins

// ---------------------------------------------------------------------------
// PWM (LEDC). Channels 0, 2 and 4 use separate hardware timers.
// ---------------------------------------------------------------------------
constexpr uint32_t kEscPwmHz = 50;    // ASSUMED: standard RC ESC input
constexpr uint32_t kServoPwmHz = 50;  // ASSUMED: analog-servo safe
constexpr uint8_t kPwmResolutionBits = 16;
constexpr uint8_t kEscPwmChannel = 0;
constexpr uint8_t kSteeringPwmChannel = 2;
constexpr uint8_t kAuxPwmChannel = 4;

// ---------------------------------------------------------------------------
// ESC (ASSUMED values - calibrate, see docs/esc-calibration.md)
// ---------------------------------------------------------------------------
constexpr uint16_t kEscNeutralUs = 1500;
constexpr uint16_t kEscForwardMaxUs = 2000;  // full forward endpoint
constexpr uint16_t kEscReverseMaxUs = 1000;  // full reverse / full brake endpoint
constexpr bool kEscInverted = false;         // true if forward pulses are < neutral
constexpr uint16_t kEscStartOffsetUs = 40;   // skips the ESC neutral deadband

// How your ESC treats pulses below neutral. CHECK YOUR ESC MANUAL.
//   DoubleTap        : 1st pull = brake, neutral, 2nd pull = reverse (most car ESCs)
//   Direct           : below neutral = reverse immediately, no brake by pulse
//   ForwardBrakeOnly : below neutral = brake, no reverse
constexpr EscProfileType kEscProfile = EscProfileType::DoubleTap;

constexpr float kForwardLimit = 0.50f;  // fraction of full ESC range
constexpr float kReverseLimit = 0.35f;

// DoubleTap engage sequence: brake pulse -> neutral -> reverse
constexpr uint32_t kReverseBrakePulseMs = 200;
constexpr uint32_t kReverseNeutralMs = 200;
constexpr float kReverseSequenceLevel = 0.30f;  // pulse depth for the brake step
// Time at neutral before the motor may be driven the other way.
constexpr uint32_t kDirectionChangeMs = 500;

constexpr uint32_t kEscArmingMs = 3000;  // neutral hold at power-up

// ---------------------------------------------------------------------------
// Drift / driving feel
// ---------------------------------------------------------------------------
constexpr float kThrottleSensitivity = 1.0f;  // 0..1.5
constexpr float kThrottleExpo = 0.30f;        // 0 = linear, 1 = fully cubic
constexpr float kThrottleRampUpPerSec = 2.5f;    // full-scale units per second
constexpr float kThrottleRampDownPerSec = 4.0f;  // full-scale units per second
constexpr float kBrakeStrength = 0.70f;          // 0..1
constexpr float kSteeringSensitivity = 1.0f;     // 0..1.5
constexpr float kSteeringExpo = 0.25f;           // 0..1

// Gyro countersteer assist. No IMU driver is included: keep 0 until you add one.
constexpr float kGyroAssistGain = 0.0f;
constexpr float kGyroReferenceDps = 250.0f;  // yaw rate giving full correction
constexpr float kGyroAssistLimit = 0.40f;    // max correction, fraction of travel
constexpr float kGyroMaxYawDps = 360.0f;     // commanded yaw at full stick

// ---------------------------------------------------------------------------
// Steering servo (ASSUMED endpoints - set them with the linkage watched)
// ---------------------------------------------------------------------------
constexpr uint16_t kSteerLeftUs = 1200;
constexpr uint16_t kSteerCenterUs = 1500;
constexpr uint16_t kSteerRightUs = 1800;
constexpr int16_t kSteerTrimUs = 0;
constexpr bool kSteerReversed = false;
constexpr float kSteerMaxFraction = 1.0f;    // maximum steering angle, 0..1
constexpr float kSteerRatePerSec = 8.0f;     // 1.0 = center to full lock

// ---------------------------------------------------------------------------
// Auxiliary servo. Mechanical purpose unknown, so it is OFF by default.
// ---------------------------------------------------------------------------
constexpr bool kAuxEnabled = false;
constexpr uint16_t kAuxMinUs = 1200;
constexpr uint16_t kAuxMaxUs = 1800;
constexpr uint16_t kAuxPositionsUs[3] = {1500, 1300, 1700};  // Square cycles these

// ---------------------------------------------------------------------------
// Lighting
// ---------------------------------------------------------------------------
constexpr float kBlinkHz = 1.5f;
constexpr float kDecelBrakeLightDrop = 0.25f;  // throttle drop that lights brakes
constexpr uint32_t kDecelWindowMs = 150;
constexpr uint32_t kBrakeLightHoldMs = 300;
constexpr bool kHazardsOnFailsafe = true;

// ---------------------------------------------------------------------------
// Controller and safety
// ---------------------------------------------------------------------------
constexpr uint32_t kFailsafeTimeoutMs = 500;  // max age of the last report
constexpr uint32_t kArmHoldMs = 1000;         // hold the arm buttons this long
constexpr float kArmTriggerMax = 0.05f;       // triggers must be below this to arm
constexpr uint32_t kButtonDebounceMs = 30;
constexpr float kStickDeadzone = 0.08f;
constexpr float kTriggerDeadzone = 0.04f;
constexpr uint32_t kWatchdogTimeoutS = 3;
constexpr uint32_t kControlPeriodMs = 10;  // 100 Hz control loop
constexpr bool kRequirePs4 = true;         // reject other controller types
constexpr uint32_t kForgetKeysHoldMs = 3000;

// ---------------------------------------------------------------------------
// Controller mapping (PS4 names)
// ---------------------------------------------------------------------------
namespace mapping {
constexpr Button kLeftIndicator = Button::DpadLeft;
constexpr Button kRightIndicator = Button::DpadRight;
constexpr Button kHazard = Button::Circle;
constexpr Button kHeadlights = Button::Cross;
constexpr Button kReverseLight = Button::Triangle;
constexpr Button kAuxServo = Button::Square;
constexpr Button kEmergencyStop = Button::Options;
constexpr Button kResetLights = Button::Share;
// Arming: hold BOTH with triggers released.
constexpr Button kArmA = Button::L1;
constexpr Button kArmB = Button::R1;
// Reverse: hold this and press L2.
constexpr Button kReverseModifier = Button::L1;
constexpr Axis kSteeringAxis = Axis::LeftX;
constexpr Axis kThrottleAxis = Axis::R2;
constexpr Axis kBrakeAxis = Axis::L2;
}  // namespace mapping

// ---------------------------------------------------------------------------
// Power monitoring (optional, needs a resistor divider on kBatteryAdc)
// ---------------------------------------------------------------------------
constexpr bool kBatteryMonitorEnabled = false;
constexpr float kBatteryDividerRatio = 4.03f;  // ASSUMED: 100k / 33k
constexpr float kBatteryLowVolts = 6.6f;       // ASSUMED: 2S LiPo

constexpr uint32_t kSerialBaud = 115200;

}  // namespace cfg
