#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>

// --- TUNING PARAMETERS ---
float BASE_SENSITIVITY = 4.0;   // How fast the mouse moves at slow speeds
float MAX_SENSITIVITY  = 35.0;  // Speed cap for "flick" movements
float CURVE_EXPONENT   = 1.8;   // 1.0 = linear, 2.0 = aggressive curve (try 1.5 - 2.0)
float GYRO_DEADZONE    = 0.04;  // Blocks natural hand tremors

#define LEFT_BTN  25
#define RIGHT_BTN 26
#define ADS_BTN   27  // Hold this to cut sensitivity by 50% for sniping

Adafruit_MPU6050 mpu;
BleMouse bleMouse;

float gyroX_offset, gyroY_offset, gyroZ_offset;
float remainderX = 0, remainderY = 0;
bool lastLeft = HIGH, lastRight = HIGH;

void calibrate() {
  float sx = 0, sy = 0, sz = 0;
  for(int i=0; i<400; i++) {
    sensors_event_t a, g, t;
    mpu.getEvent(&a, &g, &t);
    sx += g.gyro.x; sy += g.gyro.y; sz += g.gyro.z;
    delay(2);
  }
  gyroX_offset = sx/400; gyroY_offset = sy/400; gyroZ_offset = sz/400;
}

void setup() {
  Wire.begin(21, 22);
  Serial.begin(115200); // Start Serial Monitor
  pinMode(LEFT_BTN, INPUT_PULLUP);
  pinMode(RIGHT_BTN, INPUT_PULLUP);
  pinMode(ADS_BTN, INPUT_PULLUP);
  
  if (!mpu.begin()) while(1);

  // HIGH BANDWIDTH = LOW LATENCY. 94Hz or 184Hz is best for shooters.
  mpu.setFilterBandwidth(MPU6050_BAND_94_HZ);
  calibrate();
  bleMouse.begin();
}

void loop() {
   if (!bleMouse.isConnected()) {
    Serial.println("Waiting for Bluetooth connection...");
    delay(1000); // avoid spamming the serial monitor
    return;
  }

  static bool firstConnect = true;
  if (firstConnect) {
    Serial.println("BLE Mouse connected!");
    firstConnect = false;
  }

  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);

  // 1. Get raw cleaned data
  float rx = g.gyro.x - gyroX_offset;
  float rz = g.gyro.z - gyroZ_offset;

  // 2. Deadzone to kill "shimmer"
  if (abs(rx) < GYRO_DEADZONE) rx = 0;
  if (abs(rz) < GYRO_DEADZONE) rz = 0;

  // 3. Calculate Velocity & Exponential Sensitivity
  float magnitude = sqrt(rx*rx + rz*rz);
  float sensMultiplier = BASE_SENSITIVITY;

  if (magnitude > 0) {
    // Math: NewSens = Base + (Velocity^Exponent)
    sensMultiplier = BASE_SENSITIVITY + pow(magnitude, CURVE_EXPONENT) * 5.0;
  }

  // 4. ADS (Precision) Modifier
  if (digitalRead(ADS_BTN) == LOW) {
    sensMultiplier *= 0.4; // 60% reduction in speed for sniping
  }

  // 5. Final Calculation
  float targetX = -rx * sensMultiplier; // Adjusted for Vertical Mode
  float targetY = rz * sensMultiplier;

  // 6. SUB-PIXEL ACCUMULATOR (The Secret Sauce)
  // This keeps the movement butter-smooth even at low speeds
  remainderX += targetX;
  remainderY += targetY;

  int moveX = (int)remainderX;
  int moveY = (int)remainderY;

  remainderX -= moveX;
  remainderY -= moveY;

  // 7. Buttons
  if (digitalRead(LEFT_BTN) == LOW && lastLeft == HIGH) bleMouse.press(MOUSE_LEFT);
  else if (digitalRead(LEFT_BTN) == HIGH && lastLeft == LOW) bleMouse.release(MOUSE_LEFT);
  
  if (digitalRead(RIGHT_BTN) == LOW && lastRight == HIGH) bleMouse.press(MOUSE_RIGHT);
  else if (digitalRead(RIGHT_BTN) == HIGH && lastRight == LOW) bleMouse.release(MOUSE_RIGHT);

  lastLeft = digitalRead(LEFT_BTN);
  lastRight = digitalRead(RIGHT_BTN);

  if (moveX != 0 || moveY != 0) {
    bleMouse.move(moveX, moveY);
  }

  delay(8); // ~125Hz polling rate matches standard office mice
}