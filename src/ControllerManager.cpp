#include "ControllerManager.h"

#include <Arduino.h>

void ControllerManager::begin(bool requirePs4) {
  requirePs4_ = requirePs4;
  BP32.setup([this](ControllerPtr c) { onConnect(c); },
             [this](ControllerPtr c) { onDisconnect(c); });
  BP32.enableVirtualDevice(false);  // no separate "mouse" for the touchpad
  BP32.enableNewBluetoothConnections(true);
}

void ControllerManager::onConnect(ControllerPtr ctl) {
  const int type = ctl->getProperties().type;
  // Non-gamepads are also ignored in poll(), so they can never arm the car.
  if (pad_ != nullptr ||
      (requirePs4_ && type != Controller::CONTROLLER_TYPE_PS4Controller)) {
    Serial.printf("[BT] rejected controller (type %d)\n", type);
    ctl->disconnect();
    return;
  }
  pad_ = ctl;
  colourPending_ = true;
  BP32.enableNewBluetoothConnections(false);
  Serial.printf("[BT] controller connected (type %d)\n", type);
}

void ControllerManager::onDisconnect(ControllerPtr ctl) {
  if (ctl != pad_) return;
  pad_ = nullptr;
  BP32.enableNewBluetoothConnections(true);
  Serial.println("[BT] controller disconnected");
}

bool ControllerManager::convert(ControllerPtr ctl, ControllerState& out) {
  const int32_t x = ctl->axisX();
  const int32_t rx = ctl->axisRX();
  const int32_t brake = ctl->brake();
  const int32_t throttle = ctl->throttle();
  // Reject reports outside Bluepad32's documented ranges.
  if (x < -512 || x > 512 || rx < -512 || rx > 512 || brake < 0 || brake > 1023 ||
      throttle < 0 || throttle > 1023) {
    return false;
  }
  out.leftX = x / 512.0f;
  out.rightX = rx / 512.0f;
  out.l2 = brake / 1023.0f;
  out.r2 = throttle / 1023.0f;

  uint32_t b = 0;
  const uint8_t dpad = ctl->dpad();
  if (ctl->a()) b |= buttonBit(Button::Cross);
  if (ctl->b()) b |= buttonBit(Button::Circle);
  if (ctl->x()) b |= buttonBit(Button::Square);
  if (ctl->y()) b |= buttonBit(Button::Triangle);
  if (ctl->l1()) b |= buttonBit(Button::L1);
  if (ctl->r1()) b |= buttonBit(Button::R1);
  if (ctl->miscSelect()) b |= buttonBit(Button::Share);
  if (ctl->miscStart()) b |= buttonBit(Button::Options);
  if (dpad & DPAD_UP) b |= buttonBit(Button::DpadUp);
  if (dpad & DPAD_DOWN) b |= buttonBit(Button::DpadDown);
  if (dpad & DPAD_LEFT) b |= buttonBit(Button::DpadLeft);
  if (dpad & DPAD_RIGHT) b |= buttonBit(Button::DpadRight);
  out.buttons = b;
  return true;
}

ControllerSnapshot ControllerManager::poll() {
  BP32.update();  // also runs the connect / disconnect callbacks

  ControllerSnapshot snap;
  snap.connected = pad_ != nullptr && pad_->isConnected();
  if (snap.connected && pad_->hasData() && pad_->isGamepad()) {
    snap.newReport = convert(pad_, last_);
  }
  snap.state = last_;
  return snap;
}

void ControllerManager::forgetPairings() {
  if (pad_ != nullptr) pad_->disconnect();
  BP32.forgetBluetoothKeys();
  Serial.println("[BT] stored pairings erased");
}

void ControllerManager::showState(SafetyState state) {
  if (pad_ == nullptr || (!colourPending_ && state == shown_)) return;
  shown_ = state;
  colourPending_ = false;
  switch (state) {
    case SafetyState::Armed:
      pad_->setColorLED(0, 255, 0);  // green: motor live
      break;
    case SafetyState::EmergencyStop:
      pad_->setColorLED(255, 0, 0);  // red: stopped
      break;
    default:
      pad_->setColorLED(255, 120, 0);  // amber: not armed
      break;
  }
}
