// DriftControl, ESC and steering behaviour.
#include <unity.h>

#include "Config.h"

void setUp() {}
void tearDown() {}

namespace {

VehicleConfig config() { return cfg::makeVehicleConfig(); }

DriverInput input(float steer, float throttle, float brake, bool reverse = false) {
  DriverInput in;
  in.steer = steer;
  in.throttle = throttle;
  in.brake = brake;
  in.reverseModifier = reverse;
  return in;
}

EscCommand command(float throttle, float brake = 0.0f, bool reverse = false) {
  EscCommand c;
  c.throttle = throttle;
  c.brake = brake;
  c.reverse = reverse;
  return c;
}

void run(ESCController& esc, const EscCommand& c, uint32_t ms) {
  for (uint32_t t = 0; t < ms; t += 10) esc.update(c, true, 10);
}

struct FakeGyro : IGyroSource {
  float yaw = 0.0f;
  bool ok = true;
  bool read(float& out) override {
    out = yaw;
    return ok;
  }
};

}  // namespace

void test_throttle_is_proportional_and_curved() {
  DriftControl drift(config().drift);
  const float half = drift.compute(input(0, 0.5f, 0)).esc.throttle;
  TEST_ASSERT_TRUE(half > 0.0f && half < 0.5f);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, drift.compute(input(0, 1, 0)).esc.throttle);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, drift.compute(input(0, 0, 0)).esc.throttle);
}

void test_brake_beats_throttle() {
  DriftControl drift(config().drift);
  const DriveCommand c = drift.compute(input(0, 1.0f, 1.0f));
  TEST_ASSERT_EQUAL_FLOAT(0.0f, c.esc.throttle);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, cfg::kBrakeStrength, c.esc.brake);
  TEST_ASSERT_FALSE(c.esc.reverse);
}

void test_gyro_countersteers_against_excess_yaw() {
  DriftConfig dc = config().drift;
  dc.gyroGain = 0.5f;
  DriftControl drift(dc);
  FakeGyro gyro;
  gyro.yaw = 120.0f;  // rotating right while the driver asks for straight
  drift.setGyro(&gyro);
  TEST_ASSERT_TRUE(drift.compute(input(0, 0, 0)).steering < 0.0f);
  gyro.ok = false;
  TEST_ASSERT_EQUAL_FLOAT(0.0f, drift.compute(input(0, 0, 0)).steering);
}

void test_esc_starts_neutral_and_ramps() {
  ESCController esc(config().esc);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, esc.pulseUs());
  esc.update(command(1.0f), true, 10);
  TEST_ASSERT_TRUE(esc.drive() > 0.0f && esc.drive() < 0.05f);
  run(esc, command(1.0f), 2000);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, cfg::kForwardLimit, esc.drive());
  TEST_ASSERT_TRUE(esc.pulseUs() <= cfg::kEscForwardMaxUs);
}

void test_esc_not_allowed_is_neutral_at_once() {
  ESCController esc(config().esc);
  run(esc, command(1.0f), 1000);
  esc.update(command(1.0f), false, 10);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, esc.pulseUs());
}

void test_brake_only_pulses_after_forward_drive() {
  ESCController esc(config().esc);
  // Never driven forward: a pull could mean "reverse" to the ESC.
  esc.update(command(0, 0.7f), true, 10);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, esc.pulseUs());
  run(esc, command(1.0f), 500);
  esc.update(command(0, 0.7f), true, 10);
  TEST_ASSERT_TRUE(esc.pulseUs() < cfg::kEscNeutralUs);
  // Release then pull again: must not reverse a double-tap ESC.
  run(esc, command(0), 100);
  esc.update(command(0, 0.7f), true, 10);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, esc.pulseUs());
  TEST_ASSERT_TRUE(esc.braking());
}

void test_double_tap_reverse_sequence() {
  ESCController esc(config().esc);
  run(esc, command(1.0f), 1000);
  const EscCommand rev = command(1.0f, 0, true);
  bool sawBrake = false, sawNeutralAfterBrake = false;
  uint32_t firstBelowMs = 0;
  for (uint32_t t = 0; t < 2000; t += 10) {
    esc.update(rev, true, 10);
    if (esc.pulseUs() < cfg::kEscNeutralUs && !sawBrake) {
      sawBrake = true;
      firstBelowMs = t;
    }
    if (sawBrake && esc.pulseUs() == cfg::kEscNeutralUs) sawNeutralAfterBrake = true;
  }
  TEST_ASSERT_TRUE(sawBrake);
  TEST_ASSERT_TRUE(sawNeutralAfterBrake);
  TEST_ASSERT_TRUE(firstBelowMs >= cfg::kDirectionChangeMs);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -cfg::kReverseLimit, esc.drive());
}

void test_aborted_reverse_does_not_let_brake_reverse() {
  ESCController esc(config().esc);
  run(esc, command(1.0f), 500);
  // Let go during the brake step of the reverse sequence.
  for (int i = 0; i < 300 && esc.pulseUs() >= cfg::kEscNeutralUs; ++i) {
    esc.update(command(1.0f, 0, true), true, 10);
  }
  TEST_ASSERT_TRUE(esc.pulseUs() < cfg::kEscNeutralUs);
  run(esc, command(0), 100);
  esc.update(command(0, 0.7f), true, 10);
  TEST_ASSERT_EQUAL_UINT16(cfg::kEscNeutralUs, esc.pulseUs());
}

void test_reverse_to_forward_waits_at_neutral() {
  ESCController esc(config().esc);
  run(esc, command(1.0f, 0, true), 2000);
  uint32_t t = 0;
  for (; t < 3000; t += 10) {
    esc.update(command(1.0f), true, 10);
    if (esc.pulseUs() > cfg::kEscNeutralUs) break;
  }
  TEST_ASSERT_TRUE(t >= cfg::kDirectionChangeMs);
}

void test_direct_esc_never_brakes_below_neutral() {
  EscConfig ec = config().esc;
  ec.profile = EscProfileType::Direct;
  ESCController esc(ec);
  run(esc, command(1.0f), 500);
  esc.update(command(0, 1.0f), true, 10);
  TEST_ASSERT_EQUAL_UINT16(ec.neutralUs, esc.pulseUs());
}

void test_forward_brake_only_never_drives_on_reverse_request() {
  EscConfig ec = config().esc;
  ec.profile = EscProfileType::ForwardBrakeOnly;
  ESCController esc(ec);
  run(esc, command(1.0f, 0, true), 2000);
  TEST_ASSERT_TRUE(esc.pulseUs() <= ec.neutralUs);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, esc.drive());
}

void test_steering_is_rate_limited_and_clamped() {
  SteeringConfig sc = config().steering;
  sc.trimUs = 200;
  SteeringController steering(sc);
  steering.update(1.0f, 10);
  TEST_ASSERT_TRUE(steering.position() <= 0.081f);
  for (int i = 0; i < 100; ++i) steering.update(1.0f, 10);
  TEST_ASSERT_EQUAL_UINT16(sc.rightUs, steering.pulseUs());
  for (int i = 0; i < 100; ++i) steering.update(-1.0f, 10);
  TEST_ASSERT_TRUE(steering.pulseUs() >= sc.leftUs);
}

void test_maximum_steering_angle() {
  SteeringConfig sc = config().steering;
  sc.maxFraction = 0.5f;
  SteeringController steering(sc);
  for (int i = 0; i < 100; ++i) steering.update(1.0f, 10);
  TEST_ASSERT_EQUAL_UINT16(sc.centerUs + (sc.rightUs - sc.centerUs) / 2,
                           steering.pulseUs());
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_throttle_is_proportional_and_curved);
  RUN_TEST(test_brake_beats_throttle);
  RUN_TEST(test_gyro_countersteers_against_excess_yaw);
  RUN_TEST(test_esc_starts_neutral_and_ramps);
  RUN_TEST(test_esc_not_allowed_is_neutral_at_once);
  RUN_TEST(test_brake_only_pulses_after_forward_drive);
  RUN_TEST(test_double_tap_reverse_sequence);
  RUN_TEST(test_aborted_reverse_does_not_let_brake_reverse);
  RUN_TEST(test_reverse_to_forward_waits_at_neutral);
  RUN_TEST(test_direct_esc_never_brakes_below_neutral);
  RUN_TEST(test_forward_brake_only_never_drives_on_reverse_request);
  RUN_TEST(test_steering_is_rate_limited_and_clamped);
  RUN_TEST(test_maximum_steering_angle);
  return UNITY_END();
}
