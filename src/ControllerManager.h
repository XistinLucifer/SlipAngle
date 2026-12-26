// Bluepad32 adapter: pairing, connection state and report conversion.
#pragma once

#include <Bluepad32.h>

#include "SafetyManager.h"
#include "Types.h"

class ControllerManager {
 public:
  void begin(bool requirePs4);
  // Call once per control cycle. Never blocks.
  ControllerSnapshot poll();
  void forgetPairings();
  // Shows the safety state on the controller's light bar.
  void showState(SafetyState state);

 private:
  void onConnect(ControllerPtr ctl);
  void onDisconnect(ControllerPtr ctl);
  static bool convert(ControllerPtr ctl, ControllerState& out);

  ControllerPtr pad_ = nullptr;
  ControllerState last_;
  bool requirePs4_ = true;
  bool colourPending_ = true;
  SafetyState shown_ = SafetyState::Booting;
};
