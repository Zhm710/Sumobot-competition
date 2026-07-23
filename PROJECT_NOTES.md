# SumoBot feasibility prototype

Status: conditional prototype. This is not a production-ready electrical design.

## Product profile

| Dimension | Current value | Status and workflow effect |
| --- | --- | --- |
| Maturity | One-off competition prototype | Lightweight behavior work; heightened power and motor checks |
| Competition stream | Standard Stream | `user-stated` on 2026-07-23; 200 mm × 200 mm, 1 kg, kit/preapproval, drivetrain and 1–5 A fuse rules apply |
| Failure consequence | Ring exit or equipment damage | Boundary behavior required; physical verification not yet run |
| Power | Ovonics 2S1P 7.4 V, 2200 mAh, 50C LiPo with balance lead | Cell count confirmed by label; 5 V rail capacity still requires validation |
| Connectivity/persistence | None | Network, OTA, cloud, credentials, and storage are not applicable |
| Inputs/outputs | 4 active ultrasonic sensors (front-left/centre/right and rear), 2 front boundary sensors, and 2 DC motors | Sensor calibration, four-sensor acoustic scheduling, 5 V load validation, and actuator safe state required |
| Update path | USB physical reflash | COM14 upload confirmed with `nanoatmega328new` on 2026-07-22 |
| Environment | Official indoor competition ring: 120 cm outer diameter, 115 cm black inner diameter, 2.5 cm white border, 18 mm spray-painted MDF, and 100 cm external clearance | Vibration, motor noise, reflections, gloss, stopping distance, and permitted start orientations apply |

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

The earlier behavior snapshot was confirmed by the user, but the official rule book
introduced unresolved release constraints. Competition-intent confidence is below
the 98% gate until dimensions, mass, Standard drivetrain/component eligibility,
printed materials, scoop edge, start-position strategy, sensor geometry and boundary
calibration are confirmed. The code remains a reversible feasibility prototype.

On 2026-07-23 the user stated that all materials and the complete drivetrain are
official-kit supplied and unmodified, and that the assembled body size is compliant.
The user also stated that the complete robot was weighed and is under 1 kg. No exact
match-ready dimensions, exact mass, material record, or official scrutineering
evidence was supplied, so these remain `user-stated measurement/conditional` rather
than independently verified.

Official competition baseline: [COMPETITION_RULES_2026.md](COMPETITION_RULES_2026.md).
The live organiser document is authoritative and must be rechecked before a final
competition build because it states that rules may be adjusted.

## Assumed hardware identities

| ID | User item | Prototype assumption | Evidence status |
| --- | --- | --- | --- |
| MOD-1 | Arduino Nano | Nano V3.0-labelled ATmega328P board using the new Optiboot upload profile | Confirmed-inspection plus successful COM14 signature/read/write/verify evidence |
| MOD-2 | L298N motor driver | HW-560-MH board with ST L298N and onboard 78M05 regulator | L298N confirmed-inspection; 78M05 user-stated from close inspection |
| MOD-3 | Four four-pin ultrasonic sensors | HC-SR04 VCC/TRIG/ECHO/GND modules: front-left, front-center, front-right and rear | Three units previously confirmed-inspection; rear restoration is user-stated on 2026-07-23; four-sensor range/geometry not yet tested |
| MOD-4 | Two three-pin infrared sensors | CE09445-like LM393 digital reflective modules under the front-left and front-right chassis | Placement user-stated; exact board and white polarity still unconfirmed |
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
driver board. For USB-only sensor tests, also disconnect D4-D9 from the unpowered
L298N because the search firmware drives those pins after five seconds. Keep the
sensors on the Nano 5 V bus. Do not assume a Nano clone safely accepts USB 5 V and
an external 5 V rail at the same time; use one logic source until the exact Nano
power schematic is confirmed. If the L298N module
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
| Nano A3/A4 | Rear ultrasonic TRIG/ECHO | Sensor faces directly rearward; two consecutive sub-100-cm rear samples are required |
| Nano A5 | Front-left IR OUT | White boundary input |
| Nano D3 | Front-right IR OUT | White boundary input |
| Regulated 5 V/GND | Every ultrasonic VCC/GND | Check physical pin order on each PCB |
| Regulated 5 V/GND | Every IR VCC/GND | Use actual VCC/GND/OUT silkscreen, not photo orientation |

D0/D1 remain free for USB serial and D2 is currently unused. A3/A4 are assigned to
the rear-facing HC-SR04. D13 drives the built-in search/target indicator.

## Current understanding snapshot - updated 2026-07-23

- Purpose: one-off autonomous sumo robot for the official circular ring: 120 cm
  outer diameter, 115 cm black inner diameter and a 2.5 cm white boundary, using a
  front scoop and two rear drive wheels.
- Startup: keep both motor enables low and all ultrasonic transmitters idle for 5
  seconds after power-on, then enter autonomous operation.
- Competition priority: either front white-boundary input, then a front target
  strictly nearer than 100 cm, then the applicable search mode.
- Front opponent: use the left, center, and right HC-SR04 readings to steer slowly
  toward a candidate strictly nearer than 100 cm. Once the nearest current return is
  strictly nearer than 75 cm, command base PWM 255 while preserving steering.
- Target loss: stop through the neutral transition and enter lost-target search,
  continuously pivoting in place in one direction until a front target is reacquired
  or the rear detector starts alignment. It does not return to regular search after
  one turn.
- Regular search: after startup, pivot left for a provisional 90 degrees, then right
  180 degrees, left 180 degrees, and continue alternating. Any valid candidate
  interrupts the turn and enters slow probe/tracking.
- Rear alignment: only regular and lost-target search trigger and consume rear
  measurements. Two
  consecutive rear samples strictly nearer than 100 cm, nominally about 80 ms apart,
  enter `rear-align` without stopping or reversing the wheels. Rotation continues in
  the current direction until a front sensor reacquires a sub-100-cm candidate.
  Rear sensing never directly authorizes forward motion, probe, or attack.
- Front boundary: immediately disable both enables and clear target state, then
  reverse. Left-only white pivots right 180 degrees; right-only white pivots left
  180 degrees; simultaneous white pivots 360 degrees in either direction and then
  restarts regular search. A candidate found during the edge pivot interrupts it
  and enters probe.
- Indicator: LED off during startup/edge escape, 100 ms half-period blink during
  search, and solid on while a target is tracked.
- Non-goals: wireless control, cloud, OTA, persistent settings, product maintenance,
  manufacturing, and charging through the robot.
- Open physical parameters: motor polarity, white-output polarity, actual 90/180/360
  turn timing, search/escape PWM, reverse duration, sensor angles, motor stall
  current, and loaded 5 V rail behavior.
- User confirmation: A5 front-left, D3 front-right, both close to the floor; target
  candidate threshold is strictly below 100 cm and attack threshold strictly below
  75 cm; white polarity remains explicitly unmeasured.
- `confirmed-inspection/user-confirmed`: the Figure 2 arrow defines code-forward for
  each numbered start position. At position 1 the robot points away from the centre;
  this supersedes the earlier assumption that the front can always face the centre.

### Source image versus last uploaded image

The current source has `kBoundarySensorsEnabled = true` and implements the competition
boundary state machine. It compiled locally on 2026-07-23 but has not been uploaded.
The last uploaded and flash-verified 2026-07-22 image was the older ultrasonic-only
`CFG-INFINITE-FIELD` image with boundary override disabled. Do not assume the Nano
contains the current competition behavior until a separately authorized upload and
read-back/functional test are completed.

## Implemented behavior and proposed acceptance

| ID | Behavior | Firmware means | Verification status |
| --- | --- | --- | --- |
| REQ-1 | Either front line has highest priority | Enable-low stop, target clear, straight reverse, then side-specific pivot; simultaneous white uses a 360-degree pivot | Code enabled; physical polarity/ring test `not run` |
| REQ-2 | Three front ranges probe only targets nearer than 100 cm | Four-way sequential scan, 120 ms stale rejection, front left/right weighting, and slow approach | Code implemented; physical tracking `not run` |
| REQ-3 | A candidate nearer than 75 cm receives maximum available PWM | Nearest current target below 75 cm selects base PWM 255 while preserving steering | Code implemented; motor/current test `not run` |
| REQ-4 | Outputs remain disabled for five seconds | Startup state holds ENA/ENB low and leaves ultrasonic triggers idle | Code implemented; hardware timing `not run` |
| REQ-5 | LED communicates search and lock | 100 ms blink half-period in search; solid during target tracking | Code implemented; visual test `not run` |
| REQ-6 | Missing echo cannot block control indefinitely | 7.0 ms `pulseIn` timeout, 20 ms staggered pings, and 120 ms stale-reading rejection | Code implemented; unplugged-sensor test `not run` |
| REQ-7 | Initial/no-lock search uses the regular fan pattern | Provisional left 90, then right/left 180-degree alternating in-place turns | Code implemented; physical angle calibration `not run` |
| REQ-8 | Motor direction changes do not occur under drive | Search/track reversals pass through a 30 ms enable-low neutral state | Code implemented; current waveform test `not run` |
| REQ-9 | Target loss selects a distinct persistent search mode | Stop, then pivot continuously in one direction until a sub-100-cm return is found; never fall back to regular search | Code implemented; physical reacquisition `not run` |
| REQ-10 | Edge escape can reacquire a target | Poll all three sensors while pivoting; a sub-100-cm candidate interrupts the remaining turn and enters probe | Code implemented; bounded-ring test `not run` |
| REQ-11 | A target behind the robot can be brought into the front tracking field | In either search mode, require two consecutive rear sub-100-cm samples, preserve pivot direction, and remain in `rear-align` until a front sensor reacquires | Code implemented; rear geometry, latency, crosstalk, and reacquisition `not run` |

Current four-range source build evidence on 2026-07-23: `platformio run -e
nanoatmega328new` completed successfully with PlatformIO Atmel AVR 5.3.0,
Arduino AVR framework 5.4.0, and AVR-GCC 7.3.0. It used 6,662 bytes Flash
(21.7%) and 288 bytes RAM (14.1%); no source warning was emitted. This source
was not uploaded.

Previous uploaded-image build evidence on 2026-07-22: `platformio run -e nanoatmega328new`
completed successfully with PlatformIO Atmel AVR 5.3.0, Arduino AVR framework
5.4.0, and AVR-GCC 7.3.0. The current `CFG-INFINITE-FIELD` image used 5,154 bytes
Flash (16.8%) and 263 bytes RAM (12.8%); no source warning was emitted. The image
was uploaded and read-back verified as described below. Successful compilation
alone does not close any physical verification item.

Latest authorized upload evidence on 2026-07-22: immediately before upload, COM14 was
enumerated as USB VID:PID `0403:6001`, serial `A5069RR4A`. With the battery, L298N
external 5 V, and D4-D9 motor-control connections user-confirmed disconnected,
PlatformIO uploaded the `nanoatmega328new` image to COM14. The first attempt stalled
before returning a device signature and was terminated; a verbose retry completed
after one manual Nano reset. AVRDUDE read ATmega328P signature `0x1E950F`, wrote
5,154 bytes, read the flash back, and reported verification successful.

A subsequent seven-second USB-only serial sample repeatedly reported
`state=search line=10 cm=-,-,-`. This is inspection evidence that the active left
line bit did not enter an `edge-*` state in this build. The absent range values only
mean that no valid sub-100-cm echoes were captured during that sample. Motor motion,
target steering, physical ranging, current, and the retained boundary escape profile
remain `not run` on physical hardware.

Physical acceptance points for this revision:

- With wheels lifted, positive left/right commands rotate both wheels forward.
- For the final `kWhiteLevel`, black reports `line=00`; placing only the left/right
  sensor on white reports `10`/`01` respectively.
- Both motors remain disabled and ultrasonic triggers remain idle for the first 5 s.
- After 5 s with no target, the LED rapidly blinks and the wheels command an in-place turn.
- Either `line` bit must interrupt search/probe/attack, clear the target, and start
  the side-specific escape sequence; simultaneous white must use the 360-degree path.
- A target moved left-center-right causes left-straight-right steering respectively.
- A target at 99 cm is eligible; a target at 100 cm or farther is ignored.
- A centered target below 75 cm commands base PWM 255 to both enables.
- Losing every valid target during probe/attack enters continuous lost-target spin;
  completing one nominal revolution must not switch to regular search.
- One rear sub-100-cm sample must not change search mode. Two consecutive rear
  samples must enter `rear-align` without reversing the wheels; the robot must not
  move forward until one of the three front ranges becomes sub-100 cm.
- Rear ranging must be skipped during probe, attack, `rear-align`, and edge escape.
  The IR boundary override must preempt `rear-align`.
- Ten repeated edge approaches at the intended attack speed must produce zero ring
  exits before match release.

Compilation is not evidence that the wiring, current, polarity, sensing, turn angle,
or ring-exit behavior is correct. First powered tests must use lifted wheels and a
current-limited source where practical.

## First tuning points

Edit the `Config` block near the top of `src/main.cpp`:

- `kBoundarySensorsEnabled`: currently `true`; leave enabled for competition testing.
- `kWhiteLevel`: set to `HIGH` if white reads as `0` in telemetry.
- `kLeftMotorReversed` and `kRightMotorReversed`: correct wheel direction.
- `kCandidateLimitCm` and `kEnemyConfirmCm`: probe and attack thresholds.
- `kRearConfirmationHits`: currently two consecutive rear samples.
- `kProbeSpeed`, `kAttackSpeed`, `kPivotSpeed`, and `kEdgeReverseSpeed`: motor PWM.
- `kEdgeReverseMs`, `kTurn90Ms`, `kTurn180Ms`, and `kTurn360Ms`: provisional,
  open-loop motion timing that requires physical calibration.
