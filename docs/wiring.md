# Wiring, pinout and power

## GPIO pinout

| GPIO | Function | Connects to | External part |
|---|---|---|---|
| 25 | ESC signal | ESC signal wire | 10 kΩ to GND |
| 26 | Steering servo | Servo 1 signal | 10 kΩ to GND |
| 27 | Auxiliary servo | Servo 2 signal | 10 kΩ to GND |
| 18 | Headlights | MOSFET gate | 220 Ω series, 100 kΩ to GND |
| 19 | Brake lights | MOSFET gate | 220 Ω series, 100 kΩ to GND |
| 21 | Left indicator | MOSFET gate | 220 Ω series, 100 kΩ to GND |
| 22 | Right indicator | MOSFET gate | 220 Ω series, 100 kΩ to GND |
| 23 | Reverse lights | MOSFET gate | 220 Ω series, 100 kΩ to GND |
| 13 | Status LED | Small LED | 1 kΩ series |
| 32 / 33 | Reserved: IMU SDA / SCL | (future) | |
| 34 | Battery sense (off by default) | Divider midpoint | 100 kΩ / 33 kΩ |
| 0 | Forget pairings | On-board BOOT button | |

## Diagram

```mermaid
flowchart LR
  BAT["Drive battery"] --> SW["Power switch / fuse"]
  SW --> ESC["Bidirectional brushed ESC"]
  ESC -->|motor output| M["Brushed DC motor - rear axle"]
  SW --> BEC["Servo regulator (UBEC)<br/>voltage per servo datasheet"]
  SW --> REG["5 V regulator for ESP32"]
  REG -->|5V pin| ESP["ESP32-WROVER-E board"]

  ESP -->|GPIO25 signal| ESC
  ESP -->|GPIO26 signal| S1["Servo 1: steering"]
  ESP -->|GPIO27 signal| S2["Servo 2: auxiliary"]
  BEC -->|V+| S1
  BEC -->|V+| S2

  ESP -->|GPIO18| Q1["MOSFET"] --> HL["2 x headlight"]
  ESP -->|GPIO19| Q2["MOSFET"] --> BL["2 x brake light"]
  ESP -->|GPIO21| Q3["MOSFET"] --> LI["Left indicator"]
  ESP -->|GPIO22| Q4["MOSFET"] --> RI["Right indicator"]
  ESP -->|GPIO23| Q5["MOSFET"] --> RL["Reverse light(s)"]
  ESP -->|GPIO13| ST["Status LED"]

  GND(("Common ground"))
  ESC --- GND
  BEC --- GND
  REG --- GND
  ESP --- GND
```

## One LED channel (low-side switch)

```mermaid
flowchart TB
  V["LED supply +5 V"] --> R1["Resistor for LED 1"] --> D1["LED 1"] --> Dn["MOSFET drain"]
  V --> R2["Resistor for LED 2"] --> D2["LED 2"] --> Dn
  G["ESP32 GPIO"] --> Rg["220 ohm"] --> Gate["Gate (logic-level N-MOSFET)"]
  Gate --> Rp["100 k"] --> GND["GND"]
  Src["MOSFET source"] --> GND
```

Use a MOSFET fully on at 3.3 V gate drive (for example AO3400 or IRLML6344).
The IRF520 and IRF540 are **not** suitable. Each LED needs its own resistor:
`R = (Vsupply - Vf) / I`.

## Power rules

- **ESP32:** a regulated 5 V supply into the board's 5V pin, rated 500 mA or more.
  Do not feed USB and 5V at once unless your board has a protection diode.
- **Servos:** their own supply. Drift steering servos can draw several amps at stall.
  Never power them from the ESP32 board.
- **ESC BEC:** check its voltage and continuous current before using it for anything.
  Do not assume it can run two servos and the ESP32.
- If the ESC BEC is not used, remove the **red** wire of the ESC signal lead from its
  connector (insulate it). Never join two regulator outputs.
- **Ground:** ESC, servo supply, ESP32 and LED supply share one ground. Keep motor
  current out of the signal ground path.
- **Noise:** fit suppression capacitors on the brushed motor, and 470–1000 µF near the
  servo supply connector.
