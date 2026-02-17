/*
  JSUMO Fast Line Follower (rev3)
  Adapted to onboard pin map from robot PCB labels.

  Confirmed from board print:
  - D10: Left Motor PWM
  - D12: Left Motor DIR
  - D11: Right Motor PWM
  - D13: Right Motor DIR
  - A0 : Start button
  - D8 : User LED1
  - A1 : Selected analog sensor output
  - A2 : Sensor select bit-0
  - A4 : Sensor select bit-1
  - A5 : Sensor select bit-2
  - D4 : Sensor select bit-3
*/

// Requested legacy names kept for compatibility with your original snippet
int RightSensor = A5;            // Sensor Select Bit-2
int RightDiagonalSensor = 4;     // Sensor Select Bit-3 (D4)
int MiddleSensor = 2;            // Not used as direct sensor input (legacy alias)
int LeftDiagonalSensor = 1;      // Not used as direct sensor input (legacy alias)
int LeftSensor = 0;              // Not used as direct sensor input (legacy alias)

int LeftLine = A2;               // Sensor Select Bit-0
int RightLine = A4;              // Sensor Select Bit-1
int Start = A0;                  // Start Button Pin

int Led1 = 8;                    // User LED1
int LastValue = 0;               // -1 = left, 1 = right, 0 = straight

// Actual robot motor pins from PCB
const int LeftMotorPWM = 10;
const int LeftMotorDIR = 12;
const int RightMotorPWM = 11;
const int RightMotorDIR = 13;

// Sensor multiplexer pins from PCB
const int SensorAnalogOut = A1;
const int SelBit0 = A2;
const int SelBit1 = A4;
const int SelBit2 = A5;
const int SelBit3 = 4; // D4

// Which sensors to follow (1..16). Tune if needed.
const uint8_t LeftTrackSensorIndex = 7;
const uint8_t RightTrackSensorIndex = 8;

// Speeds (0..255)
const int BaseSpeed = 150;
const int TurnSpeed = 110;
const int SearchSpeed = 115;
const int MaxSpeedFromTrim = 230;

// Threshold: lower value usually means darker line.
const int LineThreshold = 500;

const bool StartActiveLow = true;          // A0 button typically active LOW
const unsigned long AutoStartMs = 2000UL;  // fail-safe auto start

bool started = false;
unsigned long bootMs = 0;

void setMotor(int leftSpeed, int rightSpeed) {
  leftSpeed = constrain(leftSpeed, -255, 255);
  rightSpeed = constrain(rightSpeed, -255, 255);

  digitalWrite(LeftMotorDIR, leftSpeed >= 0 ? HIGH : LOW);
  digitalWrite(RightMotorDIR, rightSpeed >= 0 ? HIGH : LOW);

  analogWrite(LeftMotorPWM, abs(leftSpeed));
  analogWrite(RightMotorPWM, abs(rightSpeed));
}

void stopMotors() {
  analogWrite(LeftMotorPWM, 0);
  analogWrite(RightMotorPWM, 0);
}

bool startPressed() {
  int s = digitalRead(Start);
  return StartActiveLow ? (s == LOW) : (s == HIGH);
}

void selectSensor(uint8_t sensorIndex1to16) {
  // Convert 1..16 -> 0..15
  uint8_t idx = constrain(sensorIndex1to16, 1, 16) - 1;

  digitalWrite(SelBit0, (idx & 0x01) ? HIGH : LOW);
  digitalWrite(SelBit1, (idx & 0x02) ? HIGH : LOW);
  digitalWrite(SelBit2, (idx & 0x04) ? HIGH : LOW);
  digitalWrite(SelBit3, (idx & 0x08) ? HIGH : LOW);

  delayMicroseconds(120);
}

int readSensor(uint8_t sensorIndex1to16) {
  selectSensor(sensorIndex1to16);
  return analogRead(SensorAnalogOut);
}

void setup() {
  pinMode(RightSensor, OUTPUT);          // A5 select bit
  pinMode(RightDiagonalSensor, OUTPUT);  // D4 select bit
  pinMode(LeftLine, OUTPUT);             // A2 select bit
  pinMode(RightLine, OUTPUT);            // A4 select bit

  pinMode(SensorAnalogOut, INPUT);       // A1 selected analog input

  if (StartActiveLow) {
    pinMode(Start, INPUT_PULLUP);
  } else {
    pinMode(Start, INPUT);
  }

  pinMode(Led1, OUTPUT);

  pinMode(LeftMotorPWM, OUTPUT);
  pinMode(LeftMotorDIR, OUTPUT);
  pinMode(RightMotorPWM, OUTPUT);
  pinMode(RightMotorDIR, OUTPUT);

  stopMotors();
  digitalWrite(Led1, LOW);
  bootMs = millis();

  // Quick confirmation pulse for both motors.
  setMotor(120, 120);
  delay(140);
  stopMotors();
}

void loop() {
  if (!started) {
    if (startPressed() || (millis() - bootMs >= AutoStartMs)) {
      started = true;
      digitalWrite(Led1, HIGH);
      delay(120);
    } else {
      return;
    }
  }

  // Optional speed knob from trimpot A3.
  int trim = analogRead(A3);
  int dynamicBase = map(trim, 0, 1023, 100, MaxSpeedFromTrim);
  dynamicBase = constrain(dynamicBase, 100, MaxSpeedFromTrim);

  int leftValue = readSensor(LeftTrackSensorIndex);
  int rightValue = readSensor(RightTrackSensorIndex);

  bool leftOnLine = (leftValue < LineThreshold);
  bool rightOnLine = (rightValue < LineThreshold);

  if (leftOnLine && rightOnLine) {
    setMotor(dynamicBase, dynamicBase);
    LastValue = 0;
  } else if (leftOnLine && !rightOnLine) {
    setMotor(TurnSpeed, dynamicBase);
    LastValue = -1;
  } else if (!leftOnLine && rightOnLine) {
    setMotor(dynamicBase, TurnSpeed);
    LastValue = 1;
  } else {
    if (LastValue <= 0) {
      setMotor(-SearchSpeed, SearchSpeed);
    } else {
      setMotor(SearchSpeed, -SearchSpeed);
    }
  }
}
