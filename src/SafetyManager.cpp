#include "SafetyManager.h"

const char* toString(SafetyState s) {
  switch (s) {
    case SafetyState::Booting:
      return "BOOTING";
    case SafetyState::Disarmed:
      return "DISARMED";
    case SafetyState::Armed:
      return "ARMED";
    case SafetyState::Failsafe:
      return "FAILSAFE";
    case SafetyState::EmergencyStop:
      return "E-STOP";
  }
  return "?";
}

void SafetyManager::begin(uint32_t nowMs) {
  bootMs_ = nowMs;
  haveReport_ = false;
  linkHealthy_ = false;
  enter(SafetyState::Booting);
}

void SafetyManager::enter(SafetyState s) {
  state_ = s;
  arming_ = false;
  armReleasedSeen_ = false;
}

void SafetyManager::emergencyStop() {
  if (state_ != SafetyState::EmergencyStop) enter(SafetyState::EmergencyStop);
}

void SafetyManager::update(uint32_t nowMs, bool connected, bool newReport,
                           const DriverInput& input) {
  if (!connected) {
    haveReport_ = false;
  } else if (newReport) {
    haveReport_ = true;
    lastReportMs_ = nowMs;
  }
  linkHealthy_ =
      connected && haveReport_ && (nowMs - lastReportMs_) <= cfg_.failsafeTimeoutMs;
  // A stale report must not become "fresh" again when millis() wraps.
  if (!linkHealthy_) haveReport_ = false;

  if (linkHealthy_ && input.emergencyStop) emergencyStop();

  switch (state_) {
    case SafetyState::Booting:
      if (nowMs - bootMs_ >= cfg_.bootHoldMs) enter(SafetyState::Disarmed);
      return;

    case SafetyState::EmergencyStop:
      if (!linkHealthy_) {
        arming_ = false;
        armReleasedSeen_ = false;
        return;  // stays latched through disconnects
      }
      break;

    case SafetyState::Failsafe:
      if (linkHealthy_) enter(SafetyState::Disarmed);
      return;

    case SafetyState::Disarmed:
    case SafetyState::Armed:
      if (!linkHealthy_) {
        enter(SafetyState::Failsafe);
        return;
      }
      if (state_ == SafetyState::Armed) return;
      break;
  }

  // Disarmed or EmergencyStop with a healthy link: watch for the arm gesture.
  if (!input.armButtons) {
    armReleasedSeen_ = true;
    arming_ = false;
    return;
  }
  const bool triggersIdle =
      input.throttle <= cfg_.armTriggerMax && input.brake <= cfg_.armTriggerMax;
  if (!armReleasedSeen_ || !triggersIdle || input.emergencyStop) {
    arming_ = false;
    return;
  }
  if (!arming_) {
    arming_ = true;
    armStartMs_ = nowMs;
  } else if (nowMs - armStartMs_ >= cfg_.armHoldMs) {
    enter(SafetyState::Armed);
  }
}
