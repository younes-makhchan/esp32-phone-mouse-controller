#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>

// --- TUNING PARAMETERS ---
float BASE_SENSITIVITY = 60.0;
float CURVE_EXPONENT   = 1.5;
float ACCEL_DEADZONE   = 0.20;
float FRICTION         = 1.05;
float STILL_THRESHOLD  = 0.15;
#define STILL_FRAMES   5

#define LEFT_BTN  25
#define RIGHT_BTN 26
#define ADS_BTN   27

Adafruit_MPU6050 mpu;
BleMouse bleMouse;

float accelX_offset, accelY_offset;
float velX = 0, velY = 0;
float remainderX = 0, remainderY = 0;
bool lastLeft = HIGH, lastRight = HIGH;
int stillCount = 0;

void calibrate() {
  float sx = 0, sy = 0;
  for (int i = 0; i < 400; i++) {
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    sx += a.acceleration.x;
    sy += a.acceleration.y;
    delay(2);
  }
  accelX_offset = sx / 400;
  accelY_offset = sy / 400;
}

void setup() {
  Wire.begin(21, 22);
  Serial.begin(115200);
  pinMode(LEFT_BTN, INPUT_PULLUP);
  pinMode(RIGHT_BTN, INPUT_PULLUP);
  pinMode(ADS_BTN, INPUT_PULLUP);

  if (!mpu.begin()) while (1);
  mpu.setFilterBandwidth(MPU6050_BAND_94_HZ);
  calibrate();
  bleMouse.begin();
}

void loop() {
  if (!bleMouse.isConnected()) {
    Serial.println("Waiting for Bluetooth connection...");
    delay(1000);
    return;
  }

  static bool firstConnect = true;
  if (firstConnect) {
    Serial.println("BLE Mouse connected!");
    firstConnect = false;
  }

  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  float ax = a.acceleration.x - accelX_offset;
  float ay = a.acceleration.y - accelY_offset;

  if (abs(ax) < ACCEL_DEADZONE) ax = 0;
  if (abs(ay) < ACCEL_DEADZONE) ay = 0;

  float magnitude = sqrt(ax * ax + ay * ay);

  if (magnitude < STILL_THRESHOLD) {
    stillCount++;

    // Hard kill small velocity bleed immediately
    if (abs(velX) < 0.5) velX = 0;
    if (abs(velY) < 0.5) velY = 0;

    if (stillCount >= STILL_FRAMES) {
      velX = 0; velY = 0;
      remainderX = 0; remainderY = 0;
      stillCount = STILL_FRAMES;
    }
  } else {
    stillCount = 0;
    float sensMultiplier = BASE_SENSITIVITY + pow(magnitude, CURVE_EXPONENT) * 5.0;
    if (digitalRead(ADS_BTN) == LOW) sensMultiplier *= 0.4;

    float newVelX = ax * sensMultiplier * 0.01;
    float newVelY = -ay * sensMultiplier * 0.01;

    // If opposing direction detected, use it to bleed velocity faster (kill bounce-back)
    if (velX == 0 || (newVelX * velX > 0)) velX += newVelX;
    else velX *= 0.5;

    if (velY == 0 || (newVelY * velY > 0)) velY += newVelY;
    else velY *= 0.5;
  }

  // Apply friction every frame
  velX *= FRICTION;
  velY *= FRICTION;

  remainderX += velX;
  remainderY += velY;
  int moveX = (int)remainderX;
  int moveY = (int)remainderY;
  remainderX -= moveX;
  remainderY -= moveY;

  // Buttons
  if (digitalRead(LEFT_BTN) == LOW && lastLeft == HIGH) bleMouse.press(MOUSE_LEFT);
  else if (digitalRead(LEFT_BTN) == HIGH && lastLeft == LOW) bleMouse.release(MOUSE_LEFT);

  if (digitalRead(RIGHT_BTN) == LOW && lastRight == HIGH) bleMouse.press(MOUSE_RIGHT);
  else if (digitalRead(RIGHT_BTN) == HIGH && lastRight == LOW) bleMouse.release(MOUSE_RIGHT);

  lastLeft = digitalRead(LEFT_BTN);
  lastRight = digitalRead(RIGHT_BTN);

  if (moveX != 0 || moveY != 0) {
    bleMouse.move(moveX, moveY);
    Serial.print("MoveX: "); Serial.print(moveX);
    Serial.print("\tMoveY: "); Serial.println(moveY);
  }

  delay(8);
}