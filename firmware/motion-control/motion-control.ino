#include <SPI.h>
#include <math.h>

// ================= PINS =================

const uint32_t RIGHT_FWD = PA9;
const uint32_t RIGHT_REV = PA8;
const uint32_t LEFT_FWD  = PA10;
const uint32_t LEFT_REV  = PA11;

const uint32_t RIGHT_ENC_A = PA0;
const uint32_t RIGHT_ENC_B = PA1;
const uint32_t LEFT_ENC_A  = PA6;
const uint32_t LEFT_ENC_B  = PA7;

const uint32_t BUTTON     = PC14;
const uint32_t TOP_LED    = PC13;
const uint32_t BOTTOM_LED = PB1;

const uint32_t IMU_CS   = PB0;
const uint32_t IMU_SCK  = PB3;
const uint32_t IMU_MISO = PB4;
const uint32_t IMU_MOSI = PB5;

// ================= MOTION SETTINGS =================

const float TURN_ANGLE = 90.0f;

const float MAX_RATE = 400.0f;
const float ACCEL    = 4000.0f;
const float DECEL    = 2000.0f;
const float MIN_RATE = 60.0f;

const int MIN_PWM = 20;
const int MAX_PWM = 95;

// Velocity PI controller.
const float RATE_KP = 0.15f;
const float RATE_KI = 0.30f;
const float RATE_FF = 0.05f;

// Encoder synchronization.
const float SYNC_KP = 0.35f;
const float SYNC_KI = 0.0f;
const float SYNC_KD = 0.0f;
const float MAX_SYNC_CORRECTION = 8.0f;

// Active braking hysteresis.
//
// Begin braking when measured velocity exceeds
// target velocity by BRAKE_ENTER_RATE.
//
// Resume driving when the difference falls
// below BRAKE_EXIT_RATE.

const float BRAKE_ENTER_RATE = 20.0f;
const float BRAKE_EXIT_RATE  = 10.0f;

const unsigned long MIN_BRAKE_PULSE_MS = 10;

// Final predictive braking.
const float BRAKE_PREDICTION = 0.02665f;

// Maximum PWM change per second.
const float PWM_RISE_RATE = 600.0f;
const float PWM_FALL_RATE = 1200.0f;

const float GYRO_SIGN = -1.0f;

// Stationary detection.
const float STATIONARY_RATE = 3.0f;
const unsigned long STATIONARY_MS = 30;
const unsigned long MAX_BRAKE_MS = 1000;

// Safety limits.
const long MAX_TURN_COUNTS = 350;
const float MAX_SAFE_RATE = 850.0f;

const unsigned long TIMEOUT_MS = 6000;
const unsigned long STALL_MS = 700;
const unsigned long SAMPLE_US = 5000;

// ================= MPU-6500 =================

SPIClass imuSPI(IMU_MOSI, IMU_MISO, IMU_SCK);

SPISettings imuSettings(
    1000000, MSBFIRST, SPI_MODE0
);

const uint8_t WHO_AM_I    = 0x75;
const uint8_t PWR_MGMT_1  = 0x6B;
const uint8_t PWR_MGMT_2  = 0x6C;
const uint8_t USER_CTRL   = 0x6A;
const uint8_t CONFIG      = 0x1A;
const uint8_t GYRO_CONFIG = 0x1B;
const uint8_t SMPLRT_DIV  = 0x19;
const uint8_t GYRO_ZOUT_H = 0x47;

const float GYRO_SCALE = 32.8f;

float gyroBias = 0;
float heading = 0;

float rawRate = 0;
float angularRate = 0;
float previousRate = 0;
float sampleDt = 0;

unsigned long lastSample = 0;

// ================= TELEMETRY =================

float finalTurnError = 0;
float peakAngularRate = 0;
float finalBrakingRate = 0;

unsigned long movementDuration = 0;
unsigned long settlingDuration = 0;
unsigned long totalDuration = 0;

unsigned long lastMotionAt = 0;

int activeBrakeEvents = 0;

// ================= ENCODERS =================

const int8_t QUADRATURE[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

long rightCount = 0;
long leftCount = 0;

uint8_t previousRight = 0;
uint8_t previousLeft = 0;

unsigned long lastRightEdge = 0;
unsigned long lastLeftEdge = 0;

uint8_t encoderState(uint32_t a, uint32_t b) {
  return (digitalRead(a) << 1) | digitalRead(b);
}

void resetEncoders() {
  rightCount = 0;
  leftCount = 0;

  previousRight =
      encoderState(RIGHT_ENC_A, RIGHT_ENC_B);

  previousLeft =
      encoderState(LEFT_ENC_A, LEFT_ENC_B);

  lastRightEdge = millis();
  lastLeftEdge = millis();
}

void updateEncoders() {
  uint8_t right =
      encoderState(RIGHT_ENC_A, RIGHT_ENC_B);

  uint8_t left =
      encoderState(LEFT_ENC_A, LEFT_ENC_B);

  int8_t rightStep =
      QUADRATURE[(previousRight << 2) | right];

  int8_t leftStep =
      QUADRATURE[(previousLeft << 2) | left];

  previousRight = right;
  previousLeft = left;

  unsigned long now = millis();

  if (rightStep != 0) {
    rightCount += rightStep;
    lastRightEdge = now;
    lastMotionAt = now;
  }

  if (leftStep != 0) {
    leftCount += leftStep;
    lastLeftEdge = now;
    lastMotionAt = now;
  }
}

// ================= MOTOR CONTROL =================

enum MotorMode {
  MOTOR_COAST,
  MOTOR_DRIVE,
  MOTOR_BRAKE
};

MotorMode motorMode = MOTOR_COAST;

unsigned long modeStartedAt = 0;

void stopMotors() {
  pinMode(RIGHT_FWD, OUTPUT);
  pinMode(RIGHT_REV, OUTPUT);
  pinMode(LEFT_FWD, OUTPUT);
  pinMode(LEFT_REV, OUTPUT);

  digitalWrite(RIGHT_FWD, LOW);
  digitalWrite(RIGHT_REV, LOW);
  digitalWrite(LEFT_FWD, LOW);
  digitalWrite(LEFT_REV, LOW);

  motorMode = MOTOR_COAST;
  modeStartedAt = millis();
}

void brakeAll() {
  if (motorMode == MOTOR_BRAKE) {
    return;
  }

  pinMode(RIGHT_FWD, OUTPUT);
  pinMode(RIGHT_REV, OUTPUT);
  pinMode(LEFT_FWD, OUTPUT);
  pinMode(LEFT_REV, OUTPUT);

  digitalWrite(RIGHT_FWD, HIGH);
  digitalWrite(RIGHT_REV, HIGH);
  digitalWrite(LEFT_FWD, HIGH);
  digitalWrite(LEFT_REV, HIGH);

  motorMode = MOTOR_BRAKE;
  modeStartedAt = millis();
}

void driveTurn(int rightPWM, int leftPWM) {

  // Restore GPIO inputs to LOW before
  // transitioning back from braking to PWM.

  if (motorMode != MOTOR_DRIVE) {
    stopMotors();

    motorMode = MOTOR_DRIVE;
    modeStartedAt = millis();
  }

  analogWrite(
      RIGHT_REV,
      constrain(rightPWM, 0, MAX_PWM)
  );

  analogWrite(
      LEFT_FWD,
      constrain(leftPWM, 0, MAX_PWM)
  );
}

// ================= SPI COMMUNICATION =================

void writeRegister(uint8_t reg, uint8_t value) {
  imuSPI.beginTransaction(imuSettings);

  digitalWrite(IMU_CS, LOW);

  imuSPI.transfer(reg & 0x7F);
  imuSPI.transfer(value);

  digitalWrite(IMU_CS, HIGH);

  imuSPI.endTransaction();
}

uint8_t readRegister(uint8_t reg) {
  imuSPI.beginTransaction(imuSettings);

  digitalWrite(IMU_CS, LOW);

  imuSPI.transfer(reg | 0x80);
  uint8_t value = imuSPI.transfer(0x00);

  digitalWrite(IMU_CS, HIGH);

  imuSPI.endTransaction();

  return value;
}

int16_t readGyroZ() {
  imuSPI.beginTransaction(imuSettings);

  digitalWrite(IMU_CS, LOW);

  imuSPI.transfer(GYRO_ZOUT_H | 0x80);

  uint8_t highByte = imuSPI.transfer(0x00);
  uint8_t lowByte  = imuSPI.transfer(0x00);

  digitalWrite(IMU_CS, HIGH);

  imuSPI.endTransaction();

  return (int16_t)(
      ((uint16_t)highByte << 8) | lowByte
  );
}

bool initializeIMU() {
  if (readRegister(WHO_AM_I) != 0x70) {
    return false;
  }

  writeRegister(PWR_MGMT_1, 0x80);
  delay(100);

  writeRegister(USER_CTRL, 0x10);
  writeRegister(PWR_MGMT_1, 0x01);
  writeRegister(PWR_MGMT_2, 0x00);

  delay(100);

  writeRegister(CONFIG, 0x03);

  // +/- 1000 degrees/sec.
  writeRegister(GYRO_CONFIG, 0x10);

  // 200 Hz sampling.
  writeRegister(SMPLRT_DIV, 0x04);

  delay(200);

  return readRegister(WHO_AM_I) == 0x70 &&
         readRegister(GYRO_CONFIG) == 0x10;
}

void resetHeading() {
  heading = 0;

  rawRate =
      GYRO_SIGN *
      (readGyroZ() - gyroBias) / GYRO_SCALE;

  previousRate = rawRate;
  angularRate = rawRate;

  lastSample = micros();
}

void calibrateGyro() {
  stopMotors();

  digitalWrite(TOP_LED, HIGH);
  digitalWrite(BOTTOM_LED, HIGH);

  const int samples = 600;
  int64_t total = 0;

  for (int i = 0; i < samples; i++) {
    total += readGyroZ();
    delay(5);
  }

  gyroBias = (float)total / samples;

  resetHeading();

  digitalWrite(TOP_LED, LOW);
  digitalWrite(BOTTOM_LED, LOW);
}

bool updateGyro() {
  unsigned long now = micros();

  if (now - lastSample < SAMPLE_US) {
    return false;
  }

  sampleDt =
      (now - lastSample) / 1000000.0f;

  lastSample = now;

  rawRate =
      GYRO_SIGN *
      (readGyroZ() - gyroBias) / GYRO_SCALE;

  heading +=
      0.5f *
      (previousRate + rawRate) *
      sampleDt;

  previousRate = rawRate;

  angularRate +=
      0.35f * (rawRate - angularRate);

  peakAngularRate =
      max(peakAngularRate, rawRate);

  if (fabsf(rawRate) > STATIONARY_RATE) {
    lastMotionAt = millis();
  }

  return true;
}

// ================= FINAL BRAKING =================

bool brakeAndSettle() {
  brakeAll();

  unsigned long started = millis();
  unsigned long stationarySince = 0;

  bool passed = true;
  bool settled = false;

  while (millis() - started < MAX_BRAKE_MS) {

    updateEncoders();
    updateGyro();

    unsigned long now = millis();

    if (digitalRead(BUTTON) == LOW) {
      passed = false;
    }

    bool gyroStopped =
        fabsf(angularRate) < STATIONARY_RATE &&
        fabsf(rawRate) < STATIONARY_RATE;

    bool encodersStopped =
        now - lastRightEdge >= STATIONARY_MS &&
        now - lastLeftEdge >= STATIONARY_MS;

    if (gyroStopped && encodersStopped) {

      if (stationarySince == 0) {
        stationarySince = now;
      }

      if (now - stationarySince >= STATIONARY_MS) {
        settled = true;
        break;
      }

    } else {
      stationarySince = 0;
    }
  }

  stopMotors();

  return passed && settled;
}

bool abortMovement() {
  brakeAndSettle();
  return false;
}

// ================= VELOCITY CONTROL =================

bool turnRight(float targetAngle) {
  stopMotors();

  resetEncoders();
  resetHeading();

  peakAngularRate = 0;
  finalBrakingRate = 0;
  activeBrakeEvents = 0;

  movementDuration = 0;
  settlingDuration = 0;
  totalDuration = 0;

  float targetRate = 0;
  float rateIntegral = 0;

  float syncCorrection = 0;

  float rightPWM = MIN_PWM;
  float leftPWM = MIN_PWM;

  unsigned long started = millis();
  unsigned long lastSync = started;

  lastMotionAt = started;

  driveTurn(MIN_PWM, MIN_PWM);

  while (true) {
    updateEncoders();

    unsigned long now = millis();

    long rightProgress = abs(rightCount);
    long leftProgress = abs(leftCount);

    // Safety checks.

    if (digitalRead(BUTTON) == LOW ||
        now - started >= TIMEOUT_MS ||
        now - lastRightEdge >= STALL_MS ||
        now - lastLeftEdge >= STALL_MS ||
        rightProgress >= MAX_TURN_COUNTS ||
        leftProgress >= MAX_TURN_COUNTS ||
        heading < -10.0f ||
        fabsf(rawRate) >= MAX_SAFE_RATE) {

      return abortMovement();
    }

    if (!updateGyro()) {
      continue;
    }

    float dt = sampleDt;

    if (dt > 0.05f) {
      return abortMovement();
    }

    float remaining = targetAngle - heading;

    float predictedOvershoot = constrain(
        max(0.0f, angularRate) *
        BRAKE_PREDICTION,
        0.0f, 15.0f
    );

    // Final braking only.
    // No repeated braking pulses during movement.

    if (remaining <= predictedOvershoot) {

      finalBrakingRate = rawRate;

      bool passed = brakeAndSettle();

      totalDuration = millis() - started;
      movementDuration = lastMotionAt - started;

      settlingDuration =
          totalDuration - movementDuration;

      finalTurnError = heading - targetAngle;

      return passed;
    }

    // ================= VELOCITY PROFILE =================

    float usableRemaining = max(
        0.0f,
        remaining - predictedOvershoot
    );

    float brakingRate = sqrtf(
        2.0f * DECEL * usableRemaining
    );

    float desiredRate = constrain(
        brakingRate,
        MIN_RATE,
        MAX_RATE
    );

    // Limit acceleration.
    // Follow braking envelope when slowing.

    targetRate = min(
        desiredRate,
        targetRate + ACCEL * dt
    );

    // ================= VELOCITY PI =================

    float rateError = targetRate - angularRate;

    float candidateIntegral = constrain(
        rateIntegral + rateError * dt,
        -60.0f, 60.0f
    );

    float feedforward =
        MIN_PWM + RATE_FF * targetRate;

    float rawBase =
        feedforward +
        RATE_KP * rateError +
        RATE_KI * candidateIntegral;

    // Integral anti-windup.

    if ((rawBase >= 0 &&
         rawBase <= MAX_PWM) ||
        (rawBase > MAX_PWM &&
         rateError < 0) ||
        (rawBase < 0 &&
         rateError > 0)) {

      rateIntegral = candidateIntegral;
    }

    float base = constrain(
        feedforward +
        RATE_KP * rateError +
        RATE_KI * rateIntegral,
        0.0f,
        (float)MAX_PWM
    );

    // ================= ENCODER SYNC =================

    // Update at 50 Hz rather than 200 Hz.
    // Proportional control only.

    if (now - lastSync >= 20) {

      lastSync = now;

      float syncError =
          rightProgress - leftProgress;

      float desiredCorrection = constrain(
          SYNC_KP * syncError,
          -MAX_SYNC_CORRECTION,
          MAX_SYNC_CORRECTION
      );

      // Smooth encoder correction.
      syncCorrection += 0.25f *
          (desiredCorrection - syncCorrection);
    }

    // Reduce synchronization influence
    // when little motor power is requested.

    float syncScale = constrain(
        base / MIN_PWM,
        0.0f, 1.0f
    );

    float desiredRightPWM = constrain(
        base - syncCorrection * syncScale,
        0.0f, (float)MAX_PWM
    );

    float desiredLeftPWM = constrain(
        base + syncCorrection * syncScale,
        0.0f, (float)MAX_PWM
    );

    // ================= PWM SLEW LIMIT =================

    float maxIncrease = PWM_RISE_RATE * dt;
    float maxDecrease = PWM_FALL_RATE * dt;

    rightPWM += constrain(
        desiredRightPWM - rightPWM,
        -maxDecrease,
        maxIncrease
    );

    leftPWM += constrain(
        desiredLeftPWM - leftPWM,
        -maxDecrease,
        maxIncrease
    );

    // Keep floating-point PWM internally.
    // Only round when writing to hardware.

    driveTurn(
        (int)(rightPWM + 0.5f),
        (int)(leftPWM + 0.5f)
    );
  }
}

// ================= LED DEBUGGING =================

bool debugDelay(unsigned long duration) {

  unsigned long started = millis();

  while (millis() - started < duration) {

    if (digitalRead(BUTTON) == LOW) {
      return false;
    }

    delay(5);
  }

  return true;
}

bool flashLEDs(bool top,
               bool bottom,
               unsigned long duration) {

  digitalWrite(TOP_LED, top ? HIGH : LOW);
  digitalWrite(BOTTOM_LED, bottom ? HIGH : LOW);

  bool passed = debugDelay(duration);

  digitalWrite(TOP_LED, LOW);
  digitalWrite(BOTTOM_LED, LOW);

  return passed;
}

bool flashNumber(int count, bool top, bool bottom) {

  count = constrain(count, 0, 100);

  // A long pulse represents zero.

  if (count == 0) {
    return flashLEDs(top, bottom, 1200);
  }

  for (int i = 0; i < count; i++) {

    if (!flashLEDs(top, bottom, 120)) {
      return false;
    }

    if (!debugDelay(180)) {
      return false;
    }
  }

  return true;
}

bool reportAngleError() {

  int flashes =
      (int)(fabsf(finalTurnError) * 2.0f + 0.5f);

  if (flashes == 0) {
    return flashLEDs(true, true, 1500);
  }

  return flashNumber(
      flashes,
      finalTurnError > 0,
      finalTurnError < 0
  );
}

void reportResults() {

  digitalWrite(TOP_LED, LOW);
  digitalWrite(BOTTOM_LED, LOW);

  bool reporting = debugDelay(2000);

  while (reporting &&
         digitalRead(BUTTON) == HIGH) {

    // PHASE 1: angular error
    // 0.5 degrees per flash.

    if (!reportAngleError()) break;
    if (!debugDelay(2000)) break;

    // PHASE 2: physical movement duration
    // Both LEDs, 25 ms per flash.

    int movementFlashes =
        (movementDuration + 12) / 25;

    if (!flashNumber(
        movementFlashes, true, true
    )) break;

    if (!debugDelay(2000)) break;

    // PHASE 3: settling duration
    // Both LEDs, 25 ms per flash.

    int settlingFlashes =
        (settlingDuration + 12) / 25;

    if (!flashNumber(
        settlingFlashes, true, true
    )) break;

    if (!debugDelay(2000)) break;

    // PHASE 4: peak angular velocity
    // Top LED, 50 deg/s per flash.

    int peakFlashes =
        (int)(peakAngularRate / 50.0f + 0.5f);

    if (!flashNumber(
        peakFlashes, true, false
    )) break;

    if (!debugDelay(2000)) break;

    // PHASE 5: velocity at final braking
    // Bottom LED, 25 deg/s per flash.

    int brakeFlashes =
        (int)(fabsf(finalBrakingRate) /
              25.0f + 0.5f);

    if (!flashNumber(
        brakeFlashes, false, true
    )) break;

    if (!debugDelay(2000)) break;

    // PHASE 6: active braking events
    // Both LEDs, one flash per event.

    if (!flashNumber(
        activeBrakeEvents, true, true
    )) break;

    // Longer pause before restarting report.

    if (!debugDelay(5000)) break;
  }

  digitalWrite(TOP_LED, LOW);
  digitalWrite(BOTTOM_LED, LOW);

  while (digitalRead(BUTTON) == LOW) {
    delay(10);
  }

  delay(30);
}

void imuError() {

  stopMotors();

  while (true) {

    digitalWrite(TOP_LED, HIGH);
    digitalWrite(BOTTOM_LED, LOW);
    delay(200);

    digitalWrite(TOP_LED, LOW);
    digitalWrite(BOTTOM_LED, HIGH);
    delay(200);
  }
}

// ================= SETUP =================

void setup() {

  const uint32_t outputs[] = {
    RIGHT_FWD, RIGHT_REV,
    LEFT_FWD, LEFT_REV,
    TOP_LED, BOTTOM_LED
  };

  for (uint32_t pin : outputs) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }

  pinMode(RIGHT_ENC_A, INPUT_PULLUP);
  pinMode(RIGHT_ENC_B, INPUT_PULLUP);
  pinMode(LEFT_ENC_A, INPUT_PULLUP);
  pinMode(LEFT_ENC_B, INPUT_PULLUP);

  pinMode(BUTTON, INPUT_PULLUP);

  analogWriteResolution(8);

  stopMotors();

  digitalWrite(IMU_CS, HIGH);
  pinMode(IMU_CS, OUTPUT);

  imuSPI.begin();

  delay(200);

  if (!initializeIMU()) {
    imuError();
  }

  resetEncoders();

  digitalWrite(TOP_LED, HIGH);
}

// ================= MAIN LOOP =================

void loop() {

  while (digitalRead(BUTTON) == LOW) {
    delay(10);
  }

  while (digitalRead(BUTTON) == HIGH) {
    delay(10);
  }

  delay(30);

  if (digitalRead(BUTTON) != LOW) {
    return;
  }

  while (digitalRead(BUTTON) == LOW) {
    delay(10);
  }

  delay(500);

  calibrateGyro();

  if (!debugDelay(1000)) {
    return;
  }

  bool passed = turnRight(TURN_ANGLE);

  stopMotors();

  if (passed) {

    reportResults();

  } else {

    digitalWrite(TOP_LED, LOW);
    digitalWrite(BOTTOM_LED, HIGH);
  }
}