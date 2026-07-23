#include <Arduino.h>
#include <stdint.h>

// Reversible SumoBot competition prototype for a classic 5 V Arduino Nano.
// Hardware-dependent thresholds and timings are kept together in Config.

namespace Pins {
constexpr uint8_t kLeftMotorEnable = 5;
constexpr uint8_t kLeftMotorIn1 = 4;
constexpr uint8_t kLeftMotorIn2 = 7;

constexpr uint8_t kRightMotorEnable = 6;
constexpr uint8_t kRightMotorIn1 = 8;
constexpr uint8_t kRightMotorIn2 = 9;

constexpr uint8_t kFrontLeftTrig = 10;
constexpr uint8_t kFrontLeftEcho = 11;
constexpr uint8_t kFrontCenterTrig = 12;
constexpr uint8_t kFrontCenterEcho = A0;
constexpr uint8_t kFrontRightTrig = A1;
constexpr uint8_t kFrontRightEcho = A2;
constexpr uint8_t kRearTrig = A3;
constexpr uint8_t kRearEcho = A4;

constexpr uint8_t kFrontLeftLine = A5;
constexpr uint8_t kFrontRightLine = 3;
}  // namespace Pins

namespace Config {
// Competition mode: either front line sensor preempts every search/track state.
constexpr bool kBoundarySensorsEnabled = true;

// The physical white/black polarity still requires a controlled black/white test.
// This prototype assumes the LM393-style module pulls OUT low over white.
constexpr uint8_t kWhiteLevel = LOW;

// Verify both values with the wheels lifted before a floor test. Change either
// firmware inversion or motor wiring, not both at the same time.
constexpr bool kLeftMotorReversed = false;
constexpr bool kRightMotorReversed = true;

constexpr uint32_t kStartupDelayMs = 5000;
constexpr uint32_t kSearchLedHalfPeriodMs = 100;

constexpr uint16_t kUltrasonicMinCm = 3;
constexpr uint16_t kCandidateLimitCm = 100;  // Strictly nearer than 100 cm.
constexpr uint16_t kEnemyConfirmCm = 75;     // Strictly nearer than 75 cm.
constexpr uint16_t kDiagnosticLimitCm = 120;
constexpr uint32_t kEchoTimeoutUs = 7000;
constexpr uint32_t kPingIntervalMs = 20;
constexpr uint32_t kRangeStaleMs = 120;
constexpr uint8_t kRearConfirmationHits = 2;

constexpr int16_t kPivotSpeed = 150;
constexpr int16_t kProbeSpeed = 140;
constexpr int16_t kAttackSpeed = 255;
constexpr int16_t kMaxSteering = 125;
constexpr int16_t kEdgeReverseSpeed = 160;

// Provisional open-loop timing only. There are no encoders or IMU, so these
// values do not prove physical angles. Calibrate them on the actual ring.
constexpr uint32_t kMotorStopMs = 30;
constexpr uint32_t kEdgeReverseMs = 260;
constexpr uint32_t kTurn90Ms = 180;
constexpr uint32_t kTurn180Ms = 360;
constexpr uint32_t kTurn360Ms = 720;

constexpr bool kSerialTelemetry = true;
constexpr uint32_t kTelemetryIntervalMs = 100;
}  // namespace Config

static_assert(Config::kTurn180Ms == 2UL * Config::kTurn90Ms,
              "180-degree timing must track the 90-degree calibration");
static_assert(Config::kTurn360Ms == 2UL * Config::kTurn180Ms,
              "360-degree timing must track the 180-degree calibration");

constexpr int8_t kTurnLeft = -1;
constexpr int8_t kTurnRight = 1;

struct MotorPins {
  uint8_t enable;
  uint8_t in1;
  uint8_t in2;
  bool reversed;
};

constexpr MotorPins kLeftMotor = {
    Pins::kLeftMotorEnable,
    Pins::kLeftMotorIn1,
    Pins::kLeftMotorIn2,
    Config::kLeftMotorReversed,
};

constexpr MotorPins kRightMotor = {
    Pins::kRightMotorEnable,
    Pins::kRightMotorIn1,
    Pins::kRightMotorIn2,
    Config::kRightMotorReversed,
};

struct UltrasonicPins {
  uint8_t trigger;
  uint8_t echo;
};

enum class RangeId : uint8_t {
  kFrontLeft = 0,
  kFrontCenter,
  kFrontRight,
  kRear,
  kCount,
};

constexpr uint8_t kFrontRangeCount = 3;
constexpr uint8_t kRangeCount = static_cast<uint8_t>(RangeId::kCount);

constexpr UltrasonicPins kUltrasonicPins[kRangeCount] = {
    {Pins::kFrontLeftTrig, Pins::kFrontLeftEcho},
    {Pins::kFrontCenterTrig, Pins::kFrontCenterEcho},
    {Pins::kFrontRightTrig, Pins::kFrontRightEcho},
    {Pins::kRearTrig, Pins::kRearEcho},
};

struct RangeReading {
  uint16_t cm;
  uint32_t updatedAtMs;
  bool valid;
};

struct LineReading {
  bool frontLeftWhite;
  bool frontRightWhite;
};

enum class MotionState : uint8_t {
  kStartup,
  kRegularSearch,
  kLostSearch,
  kRearAlign,
  kProbe,
  kAttack,
  kMotorPause,
  kEdgeStop,
  kEdgeReverse,
  kEdgePivotPause,
  kEdgePivot,
};

RangeReading gRanges[kRangeCount] = {};
MotionState gMotionState = MotionState::kStartup;
MotionState gPauseNextState = MotionState::kRegularSearch;
uint32_t gStateDeadlineMs = 0;
uint32_t gPendingTurnDurationMs = 0;
uint32_t gLastPingMs = 0;
uint32_t gLastTelemetryMs = 0;
uint8_t gNextRangeIndex = 0;
uint8_t gRearCandidateHits = 0;
uint8_t gEdgeTriggerMask = 0;
int8_t gTurnDirection = kTurnLeft;
int8_t gPendingTurnDirection = kTurnLeft;
int8_t gEdgePivotDirection = kTurnRight;
int8_t gLastTargetDirection = 0;
uint32_t gEdgePivotDurationMs = Config::kTurn180Ms;
bool gEdgeReturnsToInitialSearch = false;
int16_t gMotorLeftCommand = 0;
int16_t gMotorRightCommand = 0;

constexpr uint8_t kLineLeftMask = 0x01;
constexpr uint8_t kLineRightMask = 0x02;

bool deadlineReached(uint32_t now, uint32_t deadline) {
  return static_cast<int32_t>(now - deadline) >= 0;
}

int16_t clampMotorCommand(int16_t command) {
  if (command > 255) {
    return 255;
  }
  if (command < -255) {
    return -255;
  }
  return command;
}

void writeMotor(const MotorPins& motor, int16_t command) {
  command = clampMotorCommand(command);
  if (motor.reversed) {
    command = -command;
  }

  if (command == 0) {
    analogWrite(motor.enable, 0);
    digitalWrite(motor.in1, LOW);
    digitalWrite(motor.in2, LOW);
    return;
  }

  const uint8_t duty = static_cast<uint8_t>(command > 0 ? command : -command);
  digitalWrite(motor.in1, command > 0 ? HIGH : LOW);
  digitalWrite(motor.in2, command > 0 ? LOW : HIGH);
  analogWrite(motor.enable, duty);
}

void driveTank(int16_t leftCommand, int16_t rightCommand) {
  gMotorLeftCommand = clampMotorCommand(leftCommand);
  gMotorRightCommand = clampMotorCommand(rightCommand);
  writeMotor(kLeftMotor, gMotorLeftCommand);
  writeMotor(kRightMotor, gMotorRightCommand);
}

void stopMotors() {
  // ENA/ENB low disables both output bridges without active-brake current.
  driveTank(0, 0);
}

void spinInPlace(int8_t direction, int16_t speed) {
  // Opposed wheel directions produce a differential pivot around the chassis.
  if (direction > 0) {
    driveTank(speed, -speed);
  } else {
    driveTank(-speed, speed);
  }
}

LineReading readLineSensors() {
  return {
      digitalRead(Pins::kFrontLeftLine) == Config::kWhiteLevel,
      digitalRead(Pins::kFrontRightLine) == Config::kWhiteLevel,
  };
}

uint16_t readUltrasonicCm(const UltrasonicPins& sensor, bool& valid) {
  digitalWrite(sensor.trigger, LOW);
  delayMicroseconds(2);
  digitalWrite(sensor.trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(sensor.trigger, LOW);

  const uint32_t echoUs = pulseIn(sensor.echo, HIGH, Config::kEchoTimeoutUs);
  if (echoUs == 0) {
    valid = false;
    return 0;
  }

  uint16_t distanceCm = static_cast<uint16_t>((echoUs + 29UL) / 58UL);
  if (distanceCm > Config::kDiagnosticLimitCm) {
    valid = false;
    return 0;
  }

  if (distanceCm < Config::kUltrasonicMinCm) {
    distanceCm = Config::kUltrasonicMinCm;
  }
  valid = true;
  return distanceCm;
}

bool rearSamplingEnabled() {
  if (gMotionState == MotionState::kRegularSearch ||
      gMotionState == MotionState::kLostSearch) {
    return true;
  }

  return gMotionState == MotionState::kMotorPause &&
         (gPauseNextState == MotionState::kRegularSearch ||
          gPauseNextState == MotionState::kLostSearch);
}

void sampleOneUltrasonic(uint32_t now) {
  if ((now - gLastPingMs) < Config::kPingIntervalMs) {
    return;
  }

  const uint8_t rearIndex = static_cast<uint8_t>(RangeId::kRear);
  if (gNextRangeIndex == rearIndex && !rearSamplingEnabled()) {
    gRanges[rearIndex] = {0, now, false};
    gRearCandidateHits = 0;
    gNextRangeIndex = 0;
  }

  gLastPingMs = now;
  bool valid = false;
  const uint8_t sampledIndex = gNextRangeIndex;
  const uint16_t cm = readUltrasonicCm(kUltrasonicPins[sampledIndex], valid);
  gRanges[sampledIndex] = {cm, millis(), valid};

  if (sampledIndex == rearIndex) {
    const bool rearCandidate =
        valid && cm >= Config::kUltrasonicMinCm &&
        cm < Config::kCandidateLimitCm;
    if (rearCandidate) {
      if (gRearCandidateHits < Config::kRearConfirmationHits) {
        ++gRearCandidateHits;
      }
    } else {
      gRearCandidateHits = 0;
    }
  }

  gNextRangeIndex = static_cast<uint8_t>((gNextRangeIndex + 1U) % kRangeCount);
}

bool freshRange(RangeId id, uint32_t now) {
  const RangeReading& reading = gRanges[static_cast<uint8_t>(id)];
  return reading.valid &&
         (now - reading.updatedAtMs) <= Config::kRangeStaleMs;
}

bool targetPresent(RangeId id, uint32_t now) {
  const RangeReading& reading = gRanges[static_cast<uint8_t>(id)];
  return freshRange(id, now) &&
         reading.cm >= Config::kUltrasonicMinCm &&
         reading.cm < Config::kCandidateLimitCm;
}

bool anyFrontTarget(uint32_t now) {
  return targetPresent(RangeId::kFrontLeft, now) ||
         targetPresent(RangeId::kFrontCenter, now) ||
         targetPresent(RangeId::kFrontRight, now);
}

bool rearTargetConfirmed(uint32_t now) {
  return gRearCandidateHits >= Config::kRearConfirmationHits &&
         targetPresent(RangeId::kRear, now);
}

uint16_t nearestFrontTargetCm(uint32_t now) {
  uint16_t nearest = Config::kCandidateLimitCm;
  for (uint8_t index = 0; index < kFrontRangeCount; ++index) {
    const RangeId id = static_cast<RangeId>(index);
    if (targetPresent(id, now) && gRanges[index].cm < nearest) {
      nearest = gRanges[index].cm;
    }
  }
  return nearest;
}

uint8_t frontTargetScore(RangeId id, uint32_t now) {
  if (!targetPresent(id, now)) {
    return 0;
  }

  const uint16_t cm = gRanges[static_cast<uint8_t>(id)].cm;
  const uint16_t span =
      Config::kCandidateLimitCm - Config::kUltrasonicMinCm;
  const uint16_t offset = cm - Config::kUltrasonicMinCm;
  return static_cast<uint8_t>(255UL - ((offset * 255UL) / span));
}

int16_t targetSteering(uint32_t now) {
  const bool leftActive = targetPresent(RangeId::kFrontLeft, now);
  const bool centerActive = targetPresent(RangeId::kFrontCenter, now);
  const bool rightActive = targetPresent(RangeId::kFrontRight, now);

  if (!centerActive && leftActive && !rightActive) {
    return -Config::kMaxSteering;
  }
  if (!centerActive && rightActive && !leftActive) {
    return Config::kMaxSteering;
  }

  const int32_t scoreDifference =
      static_cast<int32_t>(frontTargetScore(RangeId::kFrontRight, now)) -
      static_cast<int32_t>(frontTargetScore(RangeId::kFrontLeft, now));
  return static_cast<int16_t>(
      (scoreDifference * Config::kMaxSteering) / 255L);
}

void rememberTargetDirection(int16_t steering) {
  if (steering < 0) {
    gLastTargetDirection = kTurnLeft;
  } else if (steering > 0) {
    gLastTargetDirection = kTurnRight;
  }
}

void driveTowardFrontTarget(uint32_t now, int16_t baseSpeed) {
  const int16_t steering = targetSteering(now);
  rememberTargetDirection(steering);
  driveTank(baseSpeed + steering, baseSpeed - steering);
}

void invalidateAllRanges() {
  for (uint8_t index = 0; index < kRangeCount; ++index) {
    gRanges[index].valid = false;
    gRanges[index].cm = 0;
    gRanges[index].updatedAtMs = 0;
  }
}

uint8_t lineMask(const LineReading& lines) {
  uint8_t mask = 0;
  if (lines.frontLeftWhite) {
    mask |= kLineLeftMask;
  }
  if (lines.frontRightWhite) {
    mask |= kLineRightMask;
  }
  return mask;
}

void startRegularSearchInitial(uint32_t now) {
  gRearCandidateHits = 0;
  gTurnDirection = kTurnLeft;
  gMotionState = MotionState::kRegularSearch;
  gStateDeadlineMs = now + Config::kTurn90Ms;
}

void startRegularSearchSegment(int8_t direction, uint32_t durationMs,
                               uint32_t now) {
  gTurnDirection = direction;
  gMotionState = MotionState::kRegularSearch;
  gStateDeadlineMs = now + durationMs;
}

void startLostSearch(uint32_t now);

void beginMotorPause(MotionState nextState, int8_t direction,
                     uint32_t turnDurationMs, uint32_t now) {
  stopMotors();
  gPauseNextState = nextState;
  gPendingTurnDirection = direction;
  gPendingTurnDurationMs = turnDurationMs;
  gMotionState = MotionState::kMotorPause;
  gStateDeadlineMs = now + Config::kMotorStopMs;
}

void activatePausedState(uint32_t now) {
  switch (gPauseNextState) {
    case MotionState::kRegularSearch:
      startRegularSearchSegment(gPendingTurnDirection,
                                gPendingTurnDurationMs, now);
      break;

    case MotionState::kLostSearch:
      gTurnDirection = gPendingTurnDirection;
      gMotionState = MotionState::kLostSearch;
      break;

    case MotionState::kRearAlign:
      gTurnDirection = gPendingTurnDirection;
      gMotionState = MotionState::kRearAlign;
      break;

    case MotionState::kProbe:
      gMotionState = MotionState::kProbe;
      break;

    default:
      stopMotors();
      gMotionState = gPauseNextState;
      break;
  }
}

void beginTargetLock(uint32_t now) {
  const int16_t steering = targetSteering(now);
  rememberTargetDirection(steering);
  gRearCandidateHits = 0;
  gEdgeTriggerMask = 0;
  beginMotorPause(MotionState::kProbe, gTurnDirection, 0, now);
}

void startLostSearch(uint32_t now) {
  int8_t direction = gLastTargetDirection;
  if (direction == 0) {
    direction = gTurnDirection == 0 ? kTurnLeft : gTurnDirection;
  }
  gRearCandidateHits = 0;
  beginMotorPause(MotionState::kLostSearch, direction, 0, now);
}

void beginRearAlign() {
  // A single rear sensor cannot identify the shorter turn direction. Preserve
  // the current search direction and keep rotating without a motor stop.
  gRearCandidateHits = 0;
  gMotionState = MotionState::kRearAlign;
  spinInPlace(gTurnDirection, Config::kPivotSpeed);
}

void chooseEdgePivot(uint8_t mask) {
  if (mask == kLineLeftMask) {
    // Front-left white: turn right, away from the detected edge.
    gEdgePivotDirection = kTurnRight;
    gEdgePivotDurationMs = Config::kTurn180Ms;
    gEdgeReturnsToInitialSearch = false;
  } else if (mask == kLineRightMask) {
    // Front-right white: turn left, away from the detected edge.
    gEdgePivotDirection = kTurnLeft;
    gEdgePivotDurationMs = Config::kTurn180Ms;
    gEdgeReturnsToInitialSearch = false;
  } else {
    // Both sensors white: either direction is allowed. Reuse the current turn
    // direction, perform one nominal 360-degree pivot, then restart SEARCH.
    gEdgePivotDirection =
        gTurnDirection == 0 ? kTurnRight : gTurnDirection;
    gEdgePivotDurationMs = Config::kTurn360Ms;
    gEdgeReturnsToInitialSearch = true;
  }
}

void beginEdgeEscape(uint8_t mask, uint32_t now) {
  invalidateAllRanges();
  gRearCandidateHits = 0;
  gLastTargetDirection = 0;
  gEdgeTriggerMask = mask;
  chooseEdgePivot(gEdgeTriggerMask);
  stopMotors();
  gMotionState = MotionState::kEdgeStop;
  gStateDeadlineMs = now + Config::kMotorStopMs;
}

void handleBoundaryOverride(const LineReading& lines, uint32_t now) {
  if (!Config::kBoundarySensorsEnabled) {
    return;
  }

  const uint8_t activeMask = lineMask(lines);
  if (gMotionState == MotionState::kStartup || activeMask == 0) {
    return;
  }

  if (gMotionState == MotionState::kEdgeStop) {
    const uint8_t combinedMask = gEdgeTriggerMask | activeMask;
    if (combinedMask != gEdgeTriggerMask) {
      gEdgeTriggerMask = combinedMask;
      chooseEdgePivot(gEdgeTriggerMask);
    }
    return;
  }

  if (gMotionState == MotionState::kEdgeReverse) {
    const uint8_t combinedMask = gEdgeTriggerMask | activeMask;
    if (combinedMask != gEdgeTriggerMask) {
      beginEdgeEscape(combinedMask, now);
    }
    return;
  }

  // Any white detection during search, tracking, pauses, or an attempted pivot
  // immediately restarts the safe stop/reverse/turn sequence.
  beginEdgeEscape(activeMask, now);
}

void finishEdgePivot(uint32_t now) {
  stopMotors();
  gRearCandidateHits = 0;
  const int8_t finishedDirection = gEdgePivotDirection;
  const bool restartInitial = gEdgeReturnsToInitialSearch;
  gEdgeTriggerMask = 0;

  if (restartInitial) {
    beginMotorPause(MotionState::kRegularSearch, kTurnLeft,
                    Config::kTurn90Ms, now);
  } else {
    beginMotorPause(MotionState::kRegularSearch, -finishedDirection,
                    Config::kTurn180Ms, now);
  }
}

void updateMotionState(uint32_t now) {
  switch (gMotionState) {
    case MotionState::kStartup:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        startRegularSearchInitial(now);
      }
      break;

    case MotionState::kRegularSearch:
      if (anyFrontTarget(now)) {
        beginTargetLock(now);
      } else if (rearTargetConfirmed(now)) {
        beginRearAlign();
      } else if (deadlineReached(now, gStateDeadlineMs)) {
        beginMotorPause(MotionState::kRegularSearch, -gTurnDirection,
                        Config::kTurn180Ms, now);
      } else {
        spinInPlace(gTurnDirection, Config::kPivotSpeed);
      }
      break;

    case MotionState::kLostSearch:
      if (anyFrontTarget(now)) {
        beginTargetLock(now);
      } else if (rearTargetConfirmed(now)) {
        beginRearAlign();
      } else {
        // Deliberately has no deadline: after losing a target, continue full
        // rotations in place until a new sub-100-cm candidate is detected.
        spinInPlace(gTurnDirection, Config::kPivotSpeed);
      }
      break;

    case MotionState::kRearAlign:
      if (anyFrontTarget(now)) {
        // Rear sensing only initiates alignment. Only a front sensor may
        // establish the lock that permits forward motion.
        beginTargetLock(now);
      } else {
        // No deadline: keep the same pivot direction until a front sensor
        // reacquires a candidate or a boundary sensor preempts this state.
        spinInPlace(gTurnDirection, Config::kPivotSpeed);
      }
      break;

    case MotionState::kProbe:
      if (!anyFrontTarget(now)) {
        startLostSearch(now);
      } else if (nearestFrontTargetCm(now) < Config::kEnemyConfirmCm) {
        gMotionState = MotionState::kAttack;
        driveTowardFrontTarget(now, Config::kAttackSpeed);
      } else {
        driveTowardFrontTarget(now, Config::kProbeSpeed);
      }
      break;

    case MotionState::kAttack:
      if (!anyFrontTarget(now)) {
        startLostSearch(now);
      } else {
        // Once confirmed inside 75 cm, remain in attack while the locked
        // candidate stays inside the 100 cm acquisition limit.
        driveTowardFrontTarget(now, Config::kAttackSpeed);
      }
      break;

    case MotionState::kMotorPause:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        activatePausedState(now);
      }
      break;

    case MotionState::kEdgeStop:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kEdgeReverse;
        gStateDeadlineMs = now + Config::kEdgeReverseMs;
      }
      break;

    case MotionState::kEdgeReverse:
      driveTank(-Config::kEdgeReverseSpeed, -Config::kEdgeReverseSpeed);
      if (deadlineReached(now, gStateDeadlineMs)) {
        stopMotors();
        gMotionState = MotionState::kEdgePivotPause;
        gStateDeadlineMs = now + Config::kMotorStopMs;
      }
      break;

    case MotionState::kEdgePivotPause:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gTurnDirection = gEdgePivotDirection;
        gMotionState = MotionState::kEdgePivot;
        gStateDeadlineMs = now + gEdgePivotDurationMs;
      }
      break;

    case MotionState::kEdgePivot:
      if (anyFrontTarget(now)) {
        // Stop the planned 180/360-degree edge turn as soon as a new candidate
        // appears and begin a new slow-probe lock.
        beginTargetLock(now);
      } else if (deadlineReached(now, gStateDeadlineMs)) {
        finishEdgePivot(now);
      } else {
        spinInPlace(gEdgePivotDirection, Config::kPivotSpeed);
      }
      break;
  }
}

const __FlashStringHelper* motionStateName(MotionState state) {
  switch (state) {
    case MotionState::kStartup:
      return F("startup");
    case MotionState::kRegularSearch:
      return F("search-regular");
    case MotionState::kLostSearch:
      return F("search-lost");
    case MotionState::kRearAlign:
      return F("rear-align");
    case MotionState::kProbe:
      return F("probe");
    case MotionState::kAttack:
      return F("attack");
    case MotionState::kMotorPause:
      return F("motor-pause");
    case MotionState::kEdgeStop:
      return F("edge-stop");
    case MotionState::kEdgeReverse:
      return F("edge-reverse");
    case MotionState::kEdgePivotPause:
      return F("edge-pivot-pause");
    case MotionState::kEdgePivot:
      return F("edge-pivot");
  }
  return F("unknown");
}

void printRange(RangeId id, uint32_t now) {
  const RangeReading& reading = gRanges[static_cast<uint8_t>(id)];
  if (!freshRange(id, now)) {
    Serial.print('-');
    return;
  }
  Serial.print(reading.cm);
}

void emitTelemetry(uint32_t now, const LineReading& lines) {
  if (!Config::kSerialTelemetry ||
      (now - gLastTelemetryMs) < Config::kTelemetryIntervalMs) {
    return;
  }
  gLastTelemetryMs = now;

  Serial.print(F("state="));
  Serial.print(motionStateName(gMotionState));
  Serial.print(F(" line="));
  Serial.print(lines.frontLeftWhite ? '1' : '0');
  Serial.print(lines.frontRightWhite ? '1' : '0');
  Serial.print(F(" cm="));
  printRange(RangeId::kFrontLeft, now);
  Serial.print(',');
  printRange(RangeId::kFrontCenter, now);
  Serial.print(',');
  printRange(RangeId::kFrontRight, now);
  Serial.print(',');
  printRange(RangeId::kRear, now);
  Serial.print(F(" rear_hits="));
  Serial.print(gRearCandidateHits);
  Serial.print(F(" motor="));
  Serial.print(gMotorLeftCommand);
  Serial.print(',');
  Serial.print(gMotorRightCommand);
  Serial.print(F(" turn="));
  Serial.println(gTurnDirection);
}

void updateStatusLed(uint32_t now) {
  bool ledOn = false;
  if (gMotionState == MotionState::kRegularSearch ||
      gMotionState == MotionState::kLostSearch ||
      gMotionState == MotionState::kRearAlign) {
    ledOn = ((now / Config::kSearchLedHalfPeriodMs) % 2UL) != 0;
  } else if (gMotionState == MotionState::kProbe ||
             gMotionState == MotionState::kAttack) {
    ledOn = true;
  }
  digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
}

void configureOutputLow(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
}

void setupMotorPins() {
  configureOutputLow(Pins::kLeftMotorEnable);
  configureOutputLow(Pins::kLeftMotorIn1);
  configureOutputLow(Pins::kLeftMotorIn2);
  configureOutputLow(Pins::kRightMotorEnable);
  configureOutputLow(Pins::kRightMotorIn1);
  configureOutputLow(Pins::kRightMotorIn2);
  stopMotors();
}

void setupSensorPins() {
  for (uint8_t index = 0; index < kRangeCount; ++index) {
    configureOutputLow(kUltrasonicPins[index].trigger);
    pinMode(kUltrasonicPins[index].echo, INPUT);
  }

  pinMode(Pins::kFrontLeftLine, INPUT_PULLUP);
  pinMode(Pins::kFrontRightLine, INPUT_PULLUP);
}

void setup() {
  setupMotorPins();
  setupSensorPins();
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  gMotionState = MotionState::kStartup;
  gStateDeadlineMs = millis() + Config::kStartupDelayMs;

  Serial.println(F("SumoBot competition state-machine prototype"));
  Serial.println(F("mode=competition ranges=FL,FC,FR,R edge=FL,FR"));
  Serial.println(F("candidate=<100cm confirm=<75cm boundary_override=ENABLED"));
  Serial.println(F("rear=<100cm x2 then same-direction align to front"));
  Serial.println(F("turn timings are provisional; physical calibration not run"));
}

void loop() {
  uint32_t now = millis();
  LineReading lines = readLineSensors();
  handleBoundaryOverride(lines, now);

  // Ultrasonic transmitters remain idle throughout the five-second startup.
  if (gMotionState != MotionState::kStartup) {
    sampleOneUltrasonic(now);
  }

  // Recheck the line sensors after the bounded pulseIn() wait. The worst-case
  // software response delay is one ultrasonic timeout plus loop overhead.
  now = millis();
  lines = readLineSensors();
  handleBoundaryOverride(lines, now);
  updateMotionState(now);
  updateStatusLed(now);
  emitTelemetry(now, lines);
}
