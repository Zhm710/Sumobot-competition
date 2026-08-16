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
| Inputs/outputs | 3 active ultrasonic sensors (front-left/centre/right), 2 front boundary sensors, and 2 DC motors | Complete-frame sensing, acoustic crosstalk testing, 5 V load validation, and actuator safe state required |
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

Official competition baseline: [COMPETITION_RULES_2026.md](../rules/COMPETITION_RULES_2026.md).
The live organiser document is authoritative and must be rechecked before a final
competition build because it states that rules may be adjusted.

## Assumed hardware identities

| ID | User item | Prototype assumption | Evidence status |
| --- | --- | --- | --- |
| MOD-1 | Arduino Nano | Nano V3.0-labelled ATmega328P board using the new Optiboot upload profile | Confirmed-inspection plus successful COM14 signature/read/write/verify evidence |
| MOD-2 | L298N motor driver | HW-560-MH board with ST L298N and onboard 78M05 regulator | L298N confirmed-inspection; 78M05 user-stated from close inspection |
| MOD-3 | Three active four-pin ultrasonic sensors | HC-SR04 VCC/TRIG/ECHO/GND modules: front-left, front-center and front-right | Three units confirmed-inspection; direct sequential scanning implemented, physical range/geometry/crosstalk still not tested |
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
| Nano D10/D11 | Front-left ultrasonic TRIG/ECHO | Currently mounted close to the other two and facing generally forward |
| Nano D12/A0 | Front-center ultrasonic TRIG/ECHO | Faces forward |
| Nano A1/A2 | Front-right ultrasonic TRIG/ECHO | Currently mounted close to the other two and facing generally forward |
| Nano A3 | Former rear ultrasonic TRIG | Held `OUTPUT LOW` only to silence a still-connected powered rear module; no ranging function |
| Nano A5 | Front-left IR OUT | White boundary input |
| Nano D3 | Front-right IR OUT | White boundary input |
| Regulated 5 V/GND | Every ultrasonic VCC/GND | Check physical pin order on each PCB |
| Regulated 5 V/GND | Every IR VCC/GND | Use actual VCC/GND/OUT silkscreen, not photo orientation |

D0/D1 remain free for USB serial. D2 and A4 are unused. A3 is not sampled and is
held low only as a quieting control if the removed rear module remains connected.
D13 drives the built-in search/target indicator.

## Current understanding snapshot - updated 2026-07-25

- Purpose: one-off autonomous sumo robot for the official circular ring: 120 cm
  outer diameter, 115 cm black inner diameter and a 2.5 cm white boundary, using a
  front scoop and two rear drive wheels.
- Startup: keep both motor enables low and all ultrasonic transmitters idle for 5
  seconds after power-on, then enter autonomous operation.
- Competition priority: either front white-boundary input, then a front target
  strictly nearer than 100 cm, then the applicable search mode.
- Front opponent: the three front sensors are scanned sequentially without
  multi-frame confirmation. Any valid 3–100 cm return immediately selects tracking.
  A nearest return at or below 80 cm selects attack; 81–100 cm selects slow tracking.
- Target loss: the first three-sensor scan with no 100-cm-or-nearer return immediately
  commands both motors off, then resumes in-place search after a 20 ms neutral pause.
- Regular search: after startup, continuously pivot left in place without periodic
  stops or an angle deadline. Every later search also pivots in place; a left-edge
  escape changes it to right, and a right-edge escape changes it to left.
- Rear ranging is removed. A3/A4 do not provide target input; A3 remains low only to
  prevent a physically connected rear HC-SR04 from transmitting.
- Front boundary: immediately disable both enables, then reverse until both IR
  sensors read non-white and continue reversing for 220 ms. Left-only white then
  searches right; right-only white searches left; simultaneous white uses left.
  A line that remains active for 1.5 s stops the motors until it clears.
- Indicator: LED off during startup/edge escape, 100 ms half-period blink during
  search, and solid during tracking/attack.
- Non-goals: wireless control, cloud, OTA, persistent settings, product maintenance,
  manufacturing, and charging through the robot.
- Open physical parameters: motor polarity, white-output polarity, actual edge
  180/360 turn timing, search/escape PWM, reverse duration, sensor angles, motor stall
  current, and loaded 5 V rail behavior.
- User confirmation: A5 front-left, D3 front-right, both close to the floor; target
  range is 3–100 cm and attack is at or below 80 cm. White polarity remains
  explicitly unmeasured. Every search must be an opposed-wheel in-place pivot.
- `confirmed-inspection/user-confirmed`: the Figure 2 arrow defines code-forward for
  each numbered start position. At position 1 the robot points away from the centre;
  this supersedes the earlier assumption that the front can always face the centre.

### Source image versus last uploaded image

The current source is a complete simple rewrite with three active front ranges,
immediate reactive tracking, an 80 cm attack threshold, single-scan target-loss
recovery, in-place search, side-specific boundary handling, and absolute
front-center steering priority. It builds locally but has not been uploaded.

The user stated on 2026-07-25 that the preceding four-range fixed-left image had been
uploaded and then physically observed. That test found no observed wheel reversal
and intermittent unintended forward travel. There is no retained AVRDUDE success log
for that upload, so image identity is `user-stated`; the physical symptoms remain
valid user test evidence. The latest independently retained flash read-back evidence
remains the 2026-07-22 image described below.

## Implemented behavior and proposed acceptance

| ID | Behavior | Firmware means | Verification status |
| --- | --- | --- | --- |
| REQ-1 | Either front line has highest priority | Enable-low stop, straight reverse until both clear, extra reverse, then side-specific search; simultaneous white defaults left | Code enabled; physical polarity/ring test `not run` |
| REQ-2 | Any front target from 3–100 cm is followed immediately | Three sequential readings select a center/left/right direction every scan, without multi-frame confirmation | Code implemented; false-positive/physical tracking test `not run` |
| REQ-3 | A target at or below 80 cm receives maximum available outer-wheel PWM | Nearest active front range selects attack; centered attack uses `255,255`, side attack uses `80,255` or `255,80` for steering | Code implemented; threshold and motor/current test `not run` |
| REQ-4 | Outputs remain disabled for five seconds | Startup state holds ENA/ENB low and leaves ultrasonic triggers idle | Code implemented; hardware timing `not run` |
| REQ-5 | LED communicates search and lock | 100 ms blink half-period in search; solid during target tracking | Code implemented; visual test `not run` |
| REQ-6 | Missing or abnormal echo cannot block indefinitely | 7.0 ms `pulseIn` timeout, 20 ms inter-ping gap, and rejection below 3 cm or above 100 cm | Code implemented; unplugged/noise test `not run` |
| REQ-7 | Initial/no-lock search continuously rotates left | Fixed-left in-place PWM 150 with no periodic stop, reversal, or angle deadline | Code implemented; continuous-motion and temperature test `not run` |
| REQ-8 | Motor direction changes do not occur under drive | Search/track reversals pass through a 20 ms enable-low neutral state | Code implemented; current waveform test `not run` |
| REQ-9 | Target loss stops forward motion before search | First empty scan commands `0,0`, pauses 20 ms, then starts opposed-wheel in-place search | Code implemented; physical loss/reacquisition `not run` |
| REQ-10 | Boundary always preempts search/tracking/attack | Check IR before, between, and after bounded ultrasonic pings; reverse until both clear, add 220 ms reverse, then search away from the triggering side | Code implemented; bounded-ring test `not run` |
| REQ-11 | Rear ultrasonic cannot influence motion | Rear ranging/state/telemetry removed; A3 held low only as a transmitter inhibit and A4 unused | Code implemented; rear-disconnect test `not run` |

Current simple three-range source build evidence on 2026-07-25: `platformio run`
for default environment `nanoatmega328new` completed successfully with PlatformIO
Atmel AVR 5.3.0, Arduino AVR framework 5.4.0, and AVR-GCC 7.3.0. It used 4,710 bytes
Flash (15.3%) and 206 bytes RAM (10.1%); no source warning was emitted. This source
was not uploaded and no physical behavior is claimed.

Historical four-range source build evidence on 2026-07-23: `platformio run -e
nanoatmega328new` completed successfully and used 6,662 bytes Flash (21.7%) and
288 bytes RAM (14.1%). This is retained only as prior-revision evidence.

Previous uploaded-image build evidence on 2026-07-22: `platformio run -e nanoatmega328new`
completed successfully with PlatformIO Atmel AVR 5.3.0, Arduino AVR framework
5.4.0, and AVR-GCC 7.3.0. The current `CFG-INFINITE-FIELD` image used 5,154 bytes
Flash (16.8%) and 263 bytes RAM (12.8%); no source warning was emitted. The image
was uploaded and read-back verified as described below. Successful compilation
alone does not close any physical verification item.

Latest independently retained upload evidence on 2026-07-22: immediately before upload, COM14 was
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
- After 5 s with no target, the LED rapidly blinks and the wheels continuously command
  logical `motor=-150,150`. With the wheels lifted, the physical left wheel must
  rotate backward and right wheel forward.
- Either `line` bit must interrupt search/probe/attack, clear the target, and start
  the side-specific escape sequence. Both IR sensors must become black before the
  extra 220 ms reverse. Right-only white must lead to left search; left-only white
  must lead to right search; simultaneous white must lead to the default left search.
- A single valid front return is intentionally sufficient to begin motion in this
  simplified revision. A target moved left-center-right must produce the corresponding
  left-straight-right steering without swapping the three sensor positions.
- A target at 100 cm is eligible; a target beyond 100 cm is ignored. Echoes calculated
  below 3 cm are invalid. A selected target at 81–100 cm uses track mode; at 3–80 cm
  it uses attack mode.
- The first scan with no candidate must stop forward motion, pause for 20 ms, and
  resume an opposed-wheel in-place search.
- Serial telemetry must contain exactly three `cm` fields and no rear state/hit
  field. A target placed behind the robot must not influence motion.
- Ten repeated edge approaches at the intended attack speed must produce zero ring
  exits before match release.

Compilation is not evidence that the wiring, current, polarity, sensing, turn angle,
or ring-exit behavior is correct. First powered tests must use lifted wheels and a
current-limited source where practical.

## First tuning points

Edit the `Config` block near the top of `src/main.cpp`:

- `kWhiteLevel`: set to `HIGH` if white reads as `0` in telemetry.
- `kLeftMotorReversed` and `kRightMotorReversed`: correct wheel direction.
- `kTargetCm` and `kAttackCm`: immediate tracking and attack thresholds.
- `kPingGapMs`: spacing among the three ultrasonic transmitters.
- Search, track, attack, and reverse PWM constants: wheel-speed tuning.
- `kExtraReverseMs` and `kClearLineTimeoutMs`: boundary clearance and stuck-input
  behavior.

## 2026-07-25 fixed-left search revision

- `user-confirmed`: all no-target searching now uses continuous fixed-left in-place
  rotation; the former 90°/180° alternating fan pattern is removed.
- `user-confirmed`: attack entry changes from strictly below 75 cm to strictly below
  80 cm. Candidate acquisition remains strictly below 100 cm.
- `confirmed-inspection`: the former regular-search state periodically inserted a
  30 ms motor stop and reversed direction at provisional 180/360 ms deadlines. This
  explains the observed intermittent motion; attack did not use those deadlines.
- Boundary override, left/right escape directions, tracking steering, and LED meanings
  remained unchanged in that revision.
- The user later stated this revision was uploaded and reported that the robot did
  not visibly reverse either wheel and sometimes continued moving after losing the
  target. That result supersedes the earlier `not run` status for those observations,
  but the exact uploaded image lacks retained AVRDUDE verification.
- `confirmed-build`: `platformio run` for default environment
  `nanoatmega328new` succeeded on 2026-07-25 with no compiler warning. The image uses
  6,196 bytes Flash (20.2%) and 280 bytes RAM (13.7%). This build result is not
  physical verification.

## 2026-07-25 three-front filtered revision

This intermediate revision was superseded before upload by the simple rewrite below.

- `user-confirmed`: remove every rear-ranging behavior and use only front-left,
  front-center, and front-right HC-SR04 inputs. A3 remains low solely to silence a
  still-connected rear transmitter; A4 is unused.
- `confirmed-inspection`: the preceding source accepted a single sub-100-cm return,
  treated sub-3-cm pulses as a valid 3 cm, mixed readings from different scan times,
  and latched attack throughout 80-99 cm. These defects can create false acquisition,
  wrong steering, and unintended continued forward travel.
- `user-confirmed`: target acquisition and attack entry each require the same sensor
  channel to be positive in at least two complete frames out of the latest three.
  Search stops on the first candidate while confirming. Attack enters below 80 cm
  and returns to probe at or above 85 cm.
- `user-confirmed`: the first empty complete frame immediately stops both motors; the
  old confirmation history is cleared and a returning target must be reconfirmed;
  the second consecutive empty frame enters fixed-left lost search. Search LED blinks;
  confirmed-target transition, probe, and attack LED remain solid.
- `confirmed-build`: default `nanoatmega328new` build succeeded with no compiler
  warning, using 7,312 bytes Flash (23.8%) and 313 bytes RAM (15.3%).
- `not run`: this source has not been uploaded; motor polarity, true in-place pivot,
  three-sensor crosstalk, false-positive rate, tracking, attack hysteresis, boundary
  interaction, current, and endurance remain physically unverified.

## 2026-07-25 simple three-front rewrite

- `user-confirmed`: completely replace the previous state machine with immediate
  three-front reactive tracking; do not retain multi-frame confirmation, attack
  hysteresis, rear ranging, fan search, or angle-based search.
- `user-confirmed`: startup waits 5 s; all search uses equal-magnitude opposed wheel
  commands. A 3–100 cm selected target is followed immediately, with 3–80 cm in
  attack and 81–100 cm in slow track.
- `user-confirmed`: any white line has highest priority. Reverse until both front IR
  sensors leave white, reverse 220 ms farther, then search left after right-only
  white or right after left-only white. `inferred/user-visible assumption`: both
  white uses the default left search.
- `confirmed-inspection`: a line event found during ultrasonic scanning is latched
  and immediately stops both motors. IR inputs are checked around each bounded ping
  and through each 20 ms inter-ping interval.
- `confirmed-build`: default `nanoatmega328new` build succeeded with `-Wall -Wextra`
  and no compiler warning, using 4,796 bytes Flash (15.6%) and 206 bytes RAM (10.1%).
- `user-stated physical test`: the user uploaded this simple rewrite and reported
  that its basic behavior was acceptable, but target capture was not fully reliable:
  after beginning a left correction, the robot did not reliably straighten when the
  front-center sensor also saw the target.
- `user-confirmed change`: front-center detection now has absolute steering priority.
  If the center channel has a valid target, direction is straight and both motors use
  equal PWM even when a side channel reports a shorter distance. Side differential
  steering is used only while the center channel has no valid return.
- `confirmed-build`: the center-priority revision compiled successfully for
  `nanoatmega328new` with no compiler warning, using 4,710 bytes Flash (15.3%) and
  206 bytes RAM (10.1%).
- `not run`: the center-priority revision has not been uploaded or physically tested.
  Immediate single-return acquisition deliberately accepts more false-positive/
  crosstalk risk in exchange for simplicity and response speed. Edge escape, current,
  thermal behavior, and ring retention remain incompletely verified.
