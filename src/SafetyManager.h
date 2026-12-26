// The only module allowed to say "the motor may be driven".
//
//   Booting --(ESC neutral hold done)--> Disarmed
//   Disarmed/EmergencyStop --(deliberate arm gesture)--> Armed
//   any state --(Options)--> EmergencyStop (latched)
//   Armed/Disarmed --(link lost or stale)--> Failsafe
//   Failsafe --(link back)--> Disarmed   (never straight back to Armed)
#pragma once

#include <stdint.h>

#include "InputMapper.h"

enum class SafetyState : uint8_t { Booting, Disarmed, Armed, Failsafe, EmergencyStop };

const char* toString(SafetyState s);

struct SafetyConfig {
  uint32_t bootHoldMs;
  uint32_t failsafeTimeoutMs;
  uint32_t armHoldMs;
  float armTriggerMax;
};

class SafetyManager {
 public:
  explicit SafetyManager(const SafetyConfig& config) : cfg_(config) {}

  void begin(uint32_t nowMs);
  // connected: controller present. newReport: fresh data this cycle.
  // input is only examined while the link is healthy.
  void update(uint32_t nowMs, bool connected, bool newReport, const DriverInput& input);
  void emergencyStop();

  SafetyState state() const { return state_; }
  bool motorAllowed() const { return state_ == SafetyState::Armed; }
  bool linkHealthy() const { return linkHealthy_; }

 private:
  void enter(SafetyState s);

  SafetyConfig cfg_;
  SafetyState state_ = SafetyState::Booting;
  uint32_t bootMs_ = 0;
  uint32_t lastReportMs_ = 0;
  uint32_t armStartMs_ = 0;
  bool haveReport_ = false;
  bool linkHealthy_ = false;
  bool armReleasedSeen_ = false;  // arm buttons seen released in this state
  bool arming_ = false;
};
