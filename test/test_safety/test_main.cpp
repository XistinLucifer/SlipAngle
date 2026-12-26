// End-to-end safety behaviour through VehicleController.
#include <math.h>
#include <unity.h>

#include "Config.h"

void setUp() {}
void tearDown() {}

namespace {

struct Rig {
  VehicleController vehicle{cfg::makeVehicleConfig()};
  uint32_t now = 0;
  ControllerSnapshot snap;
  VehicleOutputs out;

  explicit Rig(uint32_t start = 0) : now(start) {
    vehicle.begin(now);
    snap.connected = true;
    snap.newReport = true;
  }
  void run(uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 10) {
      now += 10;
      out = vehicle.update(snap, now);
    }
  }
  void buttons(uint32_t mask) { snap.state.buttons = mask; }
  void arm() {
    snap.state.r2 = 0;
    snap.state.l2 = 0;
    buttons(0);
    run(100);
    buttons(buttonBit(Button::L1) | buttonBit(Button::R1));
    run(cfg::kArmHoldMs + 100);
    buttons(0);
    run(100);
  }
  void bootAndArm() {
    run(cfg::kEscArmingMs + 100);
    arm();
  }
};

void assertState(SafetyState expected, SafetyState actual) {
  TEST_ASSERT_EQUAL_STRING(toString(expected), toString(actual));
}

}  // namespace

void test_full_throttle_at_startup_does_nothing() {
  Rig r;
  r.snap.state.r2 = 1.0f;
  r.run(cfg::kEscArmingMs + 2000);
  assertState(SafetyState::Disarmed, r.out.state);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
}

void test_arm_buttons_held_through_boot_do_not_arm() {
  Rig r;
  r.buttons(buttonBit(Button::L1) | buttonBit(Button::R1));
  r.run(cfg::kEscArmingMs + cfg::kArmHoldMs + 1000);
  assertState(SafetyState::Disarmed, r.out.state);
}

void test_cannot_arm_with_trigger_pressed() {
  Rig r;
  r.run(cfg::kEscArmingMs + 100);
  r.snap.state.r2 = 0.5f;
  r.buttons(buttonBit(Button::L1) | buttonBit(Button::R1));
  r.run(cfg::kArmHoldMs + 500);
  assertState(SafetyState::Disarmed, r.out.state);
}

void test_deliberate_arming_enables_throttle() {
  Rig r;
  r.bootAndArm();
  assertState(SafetyState::Armed, r.out.state);
  r.snap.state.r2 = 1.0f;
  r.run(500);
  TEST_ASSERT_TRUE(r.out.escUs > cfg::kEscNeutralUs);
}

void test_disconnect_is_immediate_neutral_and_no_auto_resume() {
  Rig r;
  r.bootAndArm();
  r.snap.state.r2 = 1.0f;
  r.run(1000);
  r.snap.connected = false;
  r.snap.newReport = false;
  r.run(10);
  assertState(SafetyState::Failsafe, r.out.state);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
  // Reconnect with the trigger still held.
  r.snap.connected = true;
  r.snap.newReport = true;
  r.run(3000);
  assertState(SafetyState::Disarmed, r.out.state);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
}

void test_stale_reports_trigger_failsafe() {
  Rig r;
  r.bootAndArm();
  r.snap.state.r2 = 1.0f;
  r.run(1000);
  r.snap.newReport = false;  // still "connected", but silent
  r.run(cfg::kFailsafeTimeoutMs - 20);
  assertState(SafetyState::Armed, r.out.state);
  r.run(40);
  assertState(SafetyState::Failsafe, r.out.state);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
}

void test_emergency_stop_latches() {
  Rig r;
  r.bootAndArm();
  r.snap.state.r2 = 1.0f;
  r.run(1000);
  r.buttons(buttonBit(Button::Options));
  r.run(10);
  assertState(SafetyState::EmergencyStop, r.out.state);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
  r.buttons(0);
  r.run(2000);
  assertState(SafetyState::EmergencyStop, r.out.state);
  // ...including across a disconnect.
  r.snap.connected = false;
  r.run(100);
  r.snap.connected = true;
  r.run(100);
  assertState(SafetyState::EmergencyStop, r.out.state);
  r.arm();
  assertState(SafetyState::Armed, r.out.state);
}

void test_works_across_millis_rollover() {
  Rig r(0xFFFFFFFFu - 4000u);
  r.bootAndArm();
  assertState(SafetyState::Armed, r.out.state);
  r.run(3000);
  assertState(SafetyState::Armed, r.out.state);
}

void test_button_bounce_gives_one_press() {
  Rig r;
  r.run(cfg::kEscArmingMs + 100);
  for (int i = 0; i < 4; ++i) {  // bouncing contact
    r.buttons(buttonBit(Button::Cross));
    r.run(10);
    r.buttons(0);
    r.run(10);
  }
  r.run(100);
  TEST_ASSERT_TRUE(r.out.lights.headlights);
}

void test_nan_input_is_ignored() {
  Rig r;
  r.bootAndArm();
  r.snap.state.r2 = NAN;
  r.snap.state.leftX = NAN;
  r.run(500);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, r.out.escUs);
  TEST_ASSERT_EQUAL_UINT16(cfg::kSteerCenterUs, r.out.steeringUs);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_full_throttle_at_startup_does_nothing);
  RUN_TEST(test_arm_buttons_held_through_boot_do_not_arm);
  RUN_TEST(test_cannot_arm_with_trigger_pressed);
  RUN_TEST(test_deliberate_arming_enables_throttle);
  RUN_TEST(test_disconnect_is_immediate_neutral_and_no_auto_resume);
  RUN_TEST(test_stale_reports_trigger_failsafe);
  RUN_TEST(test_emergency_stop_latches);
  RUN_TEST(test_works_across_millis_rollover);
  RUN_TEST(test_button_bounce_gives_one_press);
  RUN_TEST(test_nan_input_is_ignored);
  return UNITY_END();
}
