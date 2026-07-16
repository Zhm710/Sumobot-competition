#include <Arduino.h>
#include <stdint.h>

// SumoBot feasibility firmware for a classic 5 V Arduino Nano (ATmega328P).
// All robot-specific tuning is intentionally kept in Config.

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
constexpr uint8_t kFrontRightLine = 2;
constexpr uint8_t kRearLine = 3;
}  // namespace Pins

namespace Config {
// Most LM393 reflective modules pull OUT low on a reflective/white surface.
// Change to HIGH if the serial line bits show the opposite on your modules.
constexpr uint8_t kWhiteLevel = LOW;

// A typical mirrored two-wheel chassis needs one motor inverted. Lift the wheels
// for the first test and change either value if positive drive is not forward.
constexpr bool kLeftMotorReversed = false;
constexpr bool kRightMotorReversed = true;

constexpr uint32_t kStartupDelayMs = 10000;

constexpr uint16_t kUltrasonicMinCm = 3;
constexpr uint16_t kUltrasonicMaxCm = 120;
constexpr uint16_t kFrontDetectCm = 80;
constexpr uint16_t kRearDetectCm = 60;
constexpr uint32_t kEchoTimeoutUs = 7200;
constexpr uint32_t kPingIntervalMs = 15;
constexpr uint32_t kRangeStaleMs = 180;

constexpr int16_t kSearchInnerSpeed = 90;
constexpr int16_t kSearchOuterSpeed = 130;
constexpr int16_t kSideTrackSpeed = 170;
constexpr int16_t kChargeSpeed = 210;
constexpr int16_t kMaxSteering = 135;
constexpr int16_t kEdgeEscapeSpeed = 175;
constexpr int16_t kPivotSpeed = 175;
constexpr int16_t kRearTurnSpeed = 175;

// These durations must be calibrated on the real chassis and battery.
constexpr uint32_t kMotorStopMs = 20;
constexpr uint32_t kFrontReverseMs = 320;
constexpr uint32_t kRearForwardMs = 260;
constexpr uint32_t kEdgePivotMs = 280;
constexpr uint32_t kRearTurnMinMs = 300;
constexpr uint32_t kRearTurnMaxMs = 850;
constexpr uint32_t kRearTurnCooldownMs = 700;

constexpr bool kSerialTelemetry = true;
constexpr uint32_t kTelemetryIntervalMs = 250;
}  // namespace Config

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
  bool rearWhite;
};

enum class MotionState : uint8_t {
  kStartup,
  kAutonomous,
  kEdgeFrontStop,
  kEdgeFrontReverse,
  kEdgeRearStop,
  kEdgeRearForward,
  kEdgePivotPause,
  kEdgePivot,
  kRearTurnStop,
  kRearTurn,
};

RangeReading gRanges[kRangeCount] = {};
MotionState gMotionState = MotionState::kStartup;
uint32_t gStateDeadlineMs = 0;
uint32_t gLastPingMs = 0;
uint32_t gLastTelemetryMs = 0;
uint32_t gRearIgnoreUntilMs = 0;
uint32_t gRearTurnCanFinishAtMs = 0;
uint8_t gNextRangeIndex = 0;
int8_t gPivotDirection = 1;  // +1 turns right, -1 turns left.
int8_t gSearchDirection = 1;
bool gAlternateRight = true;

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
  writeMotor(kLeftMotor, leftCommand);
  writeMotor(kRightMotor, rightCommand);
}

void stopMotors() {
  // ENA/ENB low gives an output-disabled stop and avoids active-brake current.
  driveTank(0, 0);
}

void spinInPlace(int8_t direction, int16_t speed) {
  if (direction > 0) {
    driveTank(speed, -speed);
  } else {
    driveTank(-speed, speed);
  }
}

void driveSearchArc() {
  if (gSearchDirection > 0) {
    driveTank(Config::kSearchOuterSpeed, Config::kSearchInnerSpeed);
  } else {
    driveTank(Config::kSearchInnerSpeed, Config::kSearchOuterSpeed);
  }
}

LineReading readLineSensors() {
  return {
      digitalRead(Pins::kFrontLeftLine) == Config::kWhiteLevel,
      digitalRead(Pins::kFrontRightLine) == Config::kWhiteLevel,
      digitalRead(Pins::kRearLine) == Config::kWhiteLevel,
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

  const uint16_t distanceCm = static_cast<uint16_t>((echoUs + 29UL) / 58UL);
  valid = distanceCm >= Config::kUltrasonicMinCm &&
          distanceCm <= Config::kUltrasonicMaxCm;
  return valid ? distanceCm : 0;
}

void sampleOneUltrasonic(uint32_t now) {
  if ((now - gLastPingMs) < Config::kPingIntervalMs) {
    return;
  }

  gLastPingMs = now;
  bool valid = false;
  const uint16_t cm = readUltrasonicCm(kUltrasonicPins[gNextRangeIndex], valid);
  gRanges[gNextRangeIndex] = {cm, millis(), valid};
  gNextRangeIndex = static_cast<uint8_t>((gNextRangeIndex + 1U) % kRangeCount);
}

bool targetPresent(RangeId id, uint16_t maximumCm, uint32_t now) {
  const RangeReading& reading = gRanges[static_cast<uint8_t>(id)];
  return reading.valid &&
         (now - reading.updatedAtMs) <= Config::kRangeStaleMs &&
         reading.cm >= Config::kUltrasonicMinCm && reading.cm <= maximumCm;
}

uint8_t frontTargetScore(RangeId id, uint32_t now) {
  if (!targetPresent(id, Config::kFrontDetectCm, now)) {
    return 0;
  }

  const uint16_t cm = gRanges[static_cast<uint8_t>(id)].cm;
  const uint16_t span = Config::kFrontDetectCm - Config::kUltrasonicMinCm;
  const uint32_t offset = cm - Config::kUltrasonicMinCm;
  return static_cast<uint8_t>(255UL - ((offset * 254UL) / span));
}

void chooseAlternatingPivot() {
  gPivotDirection = gAlternateRight ? 1 : -1;
  gAlternateRight = !gAlternateRight;
}

void chooseFrontEscapePivot(const LineReading& lines) {
  if (lines.frontLeftWhite && !lines.frontRightWhite) {
    gPivotDirection = 1;
  } else if (lines.frontRightWhite && !lines.frontLeftWhite) {
    gPivotDirection = -1;
  } else {
    chooseAlternatingPivot();
  }
}

void beginFrontEscape(const LineReading& lines, uint32_t now) {
  chooseFrontEscapePivot(lines);
  stopMotors();
  gMotionState = MotionState::kEdgeFrontStop;
  gStateDeadlineMs = now + Config::kMotorStopMs;
}

void beginRearEscape(uint32_t now) {
  chooseAlternatingPivot();
  stopMotors();
  gMotionState = MotionState::kEdgeRearStop;
  gStateDeadlineMs = now + Config::kMotorStopMs;
}

void beginPivotPause(uint32_t now) {
  stopMotors();
  gMotionState = MotionState::kEdgePivotPause;
  gStateDeadlineMs = now + Config::kMotorStopMs;
}

void handleBoundaryOverride(const LineReading& lines, uint32_t now) {
  if (gMotionState == MotionState::kStartup) {
    return;
  }

  const bool frontWhite = lines.frontLeftWhite || lines.frontRightWhite;

  switch (gMotionState) {
    case MotionState::kAutonomous:
    case MotionState::kRearTurnStop:
    case MotionState::kRearTurn:
      if (frontWhite && lines.rearWhite) {
        chooseFrontEscapePivot(lines);
        beginPivotPause(now);
      } else if (frontWhite) {
        beginFrontEscape(lines, now);
      } else if (lines.rearWhite) {
        beginRearEscape(now);
      }
      break;

    case MotionState::kEdgeFrontStop:
    case MotionState::kEdgeFrontReverse:
      if (lines.rearWhite) {
        beginPivotPause(now);
      }
      break;

    case MotionState::kEdgeRearStop:
    case MotionState::kEdgeRearForward:
      if (frontWhite) {
        chooseFrontEscapePivot(lines);
        beginPivotPause(now);
      }
      break;

    case MotionState::kStartup:
    case MotionState::kEdgePivotPause:
    case MotionState::kEdgePivot:
      break;
  }
}

void beginRearEnemyTurn(uint32_t now) {
  chooseAlternatingPivot();
  gSearchDirection = gPivotDirection;
  stopMotors();
  gMotionState = MotionState::kRearTurnStop;
  gStateDeadlineMs = now + Config::kMotorStopMs;
  gRearIgnoreUntilMs = now + Config::kMotorStopMs + Config::kRearTurnMaxMs +
                       Config::kRearTurnCooldownMs;
}

void driveTowardFrontTarget(uint32_t now) {
  const bool leftActive = targetPresent(RangeId::kFrontLeft,
                                        Config::kFrontDetectCm, now);
  const bool centerActive = targetPresent(RangeId::kFrontCenter,
                                          Config::kFrontDetectCm, now);
  const bool rightActive = targetPresent(RangeId::kFrontRight,
                                         Config::kFrontDetectCm, now);

  const int16_t leftScore = frontTargetScore(RangeId::kFrontLeft, now);
  const int16_t rightScore = frontTargetScore(RangeId::kFrontRight, now);
  int16_t steering = 0;

  if (!centerActive && leftActive && !rightActive) {
    steering = -Config::kMaxSteering;
  } else if (!centerActive && rightActive && !leftActive) {
    steering = Config::kMaxSteering;
  } else {
    const int32_t scoreDifference =
        static_cast<int32_t>(rightScore) - static_cast<int32_t>(leftScore);
    steering = static_cast<int16_t>(
        (scoreDifference * Config::kMaxSteering) / 255L);
  }

  const int16_t baseSpeed = centerActive ? Config::kChargeSpeed
                                         : Config::kSideTrackSpeed;
  driveTank(baseSpeed + steering, baseSpeed - steering);
}

void updateAutonomous(uint32_t now) {
  const bool frontTarget =
      targetPresent(RangeId::kFrontLeft, Config::kFrontDetectCm, now) ||
      targetPresent(RangeId::kFrontCenter, Config::kFrontDetectCm, now) ||
      targetPresent(RangeId::kFrontRight, Config::kFrontDetectCm, now);

  if (frontTarget) {
    driveTowardFrontTarget(now);
    return;
  }

  if (deadlineReached(now, gRearIgnoreUntilMs) &&
      targetPresent(RangeId::kRear, Config::kRearDetectCm, now)) {
    beginRearEnemyTurn(now);
    return;
  }

  driveSearchArc();
}

void updateMotionState(uint32_t now) {
  switch (gMotionState) {
    case MotionState::kStartup:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kAutonomous;
      }
      break;

    case MotionState::kAutonomous:
      updateAutonomous(now);
      break;

    case MotionState::kEdgeFrontStop:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kEdgeFrontReverse;
        gStateDeadlineMs = now + Config::kFrontReverseMs;
      }
      break;

    case MotionState::kEdgeFrontReverse:
      driveTank(-Config::kEdgeEscapeSpeed, -Config::kEdgeEscapeSpeed);
      if (deadlineReached(now, gStateDeadlineMs)) {
        beginPivotPause(now);
      }
      break;

    case MotionState::kEdgeRearStop:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kEdgeRearForward;
        gStateDeadlineMs = now + Config::kRearForwardMs;
      }
      break;

    case MotionState::kEdgeRearForward:
      driveTank(Config::kEdgeEscapeSpeed, Config::kEdgeEscapeSpeed);
      if (deadlineReached(now, gStateDeadlineMs)) {
        beginPivotPause(now);
      }
      break;

    case MotionState::kEdgePivotPause:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kEdgePivot;
        gStateDeadlineMs = now + Config::kEdgePivotMs;
      }
      break;

    case MotionState::kEdgePivot:
      spinInPlace(gPivotDirection, Config::kPivotSpeed);
      if (deadlineReached(now, gStateDeadlineMs)) {
        stopMotors();
        gSearchDirection = gPivotDirection;
        gMotionState = MotionState::kAutonomous;
      }
      break;

    case MotionState::kRearTurnStop:
      stopMotors();
      if (deadlineReached(now, gStateDeadlineMs)) {
        gMotionState = MotionState::kRearTurn;
        gRearTurnCanFinishAtMs = now + Config::kRearTurnMinMs;
        gStateDeadlineMs = now + Config::kRearTurnMaxMs;
      }
      break;

    case MotionState::kRearTurn: {
      spinInPlace(gPivotDirection, Config::kRearTurnSpeed);
      const bool frontTargetAcquired =
          targetPresent(RangeId::kFrontLeft, Config::kFrontDetectCm, now) ||
          targetPresent(RangeId::kFrontCenter, Config::kFrontDetectCm, now) ||
          targetPresent(RangeId::kFrontRight, Config::kFrontDetectCm, now);
      const bool alignedAfterMinimumTurn =
          deadlineReached(now, gRearTurnCanFinishAtMs) && frontTargetAcquired;
      if (alignedAfterMinimumTurn || deadlineReached(now, gStateDeadlineMs)) {
        stopMotors();
        gRearIgnoreUntilMs = now + Config::kRearTurnCooldownMs;
        gMotionState = MotionState::kAutonomous;
      }
      break;
    }
  }
}

const __FlashStringHelper* motionStateName(MotionState state) {
  switch (state) {
    case MotionState::kStartup:
      return F("startup");
    case MotionState::kAutonomous:
      return F("auto");
    case MotionState::kEdgeFrontStop:
      return F("edge-front-stop");
    case MotionState::kEdgeFrontReverse:
      return F("edge-front-reverse");
    case MotionState::kEdgeRearStop:
      return F("edge-rear-stop");
    case MotionState::kEdgeRearForward:
      return F("edge-rear-forward");
    case MotionState::kEdgePivotPause:
      return F("edge-pivot-pause");
    case MotionState::kEdgePivot:
      return F("edge-pivot");
    case MotionState::kRearTurnStop:
      return F("rear-turn-stop");
    case MotionState::kRearTurn:
      return F("rear-turn");
  }
  return F("unknown");
}

void printRange(RangeId id, uint32_t now) {
  const RangeReading& reading = gRanges[static_cast<uint8_t>(id)];
  if (!reading.valid || (now - reading.updatedAtMs) > Config::kRangeStaleMs) {
    Serial.print('-');
  } else {
    Serial.print(reading.cm);
  }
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
  Serial.print(lines.rearWhite ? '1' : '0');
  Serial.print(F(" cm="));
  printRange(RangeId::kFrontLeft, now);
  Serial.print(',');
  printRange(RangeId::kFrontCenter, now);
  Serial.print(',');
  printRange(RangeId::kFrontRight, now);
  Serial.print(',');
  printRange(RangeId::kRear, now);
  Serial.println();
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
  pinMode(Pins::kRearLine, INPUT_PULLUP);
}

void setup() {
  setupMotorPins();
  setupSensorPins();
  configureOutputLow(LED_BUILTIN);

  Serial.begin(115200);
  gMotionState = MotionState::kStartup;
  gStateDeadlineMs = millis() + Config::kStartupDelayMs;

  Serial.println(F("SumoBot feasibility firmware"));
  Serial.println(F("Motors arm after startup delay; line bits are FL,FR,R."));
}

void loop() {
  uint32_t now = millis();
  LineReading lines = readLineSensors();
  handleBoundaryOverride(lines, now);

  sampleOneUltrasonic(now);

  // Re-read the boundary sensors after the bounded pulseIn() wait.
  now = millis();
  lines = readLineSensors();
  handleBoundaryOverride(lines, now);
  updateMotionState(now);

  const bool startupBlink =
      gMotionState == MotionState::kStartup && ((now / 250UL) % 2UL) != 0;
  digitalWrite(LED_BUILTIN, startupBlink ? HIGH : LOW);
  emitTelemetry(now, lines);
}
