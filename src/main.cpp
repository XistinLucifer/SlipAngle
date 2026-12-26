// SlipAngle - ESP32 RWD RC drift car firmware.
// This file only moves data between hardware and VehicleController.
#include <Arduino.h>
#include <esp_task_wdt.h>

#include "Config.h"
#include "ControllerManager.h"
#include "PowerManager.h"
#include "PwmOutput.h"

namespace {

PwmOutput escPwm;
PwmOutput steeringPwm;
PwmOutput auxPwm;
ControllerManager controller;
PowerManager power;
VehicleController vehicle(cfg::makeVehicleConfig());

uint32_t lastCycleMs = 0;
uint32_t bootButtonSinceMs = 0;
bool bootButtonHandled = false;
SafetyState lastState = SafetyState::Booting;

void initLed(int pin) {
  if (pin < 0) return;
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
}

void writeLights(const LightOutputs& l) {
  digitalWrite(cfg::pins::kHeadlights, l.headlights);
  digitalWrite(cfg::pins::kBrakeLights, l.brake);
  digitalWrite(cfg::pins::kLeftIndicator, l.left);
  digitalWrite(cfg::pins::kRightIndicator, l.right);
  digitalWrite(cfg::pins::kReverseLights, l.reverse);
}

// Status LED: solid = armed, slow blink = disarmed, fast = stopped / low battery
void writeStatusLed(SafetyState state, bool batteryLow, uint32_t nowMs) {
  if (cfg::pins::kStatusLed < 0) return;
  bool on;
  if (batteryLow || state == SafetyState::Failsafe ||
      state == SafetyState::EmergencyStop) {
    on = (nowMs / 100) % 2 == 0;
  } else if (state == SafetyState::Armed) {
    on = true;
  } else {
    on = (nowMs / 500) % 2 == 0;
  }
  digitalWrite(cfg::pins::kStatusLed, on);
}

// Holding BOOT (after power-up, never while armed) erases Bluetooth pairings.
void checkForgetButton(SafetyState state, uint32_t nowMs) {
  const bool down = digitalRead(cfg::pins::kForgetKeysButton) == LOW;
  if (!down || state == SafetyState::Armed) {
    bootButtonSinceMs = 0;
    bootButtonHandled = false;
    return;
  }
  if (bootButtonSinceMs == 0) bootButtonSinceMs = nowMs;
  if (!bootButtonHandled && nowMs - bootButtonSinceMs >= cfg::kForgetKeysHoldMs) {
    controller.forgetPairings();
    bootButtonHandled = true;
  }
}

}  // namespace

void setup() {
  // ESC first: get a neutral signal on the wire as early as possible.
  escPwm.begin(cfg::pins::kEsc, cfg::kEscPwmChannel, cfg::kEscPwmHz,
               cfg::kPwmResolutionBits, cfg::kEscNeutralUs);
  steeringPwm.begin(cfg::pins::kSteeringServo, cfg::kSteeringPwmChannel,
                    cfg::kServoPwmHz, cfg::kPwmResolutionBits,
                    cfg::kSteerCenterUs + cfg::kSteerTrimUs);
  if (cfg::kAuxEnabled) {
    auxPwm.begin(cfg::pins::kAuxServo, cfg::kAuxPwmChannel, cfg::kServoPwmHz,
                 cfg::kPwmResolutionBits, cfg::kAuxPositionsUs[0]);
  }

  initLed(cfg::pins::kHeadlights);
  initLed(cfg::pins::kBrakeLights);
  initLed(cfg::pins::kLeftIndicator);
  initLed(cfg::pins::kRightIndicator);
  initLed(cfg::pins::kReverseLights);
  initLed(cfg::pins::kStatusLed);
  pinMode(cfg::pins::kForgetKeysButton, INPUT_PULLUP);

  Serial.begin(cfg::kSerialBaud);
  Serial.println("\nSlipAngle firmware");
  power.begin(cfg::kBatteryMonitorEnabled, cfg::pins::kBatteryAdc,
              cfg::kBatteryDividerRatio, cfg::kBatteryLowVolts);
  controller.begin(cfg::kRequirePs4);

  esp_task_wdt_init(cfg::kWatchdogTimeoutS, true);  // reboot if the loop hangs
  esp_task_wdt_add(nullptr);

  lastCycleMs = millis();
  vehicle.begin(lastCycleMs);
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now = millis();
  if (now - lastCycleMs < cfg::kControlPeriodMs) {
    vTaskDelay(1);  // yield to the scheduler for one tick
    return;
  }
  lastCycleMs = now;

  const ControllerSnapshot snapshot = controller.poll();
  const VehicleOutputs out = vehicle.update(snapshot, now);

  escPwm.writeUs(out.escUs);
  steeringPwm.writeUs(out.steeringUs);
  auxPwm.writeUs(out.auxUs);  // no-op when the aux servo is disabled
  writeLights(out.lights);

  power.update(now);
  writeStatusLed(out.state, power.batteryLow(), now);
  controller.showState(out.state);
  checkForgetButton(out.state, now);

  if (out.state != lastState) {
    lastState = out.state;
    Serial.printf("[SAFETY] %s\n", toString(out.state));
  }
}
