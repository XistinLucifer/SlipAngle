# SlipAngle

Firmware for a RWD RC drift car: ESP32-WROVER-E, PlatformIO + Arduino, Bluepad32,
PS4 DualShock 4, one brushed motor on a bidirectional brushed ESC, two servos and
RC-car lighting.

> **Status:** unit tests and compilation run in GitHub Actions. **Nothing has been
> tested on physical hardware.** Pulse widths, servo endpoints and the ESC profile
> are assumptions until you calibrate them.

## Safety first

- **Wheels off the ground** for every first power-up, calibration and code change.
- Keep a way to unplug the drive battery within reach. Options on the controller is a
  software stop, not a substitute for disconnecting power.
- The ESC signal, servo signals and MOSFET gates float while the ESP32 resets. Fit the
  pull-down resistors in the [wiring guide](docs/wiring.md).
- Never connect the ESP32 to motor or battery power circuitry. Signal and ground only.
- LiPo batteries need a balance charger and a low-voltage cutoff (usually in the ESC).

## Documentation

- [Wiring, GPIO pinout and power](docs/wiring.md)
- [Hardware requirements and assumptions](docs/hardware.md)
- [ESC and servo calibration](docs/esc-calibration.md)
- [Troubleshooting](docs/troubleshooting.md)

## Controls

| Input | Function |
|---|---|
| Left stick X | Steering |
| R2 | Forward throttle (proportional) |
| L2 | Brake (proportional) |
| **Hold L1, press L2** | Reverse |
| **Hold L1 + R1 for 1 s** | Arm (triggers released) |
| D-pad Left / Right | Left / right indicator |
| Circle | Hazards |
| Cross (X) | Headlights |
| Triangle | Reverse lights on/off |
| Square | Next auxiliary servo position (servo disabled by default) |
| Options | Emergency stop |
| Share | Reset lighting |

Arming and the reverse gesture were not part of the original mapping; both are
choices made here and can be changed in `include/config_defaults.h`.

Light bar: amber = not armed, green = armed, red = emergency stop.

### Safety behaviour

- Power-up holds the ESC at neutral for 3 s, then stays **disarmed**.
- Controller loss, or no report for 500 ms, sends neutral immediately.
- A reconnect returns to disarmed. Throttle never resumes until you arm again.
- Emergency stop latches until you arm again (release L1/R1 first, then hold).
- A 3 s watchdog reboots the ESP32 if the control loop hangs.

## Pairing the DualShock 4

1. Flash the board and power it up.
2. With the controller off, hold **Share**, then hold **PS** until the light bar
   double-flashes.
3. Wait for the light bar to turn solid amber.
4. Later, just press **PS** to reconnect.

To erase stored pairings, hold the board's **BOOT** button for 3 s while the car is
not armed. Press it only after the board has started: holding BOOT during power-up
enters the flash loader instead. Only one controller is accepted at a time, and only
PS4 controllers (`kRequirePs4`).

## Building

GitHub Actions builds every push and pull request
([workflow](.github/workflows/firmware.yml)).

**Setup:** nothing to configure and no secrets are needed. If Actions is disabled,
enable it under *Settings → Actions → General*.

**Get the firmware:** open the *Actions* tab, pick a green *Firmware* run and download
the `slipangle-firmware-…` artifact. Flash the merged image at address 0:

```sh
pip install esptool==4.8.1
esptool.py --chip esp32 --port <PORT> write_flash 0x0 slipangle-merged.bin
```

Flashing the merged image also overwrites the saved Bluetooth pairing area, so pair
again afterwards.

**Build locally (optional):**

```sh
pip install platformio==6.2.0
pio test -e native            # unit tests, no hardware needed
pio run -e esp32-wrover-e     # compile
pio run -e esp32-wrover-e -t upload
pio device monitor
```

## Layout

| Path | Contents |
|---|---|
| `include/config_defaults.h` | **The** configuration file |
| `src/Config.h` | Typed config and compile-time safety checks |
| `src/main.cpp` | Hardware I/O and watchdog |
| `src/VehicleController.*` | Hardware-free control pipeline |
| `src/ControllerManager.*` | Bluepad32 / DualShock 4 |
| `src/InputMapper.*` | Button mapping, deadzones, debouncing |
| `src/SafetyManager.*` | Arming and failsafe state machine |
| `src/ESCController.*` | Ramps, brake and reverse profiles |
| `src/SteeringController.*` | Steering and auxiliary servo |
| `src/DriftControl.*` | Curves, sensitivity, gyro interface |
| `src/LightingController.*` | Non-blocking lighting |
| `src/PowerManager.*` | Reset reason, optional battery monitor |
| `test/` | Native Unity tests |

## Drift control, and what it is not

Throttle and steering curves, sensitivity, ramps, brake strength, steering rate, trim
and maximum angle are all adjustable. `IGyroSource` is a hook for countersteer assist
with a future MPU6050/ICM: no IMU driver is included and the gain is 0. There is **no
traction control**; the car has no wheel-speed sensing.
