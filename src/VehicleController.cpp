#include "VehicleController.h"

VehicleController::VehicleController(const VehicleConfig& config)
    : mapper_(config.input),
      safety_(config.safety),
      esc_(config.esc),
      steering_(config.steering),
      aux_(config.aux),
      drift_(config.drift),
      lighting_(config.lighting) {}

void VehicleController::begin(uint32_t nowMs) {
  lastMs_ = nowMs;
  esc_.forceNeutral();
  mapper_.reset();
  input_ = DriverInput();
  safety_.begin(nowMs);
}

VehicleOutputs VehicleController::update(const ControllerSnapshot& snapshot,
                                         uint32_t nowMs) {
  uint32_t dtMs = nowMs - lastMs_;
  if (dtMs > 100) dtMs = 100;  // a stalled loop must not cause a jump
  lastMs_ = nowMs;

  if (!snapshot.connected) {
    mapper_.reset();
    input_ = DriverInput();
  } else if (snapshot.newReport) {
    input_ = mapper_.update(snapshot.state, nowMs);
  }

  safety_.update(nowMs, snapshot.connected, snapshot.newReport, input_);

  if (!safety_.linkHealthy()) {
    mapper_.reset();
    input_ = DriverInput();  // never act on stale input
  }

  const DriveCommand command = drift_.compute(input_);
  esc_.update(command.esc, safety_.motorAllowed(), dtMs);

  const SafetyState state = safety_.state();
  const bool stopped =
      state == SafetyState::Failsafe || state == SafetyState::EmergencyStop;
  const bool steeringLive = safety_.linkHealthy() && state != SafetyState::Booting &&
                            state != SafetyState::EmergencyStop;
  steering_.update(steeringLive ? command.steering : 0.0f, dtMs);
  if (steeringLive && input_.auxPressed) aux_.nextPosition();

  lighting_.handleInput(input_, nowMs);
  VehicleLightStatus status;
  status.drive = esc_.drive();
  status.braking = input_.brake > 0.0f && !input_.reverseModifier;
  status.failsafe = stopped;

  // Events have been consumed; they must fire once per press.
  input_.leftPressed = input_.rightPressed = input_.hazardPressed = false;
  input_.headlightPressed = input_.reverseLightPressed = false;
  input_.auxPressed = input_.resetLightsPressed = false;

  VehicleOutputs out;
  out.escUs = esc_.pulseUs();
  out.steeringUs = steering_.pulseUs();
  out.auxUs = aux_.pulseUs();
  out.lights = lighting_.update(status, nowMs);
  out.state = state;
  return out;
}
