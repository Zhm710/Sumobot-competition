# SumoBot feasibility prototype

Status: conditional prototype. This is not a production-ready electrical design.

## Product profile

| Dimension | Current value | Status and workflow effect |
| --- | --- | --- |
| Maturity | One-off competition prototype | Lightweight behavior work; heightened power and motor checks |
| Failure consequence | Ring exit or equipment damage | Boundary behavior required; physical verification not yet run |
| Power | Ovonics 2S1P 7.4 V, 2200 mAh, 50C LiPo with balance lead | Cell count confirmed by label; 5 V rail capacity still requires validation |
| Connectivity/persistence | None | Network, OTA, cloud, credentials, and storage are not applicable |
| Inputs/outputs | 7 sensors and 2 DC motors | Sensor calibration and actuator safe state required |
| Update path | USB physical reflash | Upload is deferred until board and port are confirmed |
| Environment | Indoor competition ring | Vibration, motor noise, reflections, and narrow white border apply |

Applicability decisions:

| Activity | Decision | Reason |
| --- | --- | --- |
| Battery, motor-current, and startup safety | Required | High-current LiPo and motors can damage wiring or the driver |
| Sensor polarity/range calibration | Simplified | One-off robot, but calibration determines boundary and target behavior |
| Target compile | Required | Cheapest executable firmware check |
| Powered hardware tests | Deferred | Motor stall current, fuse rating, onboard regulator capacity, wiring, and authorization are not confirmed |
| Connectivity, OTA, cloud, security/privacy | Not applicable | No connected feature or sensitive data exists |
| Persistence and version migration | Not applicable | Firmware stores no data |
| Product maintenance/manufacturing work | Not applicable | Explicitly excluded for this one-off competition prototype |

Requirement confidence is approximately 90%, below the 98% production-intent
gate. The user explicitly requested an initial runnable framework, so this code is
bounded as a reversible feasibility prototype. Motor stall current, onboard 5 V
rail capacity, line output polarity, motor direction, sensor geometry, and turn
timing remain open. The behavior snapshot was user-confirmed on 2026-07-14.

## Assumed hardware identities

| ID | User item | Prototype assumption | Evidence status |
| --- | --- | --- | --- |
| MOD-1 | Arduino Nano | Nano V3.0-labelled classic form-factor board | Confirmed-inspection; main MCU marking and bootloader remain unreadable |
| MOD-2 | L298N motor driver | HW-560-MH board with ST L298N and onboard 78M05 regulator | L298N confirmed-inspection; 78M05 user-stated from close inspection |
| MOD-3 | Four-pin ultrasonic sensor | HC-SR04 VCC/TRIG/ECHO/GND module | Confirmed-inspection from PCB marking and pin labels |
| MOD-4 | Three-pin infrared sensor | CE09445-like LM393 digital reflective module | Image inspection; exact board still unconfirmed |
| MOD-5 | JGA25-370 DC6V 130RPM | Two brushed gear motors, label dated 2025-06-11 | Confirmed-inspection; manufacturer and stall current unknown |
| MOD-6 | 2200 mAh 50C LiPo | Ovonics 2S1P, 7.4 V, 16.28 Wh, 2200 mAh, 50C with 3-pin balance lead | Confirmed-inspection from battery label and photo |
| MOD-7 | Inline fuse | 3 A, exact fuse type unknown | User-stated |

Keep all modules as complete boards. Do not replace them with bare IC circuits for
this prototype.

## Power connection - confirm before connecting the battery

Available-parts feasibility power tree, conditional on a 5 V rail load test:

```text
LiPo + -> switch and 3 A fuse -> L298N +12V input
LiPo - --------------------------------------> L298N GND
L298N onboard regulated +5V output ----------> Nano 5V and sensor VCC
Common GND ----------------------------------> Nano and every sensor GND
```

All grounds must be common. Do not connect the raw LiPo to the Nano 5V pin. The
photographed HW-560-MH board contains an onboard regulator and a nearby jumper, but
the photographed regulator is user-identified as 78M05. No authoritative
HW-560-MH board manual was found, so the power jumper function remains a board-level
inference. If its silkscreen is `5V_EN`, keep it installed when using the board's
+5 V terminal as an output. Do not connect an external 5 V source to that terminal
in this configuration.

ST specifies the L78M05 family for up to 0.5 A only with adequate heat sinking, with
a typical 2 V dropout; its 5 V table is specified from 7 V input for loads up to
350 mA. This makes a full/nominal 2S pack plausible, but low-battery margin and this
board's thermal margin remain unproven. The user has no multimeter, so the proposed
4.75-5.25 V loaded-rail test is blocked. If resets or overheating occur, add a
separate regulated 5 V supply rather than treating the onboard rail as verified.

Primary evidence: ST L78M datasheet, Rev 24, Table 3, page 7:
https://www.st.com/resource/en/datasheet/l78m.pdf

During USB programming, keep the motor battery path switched off and disconnect the
L298N +5 V output from the logic 5 V bus so USB power cannot back-feed the unpowered
driver board. Keep the sensors on the Nano 5 V bus for USB-only sensor tests. Do not
assume a Nano clone safely accepts USB 5 V and an external 5 V rail at the same time;
use one logic source until the exact Nano power schematic is confirmed. If the L298N module
does not already hold `ENA` and `ENB` low when their jumpers are removed, add suitable
pull-downs so the motors remain disabled while the Nano resets.

The photographed pack is confirmed as 2S1P, 7.4 V nominal; a standard fully charged
2S LiPo reaches 8.4 V. This is the intended motor-supply input for the current
prototype. PWM reduces average motor voltage but is not a reliable motor-current
limiter.

The LiPo 50C rating can supply far more current than the Nano, wiring, or L298N can
tolerate. Select fuse/current protection from the measured motor stall current and
driver/module limits. Charge the pack only with a charger suitable for its chemistry
and cell count, outside this robot circuit.

## Canonical signal and load connections

Remove the L298N `ENA` and `ENB` jumpers so D5 and D6 can supply PWM.

| From | To | Function |
| --- | --- | --- |
| Nano D5 | L298N ENA | Left motor PWM |
| Nano D4 | L298N IN1 | Left motor direction 1 |
| Nano D7 | L298N IN2 | Left motor direction 2 |
| L298N OUT1/OUT2 | Left motor wires | Swap wires or change firmware inversion if needed |
| Nano D6 | L298N ENB | Right motor PWM |
| Nano D8 | L298N IN3 | Right motor direction 1 |
| Nano D9 | L298N IN4 | Right motor direction 2 |
| L298N OUT3/OUT4 | Right motor wires | Swap wires or change firmware inversion if needed |
| Nano D10/D11 | Front-left ultrasonic TRIG/ECHO | Sensor angled about 30-40 degrees left |
| Nano D12/A0 | Front-center ultrasonic TRIG/ECHO | Sensor faces forward |
| Nano A1/A2 | Front-right ultrasonic TRIG/ECHO | Sensor angled about 30-40 degrees right |
| Nano A3/A4 | Rear ultrasonic TRIG/ECHO | Sensor faces rearward |
| Nano A5 | Front-left IR OUT | White boundary input |
| Nano D2 | Front-right IR OUT | White boundary input |
| Nano D3 | Rear IR OUT | White boundary input |
| Regulated 5 V/GND | Every ultrasonic VCC/GND | Check physical pin order on each PCB |
| Regulated 5 V/GND | Every IR VCC/GND | Use actual VCC/GND/OUT silkscreen, not photo orientation |

D0/D1 remain free for USB serial. D13 drives the built-in startup indicator.

## Current understanding snapshot - confirmed 2026-07-14

- Purpose: one-off autonomous sumo robot for a black circular ring with a 0.5 cm
  white boundary, using a front scoop and two rear drive wheels.
- Startup: keep both motor enables low for 10 seconds after power-on, then enter
  autonomous operation without a button or remote start.
- Runtime priority: any white boundary input, then any front opponent, then a rear
  opponent, then slow forward arc search.
- Front opponent: use the left, center, and right HC-SR04 readings continuously to
  steer toward the target; initial detection limit is 80 cm.
- Rear opponent: only when no front target is present, turn in place until a front
  sensor reacquires the target after a minimum turn, or until the maximum turn time;
  initial rear detection limit is 60 cm.
- Front boundary: disable drive briefly, reverse, then pivot away from the triggered
  front sensor. Rear boundary: disable drive briefly, move forward, then pivot.
- Simultaneous front and rear boundary: stop and pivot rather than command forward
  or reverse motion.
- No opponent: drive a slow forward arc; its direction may change after an escape
  or rear-target turn.
- Non-goals: wireless control, cloud, OTA, persistent settings, product maintenance,
  manufacturing, and charging through the robot.
- Open physical parameters: motor polarity, white-output polarity, PWM values,
  escape durations, rear-turn timing, sensor angles/heights, motor stall current,
  and loaded 5 V rail behavior.
- User confirmation: confirmed; no obvious errors reported.

## Implemented behavior and proposed acceptance

| ID | Behavior | Firmware means | Verification status |
| --- | --- | --- | --- |
| REQ-1 | Front line has highest priority | Stop, reverse, then pivot away from the triggered side | Target build passed; physical ring test not run |
| REQ-2 | Rear line prevents reversing out | Stop, move forward, then pivot | Target build passed; physical ring test not run |
| REQ-3 | Three front ranges steer toward an opponent with priority over rear target | Sequential scan and left/right distance weighting | Target build passed; physical tracking not run |
| REQ-4 | Rear opponent causes a turn only when no front target exists | Minimum turn, front reacquisition, and maximum timeout | Target build passed; turn timing not calibrated |
| REQ-5 | Outputs stay disabled at boot | 10 second startup state with ENA/ENB low | Target build passed; hardware not run |
| REQ-6 | Missing echo cannot block control indefinitely | 7.2 ms `pulseIn` timeout and stale-reading rejection | Target build passed; unplugged-sensor test not run |
| REQ-7 | No target produces slow forward search | Differential forward PWM creates a slow arc | Target build passed; physical motion not run |

Latest clean-build evidence on 2026-07-16: `platformio run` for `nanoatmega328`
completed successfully after `platformio run --target clean`. Firmware used 5,636
bytes Flash (18.3%) and 276
bytes RAM (13.5%). Four `unused parameter` warnings came from the bundled Arduino
AVR core `new.cpp` under `-Wextra`; no warning was emitted from `src/main.cpp`.

Proposed physical acceptance points, pending user confirmation:

- With wheels lifted, positive left/right commands rotate both wheels forward.
- On black, each line bit is `0`; on white, only the corresponding bit becomes `1`.
- Any front white input interrupts search/attack and starts the escape sequence.
- A rear white input interrupts reverse motion before the rear wheel line crosses the border.
- A target moved left-center-right causes left-straight-right steering respectively.
- A rear target starts a turn and exits after front reacquisition or its maximum timeout.
- Ten repeated edge approaches at the intended attack speed produce zero ring exits.

Compilation is not evidence that the wiring, current, polarity, sensing, turn angle,
or ring-exit behavior is correct. First powered tests must use lifted wheels and a
current-limited source where practical.

## First tuning points

Edit the `Config` block near the top of `src/main.cpp`:

- `kWhiteLevel`: set to `HIGH` if white reads as `0` in telemetry.
- `kLeftMotorReversed` and `kRightMotorReversed`: correct wheel direction.
- `kFrontDetectCm` and `kRearDetectCm`: target detection range.
- `kChargeSpeed`, `kEdgeEscapeSpeed`, `kSearchInnerSpeed`, and `kSearchOuterSpeed`: motor PWM.
- `kFrontReverseMs`, `kEdgePivotMs`, `kRearTurnMinMs`, and `kRearTurnMaxMs`: maneuver timing.
