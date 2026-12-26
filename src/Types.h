// Hardware-independent types shared by all modules.
#pragma once

#include <stdint.h>

// Physical controls, named as printed on a DualShock 4.
enum class Button : uint8_t {
  Cross,
  Circle,
  Square,
  Triangle,
  L1,
  R1,
  Share,
  Options,
  DpadUp,
  DpadDown,
  DpadLeft,
  DpadRight,
  Count
};

enum class Axis : uint8_t { LeftX, RightX, L2, R2 };

enum class EscProfileType : uint8_t { DoubleTap, Direct, ForwardBrakeOnly };

constexpr uint32_t buttonBit(Button b) { return 1UL << static_cast<uint8_t>(b); }

// One controller report, already normalised.
struct ControllerState {
  float leftX = 0.0f;   // -1 (left) .. +1 (right)
  float rightX = 0.0f;  // -1 .. +1
  float l2 = 0.0f;      // 0 .. 1
  float r2 = 0.0f;      // 0 .. 1
  uint32_t buttons = 0;

  bool pressed(Button b) const { return (buttons & buttonBit(b)) != 0; }
};

// What the controller layer tells the vehicle each control cycle.
struct ControllerSnapshot {
  bool connected = false;
  bool newReport = false;  // a fresh report arrived since the last cycle
  ControllerState state;
};
