// Wires input, safety, drive and lighting together. Contains no hardware code,
// so the complete control path runs in the native unit tests.
#pragma once

#include "DriftControl.h"
#include "ESCController.h"
#include "InputMapper.h"
#include "LightingController.h"
#include "SafetyManager.h"
#include "SteeringController.h"

struct VehicleConfig {
  InputConfig input;
  SafetyConfig safety;
  EscConfig esc;
  SteeringConfig steering;
  AuxServoConfig aux;
  DriftConfig drift;
  LightingConfig lighting;
};

struct VehicleOutputs {
  uint16_t escUs = 0;
  uint16_t steeringUs = 0;
  uint16_t auxUs = 0;
  LightOutputs lights;
  SafetyState state = SafetyState::Booting;
};

class VehicleController {
 public:
  explicit VehicleController(const VehicleConfig& config);

  void begin(uint32_t nowMs);
  VehicleOutputs update(const ControllerSnapshot& snapshot, uint32_t nowMs);
  void setGyro(IGyroSource* gyro) { drift_.setGyro(gyro); }

 private:
  InputMapper mapper_;
  SafetyManager safety_;
  ESCController esc_;
  SteeringController steering_;
  AuxServo aux_;
  DriftControl drift_;
  LightingController lighting_;
  DriverInput input_;
  uint32_t lastMs_ = 0;
};
