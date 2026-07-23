#include <Servo.h>
#include "MPU6050.h"
#include "I2Cdev.h"

Servo myServo;
MPU6050 mpu;

float gyroAngleY = 0;      // running angle estimate, degrees
unsigned long lastTime = 0;
const float GYRO_SCALE = 131.0; // LSB/(deg/s) for default ±250 deg/s range

bool moveInProgress = false;
int targetAngle = 90; // resting/neutral servo position

void setup() {
  Serial.begin(9600);
  initialize();
  myServo.attach(9);
  myServo.write(targetAngle);
  lastTime = millis();
}

void loop() {
  updateGyroAngle();

  if (Serial.available()) {
    int angle = Serial.parseInt();
    if (angle >= 0 && angle <= 180) {
      myServo.write(angle);
      moveInProgress = true;
    }
  }

  // once a move is done, settle back to 0 using gyro Y feedback
  if (moveInProgress && moveFinished()) {
    settleToZero();
    moveInProgress = false;
  }
}

void initialize(){
  Wire.begin();
  Serial.println("Initializing MPU...");
  mpu.initialize();
  Serial.println("MPU initialized");

  Serial.println("Calibrating... keep sensor still");
  mpu.CalibrateGyro(6);
  mpu.CalibrateAccel(6);
  Serial.println("Calibration complete");
  mpu.PrintActiveOffsets();

  gyroAngleY = 0;
}

// call this every loop to keep the angle estimate current
void updateGyroAngle() {
  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0; // seconds
  lastTime = now;

  int16_t gy = mpu.getRotationY();
  float gyroRateY = gy / GYRO_SCALE; // deg/s

  gyroAngleY += gyroRateY * dt;
}

// placeholder: replace with however you actually detect "move finished"
// e.g. a fixed delay, a flag set elsewhere, or checking servo settle time
bool moveFinished() {
  return true; // stub, see note below
}

// nudge servo back toward 0 using gyro Y as feedback
void settleToZero() {
  const float tolerance = 1.0; // degrees
  const int maxIterations = 200;
  int iterations = 0;

  int currentServoPos = myServo.read();

  while (abs(gyroAngleY) > tolerance && iterations < maxIterations) {
    updateGyroAngle();

    // simple proportional correction: nudge servo opposite the drift direction
    int correction = (gyroAngleY > 0) ? -1 : 1;
    currentServoPos += correction;
    currentServoPos = constrain(currentServoPos, 0, 180);
    myServo.write(currentServoPos);

    delay(15); // let servo catch up
    iterations++;
  }

  gyroAngleY = 0; // reset baseline once settled
}