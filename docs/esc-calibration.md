# ESC and servo calibration

**Wheels off the ground. Be ready to unplug the battery.**

## 1. Pick the ESC profile

Read your ESC manual and set `kEscProfile`:

| Behaviour described in the manual | Profile |
|---|---|
| Forward / brake / reverse: first pull brakes, second pull reverses | `DoubleTap` |
| Forward / reverse with no brake: reverses immediately | `Direct` |
| Forward / brake only (race mode) | `ForwardBrakeOnly` |

A wrong profile can make the car reverse when you meant to brake.

With `DoubleTap`, only the first brake after driving forward sends a brake pulse. A
second pull without throttle in between gives neutral, so it cannot turn into reverse.
With `Direct`, braking is neutral only; enable the ESC's drag brake if it has one.

## 2. Teach the ESC its endpoints

Calibration steps differ by ESC; follow the manual's button and beep sequence. The
firmware must be armed to send full pulses, and output is limited by
`kForwardLimit`, `kReverseLimit` and `kBrakeStrength`. For calibration only:

1. Set `kForwardLimit`, `kReverseLimit` and `kBrakeStrength` to `1.0`, motor
   **disconnected** if your ESC allows calibration that way.
2. Arm, then give neutral, full R2 and full L2 when the ESC asks. For the reverse
   endpoint use L1 + L2.
3. Restore the limits.

Easier alternative: many ESCs accept a standard 1000 / 1500 / 2000 µs range without
calibration, or can be calibrated with a servo tester.

## 3. Check behaviour

1. Power up: the motor must not move.
2. Arm and ease R2: smooth forward. If it runs backwards, swap the motor leads or set
   `kEscInverted`.
3. If the motor starts late, raise `kEscStartOffsetUs`; if it creeps, adjust
   `kEscNeutralUs`.
4. Brake, then L1 + L2 for reverse.
5. While driving, switch the controller off: the motor must stop within about 0.5 s.
6. Press Options while driving: immediate stop.

## Steering servo

1. Remove the servo horn or linkage first.
2. Set `kSteerCenterUs` / `kSteerTrimUs` so the wheels point straight.
3. Move `kSteerLeftUs` and `kSteerRightUs` outwards in 25 µs steps until just before
   the linkage binds. Set `kSteerReversed` if left and right are swapped.
