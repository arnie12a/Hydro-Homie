
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "HX711.h"
#include <math.h>

// ==========================================
// 1. HARDWARE CONFIGURATION
// ==========================================

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8

#define HX_DOUT 2
#define HX_CLK 3

#define MPU_ADDR 0x68

Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);
HX711 scale;

// ==========================================
// 2. LOAD CELL CALIBRATION
// ==========================================

const long EMPTY_READING = 26000;
const long FULL_READING = 156000;

const float MAX_VOLUME_ML = 900.0;

const float RAW_PER_ML =
    (FULL_READING - EMPTY_READING) / MAX_VOLUME_ML;

// ==========================================
// 3. DETECTION THRESHOLDS
// ==========================================

// Motion detection
const float ACCEL_THRESHOLD = 0.15;
const float GYRO_THRESHOLD = 20.0;

// Maximum upright tilt angle
const float MAX_TILT_DEGREES = 15.0;

// Time required for stable readings
const unsigned long SETTLING_TIME_MS = 3000;

// Maximum variation during settling
const float WEIGHT_STABILITY_ML = 15.0;

// Allowance for readings below empty weight
const float SUPPORT_TOLERANCE_ML = 30.0;

// Sensor sampling intervals
const unsigned long IMU_INTERVAL_MS = 50;
const unsigned long PRINT_INTERVAL_MS = 500;
const unsigned long SENSOR_TIMEOUT_MS = 1000;

// ==========================================
// 4. BOTTLE STATE MACHINE
// ==========================================

enum BottleState {
  STABLE,
  MOVING,
  SETTLING
};

BottleState bottleState = SETTLING;

unsigned long settlingStart = 0;

float stableVolume = 0.0;
bool hasStableVolume = false;

float settlingMin = 0.0;
float settlingMax = 0.0;
float settlingSum = 0.0;

int settlingCount = 0;

// ==========================================
// 5. SENSOR VARIABLES
// ==========================================

bool hxConnected = false;
bool imuConnected = false;

bool imuValid = false;
bool weightValid = false;

long rawReading = 0;

float currentVolume = 0.0;
float accelerationMagnitude = 0.0;
float angularSpeed = 0.0;
float tiltAngle = 0.0;

bool moving = true;
bool upright = false;
bool supported = false;

// Reference acceleration when upright
float uprightX = 0.0;
float uprightY = 0.0;
float uprightZ = 1.0;

// Timing
unsigned long lastIMU = 0;
unsigned long lastWeight = 0;
unsigned long lastValidIMU = 0;
unsigned long lastPrint = 0;

// ==========================================
// 6. LCD AVATAR
// ==========================================

#define DARK_BLUE 0x10A3
#define CYAN_BLUE 0x2DDF
#define FACE_COLOR 0x0841

void drawCenteredText(
    String text,
    int y,
    uint16_t color,
    int size
) {
  tft.setTextSize(size);
  tft.setTextColor(color);

  int16_t x1, y1;
  uint16_t w, h;

  tft.getTextBounds(
      text, 0, y, &x1, &y1, &w, &h
  );

  tft.setCursor((240 - w) / 2, y);
  tft.print(text);
}

void drawNeutralAvatar() {

  tft.fillScreen(DARK_BLUE);

  drawCenteredText(
      "HYDRATION HOMIE",
      20,
      ST77XX_WHITE,
      2
  );

  // Water droplet
  tft.fillTriangle(
      120, 65,
      65, 150,
      175, 150,
      CYAN_BLUE
  );

  tft.fillCircle(
      120, 150, 55, CYAN_BLUE
  );

  // Eyes
  tft.fillCircle(99, 150, 6, FACE_COLOR);
  tft.fillCircle(141, 150, 6, FACE_COLOR);

  // Neutral mouth
  tft.drawFastHLine(
      105, 184, 30, FACE_COLOR
  );

  drawCenteredText(
      "NEUTRAL",
      225,
      ST77XX_YELLOW,
      2
  );

  drawCenteredText(
      "Keep drinking!",
      255,
      ST77XX_WHITE,
      1
  );
}

// ==========================================
// 7. LOAD CELL FUNCTIONS
// ==========================================

// Unclamped conversion for stability testing
float rawToVolume(long raw) {

  return (raw - EMPTY_READING) / RAW_PER_ML;
}

// Clamp only the final accepted volume
float clampVolume(float volume) {

  if (volume < 0.0) {
    return 0.0;
  }

  if (volume > MAX_VOLUME_ML) {
    return MAX_VOLUME_ML;
  }

  return volume;
}

// Read one sample without waiting for
// multiple HX711 measurements
bool updateWeight() {

  if (!hxConnected || !scale.is_ready()) {
    return false;
  }

  rawReading = scale.read();

  currentVolume = rawToVolume(rawReading);

  // A reading significantly below the empty
  // bottle reference suggests missing support.
  supported =
      currentVolume >= -SUPPORT_TOLERANCE_ML;

  lastWeight = millis();
  weightValid = true;

  return true;
}

// ==========================================
// 8. GYROSCOPE I2C FUNCTIONS
// ==========================================

bool writeRegister(
    uint8_t reg,
    uint8_t value
) {
  Wire.beginTransmission(MPU_ADDR);

  Wire.write(reg);
  Wire.write(value);

  return Wire.endTransmission() == 0;
}

bool readBytes(
    uint8_t reg,
    uint8_t *buffer,
    int length
) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(
      MPU_ADDR,
      (uint8_t)length
  ) != length) {
    return false;
  }

  for (int i = 0; i < length; i++) {
    buffer[i] = Wire.read();
  }

  return true;
}

int16_t toInt16(
    uint8_t high,
    uint8_t low
) {
  return (int16_t)(
      ((uint16_t)high << 8) | low
  );
}

// ==========================================
// 9. READ IMU DATA
// ==========================================

bool readIMU(
    float &ax,
    float &ay,
    float &az,
    float &gx,
    float &gy,
    float &gz
) {
  uint8_t data[14];

  if (!readBytes(0x3B, data, 14)) {
    return false;
  }

  ax = toInt16(data[0], data[1]) / 16384.0;
  ay = toInt16(data[2], data[3]) / 16384.0;
  az = toInt16(data[4], data[5]) / 16384.0;

  gx = toInt16(data[8], data[9]) / 131.0;
  gy = toInt16(data[10], data[11]) / 131.0;
  gz = toInt16(data[12], data[13]) / 131.0;

  return true;
}

// ==========================================
// 10. CALIBRATE UPRIGHT ORIENTATION
// ==========================================

bool calibrateUpright() {

  Serial.println(
      "[IMU] Place bottle upright on a flat surface."
  );

  Serial.println(
      "[IMU] Calibrating orientation in 5 seconds..."
  );

  delay(5000);

  float sumX = 0.0;
  float sumY = 0.0;
  float sumZ = 0.0;

  int samples = 0;

  for (int i = 0; i < 50; i++) {

    float ax, ay, az;
    float gx, gy, gz;

    if (readIMU(ax, ay, az, gx, gy, gz)) {

      sumX += ax;
      sumY += ay;
      sumZ += az;

      samples++;
    }

    delay(20);
  }

  if (samples < 25) {
    return false;
  }

  uprightX = sumX / samples;
  uprightY = sumY / samples;
  uprightZ = sumZ / samples;

  float magnitude = sqrtf(
      uprightX * uprightX +
      uprightY * uprightY +
      uprightZ * uprightZ
  );

  if (magnitude < 0.8 || magnitude > 1.2) {
    return false;
  }

  // Normalize the reference vector
  uprightX /= magnitude;
  uprightY /= magnitude;
  uprightZ /= magnitude;

  Serial.println(
      "[IMU] Upright orientation calibrated."
  );

  return true;
}

// ==========================================
// 11. UPDATE MOTION AND ORIENTATION
// ==========================================

void updateIMU() {

  float ax, ay, az;
  float gx, gy, gz;

  if (!readIMU(ax, ay, az, gx, gy, gz)) {

    imuValid = false;
    moving = true;
    upright = false;

    return;
  }

  accelerationMagnitude = sqrtf(
      ax * ax +
      ay * ay +
      az * az
  );

  angularSpeed = sqrtf(
      gx * gx +
      gy * gy +
      gz * gz
  );

  // Detect motion
  moving =
      fabsf(accelerationMagnitude - 1.0)
          > ACCEL_THRESHOLD ||
      angularSpeed > GYRO_THRESHOLD;

  // Calculate tilt relative to the
  // calibrated upright orientation
  if (accelerationMagnitude > 0.1) {

    float dotProduct =
        (ax * uprightX +
         ay * uprightY +
         az * uprightZ)
        / accelerationMagnitude;

    dotProduct = constrain(
        dotProduct, -1.0f, 1.0f
    );

    tiltAngle =
        acosf(dotProduct) * 180.0 / PI;

    upright = tiltAngle <= MAX_TILT_DEGREES;

  } else {

    upright = false;
  }

  lastValidIMU = millis();
  imuValid = true;
}

// ==========================================
// 12. STATE MACHINE HELPERS
// ==========================================

const char* stateName() {

  switch (bottleState) {

    case STABLE:
      return "STABLE";

    case MOVING:
      return "MOVING";

    case SETTLING:
      return "SETTLING";
  }

  return "UNKNOWN";
}

void changeState(BottleState newState) {

  if (bottleState != newState) {

    bottleState = newState;

    Serial.print("[STATE] ");
    Serial.println(stateName());
  }
}

void resetSettling() {

  settlingCount = 0;
  settlingSum = 0.0;
  settlingStart = 0;
}

void startSettling(float volume) {

  settlingStart = millis();

  settlingMin = volume;
  settlingMax = volume;
  settlingSum = volume;

  settlingCount = 1;
}

// ==========================================
// 13. BOTTLE STATE MACHINE
// ==========================================

void updateBottleState(bool newWeight) {

  unsigned long now = millis();

  bool sensorsFresh =
      imuValid &&
      weightValid &&
      now - lastValidIMU < SENSOR_TIMEOUT_MS &&
      now - lastWeight < SENSOR_TIMEOUT_MS;

  bool measurementAllowed =
      sensorsFresh &&
      !moving &&
      upright &&
      supported;

  // ----------------------------------------
  // Bottle is moving, tilted, unsupported,
  // or sensor readings are unavailable.
  // ----------------------------------------

  if (!measurementAllowed) {

    changeState(MOVING);

    resetSettling();

    return;
  }

  // ----------------------------------------
  // Bottle has stopped moving
  // ----------------------------------------

  if (bottleState == MOVING) {

    changeState(SETTLING);

    resetSettling();
  }

  // Only process fresh load cell samples
  if (!newWeight) {
    return;
  }

  // ----------------------------------------
  // Already stable
  // ----------------------------------------

  if (bottleState == STABLE) {

    // A meaningful weight change requires
    // a new settling period.
    if (fabsf(currentVolume - stableVolume)
        > WEIGHT_STABILITY_ML) {

      changeState(SETTLING);

      startSettling(currentVolume);
    }

    return;
  }

  // ----------------------------------------
  // Wait for stable weight
  // ----------------------------------------

  if (bottleState == SETTLING) {

    if (settlingCount == 0) {

      startSettling(currentVolume);

      return;
    }

    settlingMin = min(
        settlingMin, currentVolume
    );

    settlingMax = max(
        settlingMax, currentVolume
    );

    float variation =
        settlingMax - settlingMin;

    // Restart the timer if weight changes
    // too much during the settling period.
    if (variation > WEIGHT_STABILITY_ML) {

      startSettling(currentVolume);

      return;
    }

    settlingSum += currentVolume;
    settlingCount++;

    // Accept only after three seconds
    // and enough fresh samples.
    if (
        now - settlingStart >= SETTLING_TIME_MS &&
        settlingCount >= 10
    ) {

      float averageVolume =
          settlingSum / settlingCount;

      stableVolume = clampVolume(averageVolume);

      hasStableVolume = true;

      changeState(STABLE);

      Serial.print("[STABLE VOLUME] ");
      Serial.print(stableVolume, 1);
      Serial.println(" mL");

      resetSettling();
    }
  }
}

// ==========================================
// 14. SERIAL MONITOR OUTPUT
// ==========================================

void printStatus() {

  Serial.println("------------------------------");

  Serial.print("State: ");
  Serial.println(stateName());

  Serial.print("Raw reading: ");
  Serial.println(rawReading);

  Serial.print("Estimated volume (unverified): ");
  Serial.print(currentVolume, 1);
  Serial.println(" mL");

  Serial.print("Acceleration: ");
  Serial.print(accelerationMagnitude, 2);
  Serial.println(" g");

  Serial.print("Angular speed: ");
  Serial.print(angularSpeed, 2);
  Serial.println(" deg/s");

  Serial.print("Tilt angle: ");
  Serial.print(tiltAngle, 1);
  Serial.println(" degrees");

  Serial.print("Motion: ");
  Serial.println(moving ? "YES" : "NO");

  Serial.print("Upright: ");
  Serial.println(upright ? "YES" : "NO");

  Serial.print("Support check: ");
  Serial.println(supported ? "PASS" : "FAIL");

  Serial.print("Last accepted volume: ");

  if (hasStableVolume) {

    Serial.print(stableVolume, 1);
    Serial.println(" mL");

  } else {

    Serial.println("Not established");
  }

  if (bottleState == SETTLING) {

    Serial.print("Settling samples: ");
    Serial.println(settlingCount);

    if (settlingCount > 0) {

      Serial.print("Weight variation: ");
      Serial.print(
          settlingMax - settlingMin, 1
      );
      Serial.println(" mL");
    }
  }
}

// ==========================================
// 15. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println(
      "=== HYDRATION HOMIE: PHASE 3 ==="
  );

  // LCD initialization
  tft.init(240, 280);
  tft.setRotation(0);

  drawNeutralAvatar();

  Serial.println("[LCD] Initialized.");

  // Load cell initialization
  scale.begin(HX_DOUT, HX_CLK);

  hxConnected =
      scale.wait_ready_timeout(3000);

  if (hxConnected) {

    Serial.println("[HX711] Connected.");

    Serial.println(
        "[HX711] Using hardcoded calibration."
    );

  } else {

    Serial.println("[HX711] ERROR.");
  }

  // IMPORTANT:
  // No scale.tare() because we are using
  // fixed raw calibration references.

  // IMU initialization
  Wire.begin();
  Wire.setClock(100000);

  imuConnected = writeRegister(0x6B, 0x00);

  delay(100);

  imuConnected =
      writeRegister(0x1C, 0x00) &&
      imuConnected;

  imuConnected =
      writeRegister(0x1B, 0x00) &&
      imuConnected;

  if (imuConnected) {

    Serial.println("[IMU] Connected.");

    imuConnected = calibrateUpright();

  } else {

    Serial.println("[IMU] ERROR.");
  }

  if (!hxConnected || !imuConnected) {

    Serial.println(
        "[ERROR] Check sensors and restart."
    );

    while (true) {
      delay(1000);
    }
  }

  resetSettling();

  Serial.println("=== SYSTEM READY ===");
}

// ==========================================
// 16. MAIN LOOP
// ==========================================

void loop() {

  unsigned long now = millis();

  // Sample IMU every 50 milliseconds
  if (now - lastIMU >= IMU_INTERVAL_MS) {

    lastIMU = now;

    updateIMU();
  }

  // Read HX711 whenever a sample is ready
  bool newWeight = updateWeight();

  // Update the bottle state continuously
  updateBottleState(newWeight);

  // Print diagnostics every 500 milliseconds
  if (now - lastPrint >= PRINT_INTERVAL_MS) {

    lastPrint = now;

    printStatus();
  }
}
