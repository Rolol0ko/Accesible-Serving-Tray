#include <Arduino.h>
#include <AccelStepper.h>

const int stepPin = 9;
const int directionPin = 8;
const int disablePin = 5;
const int bigButtonPin = 2;
const int closeLimitPin = 4;
const int farLimitPin = 3;

AccelStepper stepper(AccelStepper::DRIVER, stepPin, directionPin);
const float motorSpeed = 800.0;
const float motorAcceleration = 600.0;
const float minPulseWidth = 200;
const long travelTarget = 10000L;

enum TrayPosition {POSITION_UNKNOWN, POSITION_CLOSE, POSITION_FAR};
TrayPosition currentPosition = POSITION_UNKNOWN;
bool isMoving = false;

void enableMotor() {
  digitalWrite(disablePin, LOW);
  Serial.println("Motor energized");
}
void disableMotor() {
  digitalWrite(disablePin, HIGH);
  Serial.println("Motor de-energized");
}
void stopAtLimit(TrayPosition newPosition) {
  disableMotor();
  isMoving = false;
  currentPosition = newPosition;
  if (newPosition == POSITION_FAR) {
    Serial.println("FAR limit reached");
  } else {
    Serial.println("CLOSE limit reached");
  }
}
void stopOnFault() {
  disableMotor();
  isMoving = false;
  currentPosition = POSITION_UNKNOWN;
  Serial.println("ERROR: Position unknown, re-zero");
}
void setup() {
  Serial.begin(9600);
  pinMode(stepPin, OUTPUT);
  pinMode(directionPin, OUTPUT);
  pinMode(disablePin, OUTPUT);
  pinMode(bigButtonPin, INPUT_PULLUP);
  pinMode(closeLimitPin, INPUT_PULLUP);
  pinMode(farLimitPin, INPUT_PULLUP);
  // Stepper Settings
  stepper.setMaxSpeed(motorSpeed);
  stepper.setAcceleration(motorAcceleration);
  stepper.setMinPulseWidth(minPulseWidth);
  // Startup Homing
  digitalWrite(disablePin, HIGH);
  Serial.println("Manually slide tray to CLOSE or FAR");
}
void loop() {
  // Read Buttons (Once Per Loop)
  bool closePressed = (digitalRead(closeLimitPin) == LOW);
  bool farPressed = (digitalRead(farLimitPin) == LOW);
  bool bigButtonPressed = (digitalRead(bigButtonPin) == LOW);
  // Check Zeroing
  if (currentPosition == POSITION_UNKNOWN){
    if (closePressed && !farPressed) {
      currentPosition = POSITION_CLOSE;
      Serial.println("Tray zeroed at CLOSE");
    } else if (farPressed && !closePressed) {
      currentPosition = POSITION_FAR;
      Serial.println("Tray zeroed at FAR");
    }
  }
  // Check Big Button and Start Movement
  if (bigButtonPressed && !isMoving) {
    stepper.setCurrentPosition(0);
    if (currentPosition == POSITION_CLOSE) {
      stepper.moveTo(travelTarget);
      Serial.println("Moving towards FAR");
    } else {
      stepper.moveTo(-travelTarget);
      Serial.println("Moving towards CLOSE");
    }
    enableMotor();
    isMoving = true;
  }
  // Check Limit Switches
  if (currentPosition == POSITION_CLOSE && farPressed) {
    stopAtLimit(POSITION_FAR);
  } else if (currentPosition == POSITION_FAR && closePressed) {
    stopAtLimit(POSITION_CLOSE);
  }
  if (isMoving) {
    // Move the motor one step and check if there is overtravel
    stepper.run();
    if (stepper.distanceToGo() == 0) {
      stopOnFault();
    }
  }
}