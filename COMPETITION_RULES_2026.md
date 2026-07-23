# RAMSoc SumoBots 2026 official-rule baseline

Status: official source reviewed on 2026-07-23. The user confirmed entry in
`Standard Stream` on 2026-07-23; this selection is recorded as `user-stated`.

## Authority and update policy

- Official source: [OFFICIAL SUMOBOTS RULE BOOK 2026](https://docs.google.com/document/d/1YLn9QfIOA8OHfvucBwvfXEZGFhw1nH2e/mobilebasic)
- Evidence status: `confirmed-primary` for competition constraints because this is
  the organiser rule book supplied by the user.
- The document says organisers may adjust rules. Reopen the live source before a
  competition-critical design freeze, final firmware release, and pre-match review.
- This file is a project summary, not a replacement for the live rule book. If they
  differ, stop affected work, record `conflict`, and ask the user or organiser.

## Universal match and robot constraints

| ID | Paraphrased rule | Current project status |
| --- | --- | --- |
| RULE-MATCH-01 | Wait 5 seconds after the round start announcement before moving | `confirmed-inspection`: firmware delay is 5 seconds; match-start procedure still requires physical verification |
| RULE-MATCH-02 | A round lasts at most 2 minutes; ceasing movement for more than 5 seconds can lose the round | `conditional`: search normally keeps moving; stuck/fault behavior is not physically verified |
| RULE-ROBOT-01 | Robot must be autonomous and not remotely controlled | `pass-design`: current firmware has no remote-control feature |
| RULE-ROBOT-02 | At most two motor-driven wheels | `confirmed-inspection`: current design uses two driven wheels |
| RULE-ROBOT-03 | No intentional damage, weapons, dangerous parts, jamming, projectiles, magnets, vacuum/downforce adhesion, or adhesive traction substances | `conditional`: none are present in the documented electronics; complete mechanical inspection is `not run` |
| RULE-ROBOT-04 | Robot and scoop edges must not be sharp enough to damage the ring, robots, or people | `unknown`: front-scoop radius/finish has not been inspected |
| RULE-FUSE-01 | Battery must have a working fuse; the applicable Standard range is 1–5 A | `user-stated/conditional`: a 3 A fuse is reported in the positive battery path, but operation and installation have not been inspected |
| RULE-PRINT-01 | Free 3D printing is limited to PLA/PETG; other materials need approval and budget accounting | `user-stated/conditional`: all materials are reported as official-kit supplied; exact printed-material records are unavailable |

## Ring and start constraints

| ID | Official value or behavior | Firmware/design implication |
| --- | --- | --- |
| RULE-RING-01 | Circular ring, 120 cm outer diameter | Do not use the older project statement that the black area itself is 120 cm |
| RULE-RING-02 | 115 cm black inner diameter with a 2.5 cm white border | Calibrate the two underside reflectance sensors on representative black paint and a 2.5 cm white band |
| RULE-RING-03 | 18 mm MDF with spray-painted surface | Sensor height, ambient light, gloss and stopping distance require real-ring or representative-surface testing |
| RULE-RING-04 | Four numbered start positions; Figure 2 says each arrow denotes the main ultrasonic/scoop/code-forward direction | `confirmed-inspection/user-confirmed`: position 1 points away from the centre, so the former assumption that the front sensors can always face the centre is superseded |
| RULE-RING-05 | The 100 cm region outside the ring should contain no objects or players | This reduces false echoes but does not make every sub-100-cm ultrasonic return an identified opponent |

## Standard Stream constraints

| Constraint | Applicable Standard rule | Current status |
| --- | --- | --- |
| Maximum footprint | 200 mm × 200 mm | `user-stated/conditional`: user reports the assembled body is compliant; exact match-ready measurements or official gauge evidence are unavailable |
| Maximum height | Unlimited | No height blocker identified |
| Maximum mass | 1 kg | `user-stated measurement/conditional`: user reports the complete robot was weighed and is under 1 kg; exact value and independent evidence are unavailable |
| Component eligibility | Supplied kit plus items on the preapproved extras list | `user-stated/conditional`: user reports all materials are official-kit supplied; independent inventory evidence is unavailable |
| Sensor allowance | Up to four IR and four ultrasonic sensors | `pass-count`: current competition firmware uses two IR and four HC-SR04 sensors, exactly reaching the ultrasonic allowance; component approval still applies |
| Drivetrain | No drivetrain modification | `user-stated/conditional`: user reports the motors, motor driver, wheels, tires and transmission are official-kit supplied and unmodified |
| Fuse | Working 1–5 A fuse in the battery path | `conditional`: reported 3 A value is in range; installation and operation are not inspected |

## Firmware implications and open compliance gates

1. Current source enables boundary preemption, but it has not been uploaded; the
   last uploaded `CFG-INFINITE-FIELD` image still has the boundary override disabled.
2. The strategy uses a sub-100-cm return only as a candidate for slow probing. A
   current return strictly below 75 cm promotes it to full-power attack, provided
   no white boundary has preempted the state. This is still reactive ranging rather
   than semantic opponent identification and requires representative-ring testing.
3. Start direction follows the selected position arrow. Regular search uses left
   90 degrees followed by alternating 180-degree sweeps; target loss uses a separate
   continuous in-place spin. A rear sub-100-cm return must occur on two consecutive
   rear samples before same-direction `rear-align`; only front reacquisition permits
   probe/attack.
4. Boundary actions are side-specific: left/right produce opposite 180-degree
   escapes; simultaneous white produces a 360-degree escape then regular search.
   All angles are open-loop time estimates until physically calibrated.
5. Competition release is blocked until match-ready footprint and mass, kit/material
   inventory, fuse installation, and scoop-edge evidence are inspected or accepted
   through official scrutineering.

## User confirmations still required

- If any 3D-printed part exists, is it official-kit supplied or documented as PLA/PETG?
- Is the 3 A fuse physically installed in series with the battery positive lead and
  known to be functional?
- What is the front scoop material, thickness and finished edge radius/covering?
