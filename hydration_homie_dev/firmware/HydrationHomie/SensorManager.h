
#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <HX711.h>
#include <math.h>

#include "Config.h"

// ==========================================
// BOTTLE STATES
// ==========================================

enum BottleState {

  STABLE,
  MOVING,
  SETTLING
};

class SensorManager {

private:

  HX711 scale;

  bool imuConnected = false;
  bool hxConnected = false;

  bool imuValid = false;
  bool weightValid = false;

  // Upright orientation reference
  float uprightX = 0;
  float uprightY = 0;
  float uprightZ = 1;

  // Motion readings
  float accelerationMagnitude = 0;
  float angularSpeed = 0;
  float tiltAngle = 0;

  bool moving = true;
  bool upright = false;
  bool supported = false;

  // Drinking animation detection
  bool drinking = false;

  bool tiltCandidate = false;
  bool uprightCandidate = false;

  unsigned long tiltStart = 0;
  unsigned long uprightStart = 0;

  // Sensor timing
  unsigned long lastIMU = 0;
  unsigned long lastValidIMU = 0;
  unsigned long lastWeight = 0;

  // Bottle state
  BottleState bottleState = SETTLING;

  // Weight readings
  long rawReading = 0;

  float currentVolume = 0;
  float acceptedVolume = 0;
  float acceptedUnclampedVolume = 0;

  bool newStableVolume = false;

  // Settling statistics
  unsigned long settlingStart = 0;

  float settlingMin = 0;
  float settlingMax = 0;
  float settlingSum = 0;

  int settlingCount = 0;

  // ========================================
  // IMU COMMUNICATION
  // ========================================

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
      uint8_t* buffer,
      int length
  ) {

    Wire.beginTransmission(MPU_ADDR);

    Wire.write(reg);

    if (Wire.endTransmission(false) != 0) {

      return false;
    }

    if (
        Wire.requestFrom(
            MPU_ADDR,
            (uint8_t)length
        ) != length
    ) {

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

  // ========================================
  // READ ACCELEROMETER AND GYROSCOPE
  // ========================================

  bool readIMU(
      float& ax,
      float& ay,
      float& az,
      float& gx,
      float& gy,
      float& gz
  ) {

    uint8_t data[14];

    if (!readBytes(0x3B, data, 14)) {

      return false;
    }

    ax = toInt16(data[0], data[1]) / 16384.0f;
    ay = toInt16(data[2], data[3]) / 16384.0f;
    az = toInt16(data[4], data[5]) / 16384.0f;

    gx = toInt16(data[8], data[9]) / 131.0f;
    gy = toInt16(data[10], data[11]) / 131.0f;
    gz = toInt16(data[12], data[13]) / 131.0f;

    return true;
  }

  // ========================================
  // CALIBRATE UPRIGHT ORIENTATION
  // ========================================

  bool calibrateUpright() {

    Serial.println(
        "[IMU] Keep bottle upright."
    );

    delay(5000);

    float sx = 0;
    float sy = 0;
    float sz = 0;

    int count = 0;

    for (int i = 0; i < 50; i++) {

      float ax, ay, az;
      float gx, gy, gz;

      if (readIMU(ax, ay, az, gx, gy, gz)) {

        float magnitude = sqrtf(
            ax * ax +
            ay * ay +
            az * az
        );

        float rotation = sqrtf(
            gx * gx +
            gy * gy +
            gz * gz
        );

        if (
            fabsf(magnitude - 1.0f) < 0.15f &&
            rotation < 10.0f
        ) {

          sx += ax;
          sy += ay;
          sz += az;

          count++;
        }
      }

      delay(20);
    }

    if (count < 40) {

      return false;
    }

    uprightX = sx / count;
    uprightY = sy / count;
    uprightZ = sz / count;

    float magnitude = sqrtf(
        uprightX * uprightX +
        uprightY * uprightY +
        uprightZ * uprightZ
    );

    if (
        magnitude < 0.8f ||
        magnitude > 1.2f
    ) {

      return false;
    }

    uprightX /= magnitude;
    uprightY /= magnitude;
    uprightZ /= magnitude;

    Serial.println(
        "[IMU] Orientation calibrated."
    );

    return true;
  }

  // ========================================
  // UPDATE MOTION READINGS
  // ========================================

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

    moving =
        fabsf(
            accelerationMagnitude - 1.0f
        ) > ACCEL_THRESHOLD ||

        angularSpeed > GYRO_THRESHOLD;

    // Calculate tilt relative to upright
    if (accelerationMagnitude > 0.1f) {

      float dot =
          (
              ax * uprightX +
              ay * uprightY +
              az * uprightZ
          ) / accelerationMagnitude;

      dot = constrain(
          dot,
          -1.0f,
          1.0f
      );

      tiltAngle =
          acosf(dot) * 180.0f / PI;

      upright =
          tiltAngle <= MAX_UPRIGHT_TILT;

    } else {

      upright = false;
    }

    lastValidIMU = millis();

    imuValid = true;
  }

  // ========================================
  // DRINKING ANIMATION DETECTION
  // ========================================

  void updateDrinkingState() {

    unsigned long now = millis();

    if (
        !imuValid ||
        now - lastValidIMU > SENSOR_TIMEOUT_MS
    ) {

      drinking = false;

      tiltCandidate = false;
      uprightCandidate = false;

      return;
    }

    bool reliableTilt =
        fabsf(
            accelerationMagnitude - 1.0f
        ) < 0.25f;

    // Start drinking animation
    if (!drinking) {

      if (
          reliableTilt &&
          tiltAngle >= DRINK_TILT_START
      ) {

        if (!tiltCandidate) {

          tiltCandidate = true;

          tiltStart = now;
        }

        if (
            now - tiltStart
            >= DRINK_START_MS
        ) {

          drinking = true;

          tiltCandidate = false;

          Serial.println(
              "[IMU] Drinking-like tilt."
          );
        }

      } else {

        tiltCandidate = false;
      }
    }

    // Stop drinking animation
    else {

      if (
          reliableTilt &&
          tiltAngle <= DRINK_TILT_END
      ) {

        if (!uprightCandidate) {

          uprightCandidate = true;

          uprightStart = now;
        }

        if (
            now - uprightStart
            >= DRINK_END_MS
        ) {

          drinking = false;

          uprightCandidate = false;

          Serial.println(
              "[IMU] Bottle upright."
          );
        }

      } else {

        uprightCandidate = false;
      }
    }
  }

  // ========================================
  // READ LOAD CELL
  // ========================================

  bool updateWeight() {

    if (
        !hxConnected ||
        !scale.is_ready()
    ) {

      return false;
    }

    rawReading = scale.read();

    currentVolume =
        (rawReading - EMPTY_READING)
        / RAW_PER_ML;

    // Reject measurements outside
    // plausible supported-bottle range
    supported =
        currentVolume >=
            -SUPPORT_TOLERANCE_ML &&

        currentVolume <=
            MAX_VOLUME_ML +
            SUPPORT_TOLERANCE_ML;

    lastWeight = millis();

    weightValid = true;

    return true;
  }

  // ========================================
  // SETTLING FUNCTIONS
  // ========================================

  void resetSettling() {

    settlingCount = 0;

    settlingSum = 0;
  }

  void startSettling(float volume) {

    settlingStart = millis();

    settlingMin = volume;
    settlingMax = volume;
    settlingSum = volume;

    settlingCount = 1;
  }

  // ========================================
  // BOTTLE STATE MACHINE
  // ========================================

  void updateBottleState(bool freshWeight) {

    unsigned long now = millis();

    bool valid =

        imuValid &&
        weightValid &&

        now - lastValidIMU
            < SENSOR_TIMEOUT_MS &&

        now - lastWeight
            < SENSOR_TIMEOUT_MS &&

        !moving &&
        upright &&
        supported &&
        !drinking;

    // Ignore moving or unsupported bottle
    if (!valid) {

      bottleState = MOVING;

      resetSettling();

      return;
    }

    // Bottle has stopped moving
    if (bottleState == MOVING) {

      bottleState = SETTLING;

      resetSettling();
    }

    if (!freshWeight) {
      return;
    }

    // Monitor previously stable volume
    if (bottleState == STABLE) {

      if (
          fabsf(
              currentVolume -
              acceptedUnclampedVolume
          ) > WEIGHT_STABILITY_ML
      ) {

        bottleState = SETTLING;

        startSettling(currentVolume);
      }

      return;
    }

    // Start collecting stable measurements
    if (settlingCount == 0) {

      startSettling(currentVolume);

      return;
    }

    settlingMin = min(
        settlingMin,
        currentVolume
    );

    settlingMax = max(
        settlingMax,
        currentVolume
    );

    // Restart timer if measurements fluctuate
    if (
        settlingMax - settlingMin
        > WEIGHT_STABILITY_ML
    ) {

      startSettling(currentVolume);

      return;
    }

    settlingSum += currentVolume;

    settlingCount++;

    // Accept stable water volume
    if (
        now - settlingStart
            >= SETTLING_TIME_MS &&

        settlingCount >= 10
    ) {

      acceptedUnclampedVolume =
          settlingSum / settlingCount;

      acceptedVolume = constrain(
          acceptedUnclampedVolume,
          0.0f,
          MAX_VOLUME_ML
      );

      newStableVolume = true;

      bottleState = STABLE;

      resetSettling();

      Serial.print("[STABLE] ");
      Serial.print(acceptedVolume, 1);
      Serial.println(" mL");
    }
  }

public:

  // ========================================
  // INITIALIZE SENSORS
  // ========================================

  bool begin() {

    Wire.begin();

    Wire.setClock(100000);

    imuConnected =
        writeRegister(0x6B, 0x00);

    delay(100);

    imuConnected =
        writeRegister(0x1C, 0x00) &&
        imuConnected;

    imuConnected =
        writeRegister(0x1B, 0x00) &&
        imuConnected;

    if (imuConnected) {

      imuConnected = calibrateUpright();
    }

    if (!imuConnected) {

      Serial.println(
          "[IMU] Initialization failed."
      );
    }

    // Only initialize load cell in real mode
    if (!SIMULATION_MODE) {

      scale.begin(
          HX_DOUT,
          HX_CLK
      );

      hxConnected =
          scale.wait_ready_timeout(3000);

      if (!hxConnected) {

        Serial.println(
            "[HX711] Not detected."
        );
      }

      // No automatic tare.
      // Fixed calibration references are used.
    }

    return imuConnected &&
        (SIMULATION_MODE || hxConnected);
  }

  // ========================================
  // UPDATE SENSORS
  // ========================================

  void update() {

    unsigned long now = millis();

    if (
        imuConnected &&
        now - lastIMU >= IMU_INTERVAL_MS
    ) {

      lastIMU = now;

      updateIMU();
    }

    updateDrinkingState();

    if (!SIMULATION_MODE) {

      bool freshWeight = updateWeight();

      updateBottleState(freshWeight);
    }
  }

  bool isDrinking() {

    return drinking;
  }

  bool isMoving() {

    return !imuValid ||
        moving ||
        !upright;
  }

  bool takeStableVolume(float& volume) {

    if (!newStableVolume) {

      return false;
    }

    volume = acceptedVolume;

    newStableVolume = false;

    return true;
  }

  // Request a fresh stable measurement
  void requestStableVolume() {

    bottleState = SETTLING;

    newStableVolume = false;

    resetSettling();
  }

  // ========================================
  // SENSOR DIAGNOSTICS
  // ========================================

  void printDiagnostics() {

    Serial.println();
    Serial.println("=== SENSOR STATUS ===");

    Serial.print("IMU valid: ");
    Serial.println(
        imuValid ? "YES" : "NO"
    );

    Serial.print("Tilt: ");
    Serial.println(tiltAngle, 1);

    Serial.print("Angular speed: ");
    Serial.println(angularSpeed, 1);

    Serial.print("Acceleration: ");
    Serial.println(accelerationMagnitude, 2);

    Serial.print("Drinking-like tilt: ");
    Serial.println(
        drinking ? "YES" : "NO"
    );

    if (!SIMULATION_MODE) {

      Serial.print("Raw weight: ");
      Serial.println(rawReading);

      Serial.print("Unverified volume: ");
      Serial.println(currentVolume, 1);

      Serial.print("Bottle state: ");

      if (bottleState == STABLE) {

        Serial.println("STABLE");
      }

      else if (bottleState == MOVING) {

        Serial.println("MOVING");
      }

      else {

        Serial.println("SETTLING");
      }
    }
  }
};
