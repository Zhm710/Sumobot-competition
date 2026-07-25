#include <Arduino.h>

namespace Pins {
constexpr uint8_t kLeftEn = 5;
constexpr uint8_t kLeftIn1 = 4;
constexpr uint8_t kLeftIn2 = 7;
constexpr uint8_t kRightEn = 6;
constexpr uint8_t kRightIn1 = 8;
constexpr uint8_t kRightIn2 = 9;

constexpr uint8_t kTrig[3] = {10, 12, A1};
constexpr uint8_t kEcho[3] = {11, A0, A2};
constexpr uint8_t kUnusedRearTrig = A3;

constexpr uint8_t kLineLeft = A5;
constexpr uint8_t kLineRight = 3;
}  // namespace Pins

namespace Config {
constexpr uint32_t kStartupMs = 5000;
constexpr uint8_t kWhiteLevel = LOW;

// Intended logical convention: positive means chassis-forward. Physical wheel
// direction remains to be verified with the robot lifted.
constexpr bool kLeftMotorReversed = false;
constexpr bool kRightMotorReversed = true;

constexpr uint16_t kMinCm = 3;
constexpr uint16_t kAttackCm = 80;
constexpr uint16_t kTargetCm = 100;
constexpr uint32_t kEchoTimeoutUs = 7000;
constexpr uint16_t kPingGapMs = 20;

constexpr int16_t kSearchPwm = 150;
constexpr int16_t kTrackStraightPwm = 140;
constexpr int16_t kTrackOuterPwm = 150;
constexpr int16_t kTrackInnerPwm = 60;
constexpr int16_t kAttackStraightPwm = 255;
constexpr int16_t kAttackOuterPwm = 255;
constexpr int16_t kAttackInnerPwm = 80;
constexpr int16_t kReversePwm = 160;

constexpr uint16_t kMotorPauseMs = 20;
constexpr uint16_t kExtraReverseMs = 220;
constexpr uint16_t kClearLineTimeoutMs = 1500;
constexpr uint16_t kLedHalfPeriodMs = 100;
constexpr uint16_t kTelemetryMs = 100;
}  // namespace Config

constexpr int8_t kLeft = -1;
constexpr int8_t kRight = 1;

enum class Mode : uint8_t { kSearch, kTrack, kAttack, kEdge };

struct Lines {
  bool leftWhite;
  bool rightWhite;
};

struct Scan {
  uint16_t cm[3];  // Front-left, front-center, front-right.
};

struct Target {
  bool found;
  uint16_t cm;
  int8_t direction;
};

Mode gMode = Mode::kSearch;
int8_t gSearchDirection = kLeft;
int8_t gEdgeTurnDirection = kLeft;
bool gLineFault = false;
int16_t gLeftCommand = 0;
int16_t gRightCommand = 0;
uint32_t gLastTelemetryMs = 0;

int16_t clampPwm(int16_t value) {
  return constrain(value, -255, 255);
}

void setMotor(uint8_t enable, uint8_t in1, uint8_t in2, bool reversed,
              int16_t command) {
  command = clampPwm(command);
  if (reversed) {
    command = -command;
  }

  if (command == 0) {
    analogWrite(enable, 0);
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    return;
  }

  digitalWrite(in1, command > 0 ? HIGH : LOW);
  digitalWrite(in2, command > 0 ? LOW : HIGH);
  analogWrite(enable, static_cast<uint8_t>(abs(command)));
}

void drive(int16_t left, int16_t right) {
  gLeftCommand = clampPwm(left);
  gRightCommand = clampPwm(right);
  setMotor(Pins::kLeftEn, Pins::kLeftIn1, Pins::kLeftIn2,
           Config::kLeftMotorReversed, gLeftCommand);
  setMotor(Pins::kRightEn, Pins::kRightIn1, Pins::kRightIn2,
           Config::kRightMotorReversed, gRightCommand);
}

void stopMotors() {
  drive(0, 0);
}

void spinInPlace(int8_t direction) {
  if (direction == kRight) {
    drive(Config::kSearchPwm, -Config::kSearchPwm);
  } else {
    drive(-Config::kSearchPwm, Config::kSearchPwm);
  }
}

Lines readLines() {
  return {
      digitalRead(Pins::kLineLeft) == Config::kWhiteLevel,
      digitalRead(Pins::kLineRight) == Config::kWhiteLevel,
  };
}

bool seesWhite(const Lines& lines) {
  return lines.leftWhite || lines.rightWhite;
}

uint16_t pingCm(uint8_t trigger, uint8_t echo) {
  digitalWrite(trigger, LOW);
  delayMicroseconds(2);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);

  const uint32_t echoUs = pulseIn(echo, HIGH, Config::kEchoTimeoutUs);
  if (echoUs == 0) {
    return 0;
  }

  const uint16_t cm = static_cast<uint16_t>((echoUs + 29UL) / 58UL);
  return (cm >= Config::kMinCm && cm <= Config::kTargetCm) ? cm : 0;
}

bool latchWhite(Lines& detectedLines) {
  detectedLines = readLines();
  if (!seesWhite(detectedLines)) {
    return false;
  }
  stopMotors();
  return true;
}

bool waitWhileCheckingLine(uint16_t durationMs, Lines& detectedLines) {
  const uint32_t start = millis();
  while ((millis() - start) < durationMs) {
    if (latchWhite(detectedLines)) {
      return false;
    }
    delay(1);
  }
  return true;
}

bool scanFront(Scan& scan, Lines& detectedLines) {
  for (uint8_t i = 0; i < 3; ++i) {
    if (latchWhite(detectedLines)) {
      return false;
    }
    scan.cm[i] = pingCm(Pins::kTrig[i], Pins::kEcho[i]);
    if (gMode == Mode::kSearch && scan.cm[i] != 0) {
      // Stop the rotating chassis as soon as the first front target is seen;
      // the remaining sensors then finish the same scan from a nearly fixed pose.
      stopMotors();
    }
    if (latchWhite(detectedLines) ||
        !waitWhileCheckingLine(Config::kPingGapMs, detectedLines)) {
      return false;
    }
  }
  return true;
}

Target chooseTarget(const Scan& scan) {
  const bool left = scan.cm[0] != 0;
  const bool center = scan.cm[1] != 0;
  const bool right = scan.cm[2] != 0;
  if (!left && !center && !right) {
    return {false, 0, 0};
  }

  uint16_t nearest = Config::kTargetCm + 1U;
  for (uint8_t i = 0; i < 3; ++i) {
    if (scan.cm[i] != 0 && scan.cm[i] < nearest) {
      nearest = scan.cm[i];
    }
  }

  int8_t direction = 0;
  // The center sensor has absolute steering priority: as soon as it sees the
  // target, cancel the differential turn and drive both wheels equally.
  if (!center && left && right) {
    if (scan.cm[0] + 5U < scan.cm[2]) {
      direction = kLeft;
    } else if (scan.cm[2] + 5U < scan.cm[0]) {
      direction = kRight;
    }
  } else if (!center) {
    direction = left ? kLeft : kRight;
  }

  return {true, nearest, direction};
}

void followTarget(const Target& target) {
  if (target.cm <= Config::kAttackCm) {
    gMode = Mode::kAttack;
    if (target.direction == kLeft) {
      drive(150, 225);
    } else if (target.direction == kRight) {
      drive(Config::kAttackOuterPwm, Config::kAttackInnerPwm);
    } else {
      drive(Config::kAttackStraightPwm, Config::kAttackStraightPwm);
    }
    return;
  }

  gMode = Mode::kTrack;
  if (target.direction == kLeft) {
    drive(Config::kTrackInnerPwm, Config::kTrackOuterPwm);
  } else if (target.direction == kRight) {
    drive(Config::kTrackOuterPwm, Config::kTrackInnerPwm);
  } else {
    drive(Config::kTrackStraightPwm, Config::kTrackStraightPwm);
  }
}

int8_t chooseEdgeTurn(const Lines& lines) {
  if (lines.rightWhite && !lines.leftWhite) {
    return kLeft;
  }
  if (lines.leftWhite && !lines.rightWhite) {
    return kRight;
  }
  return kLeft;  // Both white: use the default search direction.
}

void finishEdgeEscape() {
  drive(-Config::kReversePwm, -Config::kReversePwm);
  delay(Config::kExtraReverseMs);
  stopMotors();
  delay(Config::kMotorPauseMs);
  gMode = Mode::kSearch;
  gSearchDirection = gEdgeTurnDirection;
  spinInPlace(gSearchDirection);
}

void escapeFromLine(const Lines& firstReading) {
  gMode = Mode::kEdge;
  gEdgeTurnDirection = chooseEdgeTurn(firstReading);
  digitalWrite(LED_BUILTIN, LOW);
  stopMotors();
  delay(Config::kMotorPauseMs);
  drive(-Config::kReversePwm, -Config::kReversePwm);

  const uint32_t start = millis();
  while (seesWhite(readLines())) {
    if ((millis() - start) >= Config::kClearLineTimeoutMs) {
      // Stop instead of reversing forever if an IR signal is stuck.
      stopMotors();
      gLineFault = true;
      return;
    }
    delay(1);
  }
  finishEdgeEscape();
}

void updateLed() {
  if (gMode == Mode::kSearch) {
    const bool on =
        ((millis() / Config::kLedHalfPeriodMs) % 2UL) != 0;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
  } else {
    digitalWrite(LED_BUILTIN,
                 (gMode == Mode::kTrack || gMode == Mode::kAttack) ? HIGH
                                                                  : LOW);
  }
}

char modeLetter() {
  if (gMode == Mode::kSearch) return 'S';
  if (gMode == Mode::kTrack) return 'T';
  if (gMode == Mode::kAttack) return 'A';
  return 'E';
}

void printCm(uint16_t cm) {
  if (cm == 0) Serial.print('-');
  else Serial.print(cm);
}

void telemetry(const Scan& scan, const Lines& lines) {
  const uint32_t now = millis();
  if ((now - gLastTelemetryMs) < Config::kTelemetryMs) return;
  gLastTelemetryMs = now;

  Serial.print(F("mode="));
  Serial.print(modeLetter());
  Serial.print(F(" line="));
  Serial.print(lines.leftWhite ? '1' : '0');
  Serial.print(lines.rightWhite ? '1' : '0');
  Serial.print(F(" cm="));
  for (uint8_t i = 0; i < 3; ++i) {
    if (i != 0) Serial.print(',');
    printCm(scan.cm[i]);
  }
  Serial.print(F(" motor="));
  Serial.print(gLeftCommand);
  Serial.print(',');
  Serial.println(gRightCommand);
}

void outputLow(uint8_t pin) {
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
}

void setup() {
  outputLow(Pins::kLeftEn);
  outputLow(Pins::kLeftIn1);
  outputLow(Pins::kLeftIn2);
  outputLow(Pins::kRightEn);
  outputLow(Pins::kRightIn1);
  outputLow(Pins::kRightIn2);
  stopMotors();

  for (uint8_t i = 0; i < 3; ++i) {
    outputLow(Pins::kTrig[i]);
    pinMode(Pins::kEcho[i], INPUT);
  }
  outputLow(Pins::kUnusedRearTrig);
  pinMode(Pins::kLineLeft, INPUT_PULLUP);
  pinMode(Pins::kLineRight, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  Serial.begin(115200);
  Serial.println(F("SumoBot simple firmware: FL,FC,FR"));
  delay(Config::kStartupMs);
}

void loop() {
  Lines lines = readLines();

  if (gLineFault) {
    stopMotors();
    updateLed();
    if (seesWhite(lines)) return;
    gLineFault = false;
    finishEdgeEscape();
    return;
  }

  if (seesWhite(lines)) {
    escapeFromLine(lines);
    return;
  }

  if (gMode == Mode::kSearch) {
    spinInPlace(gSearchDirection);
  }

  Scan scan = {};
  Lines detectedLines = {};
  if (!scanFront(scan, detectedLines)) {
    if (seesWhite(detectedLines)) escapeFromLine(detectedLines);
    return;
  }

  const Target target = chooseTarget(scan);
  if (target.found) {
    if (gMode == Mode::kSearch) {
      stopMotors();
      delay(Config::kMotorPauseMs);
      lines = readLines();
      if (seesWhite(lines)) {
        escapeFromLine(lines);
        return;
      }
    }
    followTarget(target);
  } else {
    if (gMode == Mode::kTrack || gMode == Mode::kAttack) {
      stopMotors();
      delay(Config::kMotorPauseMs);
    }
    gMode = Mode::kSearch;
    spinInPlace(gSearchDirection);
  }

  updateLed();
  telemetry(scan, readLines());
}
