// Driving feel for a RWD drift car: curves, sensitivity, brake strength and
// optional gyro countersteer. Ramps are applied by ESCController and rate
// limiting / trim / maximum angle by SteeringController.
//
// This is NOT traction control: the car has no wheel-speed sensors.
#pragma once

#include <stdint.h>

#include "ESCController.h"
#include "InputMapper.h"

// Implement this for an MPU6050 / ICM driver. read() must not block.
class IGyroSource {
 public:
  virtual ~IGyroSource() = default;
  // Yaw rate in degrees/second, positive = turning right. false = no data.
  virtual bool read(float& yawRateDps) = 0;
};

struct DriftConfig {
  float throttleSensitivity;
  float throttleExpo;
  float brakeStrength;
  float steeringSensitivity;
  float steeringExpo;
  float gyroGain;
  float gyroReferenceDps;
  float gyroLimit;
  float gyroMaxYawDps;
};

struct DriveCommand {
  float steering = 0.0f;  // -1..1
  EscCommand esc;
};

class DriftControl {
 public:
  explicit DriftControl(const DriftConfig& config) : cfg_(config) {}

  void setGyro(IGyroSource* gyro) { gyro_ = gyro; }
  DriveCommand compute(const DriverInput& input);

 private:
  float countersteer(float steering);

  DriftConfig cfg_;
  IGyroSource* gyro_ = nullptr;
};
