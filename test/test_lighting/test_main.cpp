#include <unity.h>

#include "Config.h"

void setUp() {}
void tearDown() {}

namespace {

LightingController make() {
  return LightingController(cfg::makeVehicleConfig().lighting);
}

const uint32_t kHalf = static_cast<uint32_t>(500.0f / cfg::kBlinkHz);

}  // namespace

void test_headlight_toggle() {
  LightingController l = make();
  DriverInput in;
  in.headlightPressed = true;
  l.handleInput(in, 0);
  TEST_ASSERT_TRUE(l.update({}, 0).headlights);
  l.handleInput(in, 10);
  TEST_ASSERT_FALSE(l.update({}, 10).headlights);
}

void test_left_indicator_blinks_independently() {
  LightingController l = make();
  DriverInput in;
  in.leftPressed = true;
  l.handleInput(in, 1000);
  LightOutputs o = l.update({}, 1000);
  TEST_ASSERT_TRUE(o.left);
  TEST_ASSERT_FALSE(o.right);
  TEST_ASSERT_FALSE(l.update({}, 1000 + kHalf).left);
  TEST_ASSERT_TRUE(l.update({}, 1000 + 2 * kHalf).left);
}

void test_hazard_and_reset() {
  LightingController l = make();
  DriverInput in;
  in.hazardPressed = true;
  l.handleInput(in, 0);
  LightOutputs o = l.update({}, 0);
  TEST_ASSERT_TRUE(o.left && o.right);
  DriverInput reset;
  reset.resetLightsPressed = true;
  l.handleInput(reset, 10);
  o = l.update({}, 10);
  TEST_ASSERT_FALSE(o.left || o.right || o.headlights || o.reverse);
}

void test_brake_light_on_brake_command() {
  LightingController l = make();
  VehicleLightStatus s;
  s.braking = true;
  TEST_ASSERT_TRUE(l.update(s, 0).brake);
}

void test_brake_light_on_quick_deceleration_then_off() {
  LightingController l = make();
  VehicleLightStatus s;
  s.drive = 0.5f;
  l.update(s, 1000);
  s.drive = 0.0f;
  TEST_ASSERT_TRUE(l.update(s, 1010).brake);
  TEST_ASSERT_FALSE(l.update(s, 1010 + cfg::kBrakeLightHoldMs).brake);
}

void test_slow_deceleration_does_not_light_brakes() {
  LightingController l = make();
  VehicleLightStatus s;
  bool lit = false;
  for (int i = 0; i <= 100; ++i) {
    s.drive = 0.5f - 0.005f * i;  // 0.5 over one second
    lit = lit || l.update(s, 1000 + 10 * i).brake;
  }
  TEST_ASSERT_FALSE(lit);
}

void test_reverse_light() {
  LightingController l = make();
  VehicleLightStatus s;
  s.drive = -0.2f;
  TEST_ASSERT_TRUE(l.update(s, 0).reverse);
}

void test_failsafe_flashes_hazards() {
  LightingController l = make();
  VehicleLightStatus s;
  s.failsafe = true;
  const LightOutputs o = l.update(s, 5000);
  TEST_ASSERT_TRUE(o.left && o.right);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_headlight_toggle);
  RUN_TEST(test_left_indicator_blinks_independently);
  RUN_TEST(test_hazard_and_reset);
  RUN_TEST(test_brake_light_on_brake_command);
  RUN_TEST(test_brake_light_on_quick_deceleration_then_off);
  RUN_TEST(test_slow_deceleration_does_not_light_brakes);
  RUN_TEST(test_reverse_light);
  RUN_TEST(test_failsafe_flashes_hazards);
  return UNITY_END();
}
