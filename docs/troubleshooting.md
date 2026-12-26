# Troubleshooting

Open the serial monitor at 115200 baud; connection and safety state changes are logged.

| Symptom | Likely cause and fix |
|---|---|
| Controller will not pair | Hold Share then PS until double-flashing. Hold BOOT 3 s to erase old pairings. Check the DS4 is not paired to a console nearby that is on. |
| Controller rejected | Not a PS4 controller: see `kRequirePs4`. |
| Will not arm | Release both triggers, release L1/R1, then hold both for 1 s. Wait 3 s after power-up. |
| Armed but motor silent | ESC not armed or calibrated, no common ground, wrong signal pin. |
| Drops to FAILSAFE while driving | Weak ESP32 supply, motor noise, antenna shielded by the chassis. Some clone controllers report only on change; use a genuine DS4. |
| Resets or `BROWNOUT` in the log | ESP32 supply sagging: separate regulator, larger capacitor. |
| `WATCHDOG` in the log | Control loop hung; capture the serial output. |
| Brake reverses the car | Wrong `kEscProfile`. |
| Second brake pull does nothing | Intentional with `DoubleTap`, to avoid accidental reverse. |
| Servo jitter | Missing common ground, weak servo supply. |
| Square does nothing | Auxiliary servo is disabled (`kAuxEnabled`). |
| LEDs glow during boot | Missing gate pull-down. |
| Build fails on a `static_assert` | A setting in `config_defaults.h` is unsafe; the message names it. |
