# Hardware requirements and assumptions

## Required

- ESP32-WROVER-E development board (classic ESP32, needed for DualShock 4 Bluetooth
  Classic; an ESP32-S3 will **not** work)
- PS4 DualShock 4
- One brushed DC motor and one bidirectional brushed RC ESC rated for it
- Steering servo, optional second servo
- Drive battery, ESP32 regulator, servo regulator
- LEDs with resistors, 5 logic-level N-MOSFETs, pull-down resistors

## Established by the chip and libraries

- GPIO 6–11 are connected to flash, 16–17 to PSRAM on WROVER modules.
- GPIO 34–39 are input only. GPIO 0, 2, 5, 12, 15 are strapping pins.
- Bluepad32 4.1.0 is used on the Arduino-ESP32 2.x core.

## Unknown, so assumed (all configurable)

| Item | Assumed | Check |
|---|---|---|
| ESC model | unknown | Manual: reverse behaviour, BEC rating |
| ESC reverse protocol | DoubleTap | `kEscProfile` |
| ESC pulses | 1000 / 1500 / 2000 µs at 50 Hz | Calibrate |
| Steering endpoints | 1200 / 1500 / 1800 µs | Measure with linkage attached |
| Second servo purpose | unknown, disabled | `kAuxEnabled` |
| Motor, battery, gearing | unknown | Forward limit starts at 50 % |
| Flash size | 4 MB layout (also boots on larger) | Module marking |
| Battery monitor | not fitted | `kBatteryMonitorEnabled` |

PSRAM is not used and is left disabled.

## Limits of this design

- No wheel-speed or motor feedback: "stopped" is judged from commanded time at neutral,
  so a fast coasting car can still be spinning when reverse engages. Increase
  `kDirectionChangeMs` if needed.
- The firmware cannot detect a broken ESC signal wire or a failed ESC.
