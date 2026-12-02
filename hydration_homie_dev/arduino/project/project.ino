
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "HX711.h"
#include <math.h>

// ==========================================
// 1. HARDWARE CONFIGURATION
// ==========================================

// LCD pins
#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8

// HX711 load cell pins
#define HX_DOUT 2
#define HX_CLK 3

// GY-6500 I2C address
#define MPU_ADDR 0x68

Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);
HX711 scale;

// ==========================================
// 2. AVATAR COLORS AND STATES
// ==========================================

#define DARK_BLUE 0x10A3
#define LIGHT_BLUE 0x7D7C
#define CYAN_BLUE 0x2DDF
#define RED_COLOR 0xF800
#define YELLOW_COLOR 0xFFE0
#define GREEN_COLOR 0x07E0
#define FACE_COLOR 0x0841

enum HydrationState {
  PARCHED,
  NEUTRAL,
  WELL_HYDRATED
};

HydrationState currentState = NEUTRAL;

// ==========================================
// 3. SENSOR STATUS AND TIMING
// ==========================================

bool imuConnected = false;
bool hxConnected = false;

unsigned long lastSample = 0;
const unsigned long SAMPLE_INTERVAL_MS = 500;

// ==========================================
// 4. LCD DRAWING FUNCTIONS
// ==========================================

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

void drawWaterDrop(uint16_t color) {
  tft.fillTriangle(
    120, 65,
    65, 150,
    175, 150,
    color
  );

  tft.fillCircle(120, 150, 55, color);
}

void drawParchedFace() {
  drawWaterDrop(LIGHT_BLUE);

  tft.drawLine(88, 150, 105, 157, FACE_COLOR);
  tft.drawLine(135, 157, 152, 150, FACE_COLOR);

  tft.drawLine(103, 185, 112, 178, FACE_COLOR);
  tft.drawLine(112, 178, 128, 178, FACE_COLOR);
  tft.drawLine(128, 178, 137, 185, FACE_COLOR);
}

void drawNeutralFace() {
  drawWaterDrop(CYAN_BLUE);

  tft.fillCircle(99, 150, 6, FACE_COLOR);
  tft.fillCircle(141, 150, 6, FACE_COLOR);

  tft.drawFastHLine(105, 184, 30, FACE_COLOR);
}

void drawHappyFace() {
  drawWaterDrop(ST77XX_CYAN);

  tft.drawLine(88, 150, 99, 143, FACE_COLOR);
  tft.drawLine(99, 143, 110, 150, FACE_COLOR);

  tft.drawLine(130, 150, 141, 143, FACE_COLOR);
  tft.drawLine(141, 143, 152, 150, FACE_COLOR);

  tft.drawLine(96, 178, 107, 190, FACE_COLOR);
  tft.drawLine(107, 190, 133, 190, FACE_COLOR);
  tft.drawLine(133, 190, 144, 178, FACE_COLOR);
}

void drawScreen(HydrationState state) {
  tft.fillScreen(DARK_BLUE);

  drawCenteredText(
    "HYDRATION HOMIE",
    20,
    ST77XX_WHITE,
    2
  );

  switch (state) {
    case PARCHED:
      drawParchedFace();
      drawCenteredText("PARCHED", 225, RED_COLOR, 2);
      drawCenteredText("Need water!", 255, ST77XX_WHITE, 1);
      break;

    case NEUTRAL:
      drawNeutralFace();
      drawCenteredText("NEUTRAL", 225, YELLOW_COLOR, 2);
      drawCenteredText("Keep drinking!", 255, ST77XX_WHITE, 1);
      break;

    case WELL_HYDRATED:
      drawHappyFace();
      drawCenteredText("WELL HYDRATED", 225, GREEN_COLOR, 2);
      drawCenteredText("Great job!", 255, ST77XX_WHITE, 1);
      break;
  }
}

// ==========================================
// 5. GYROSCOPE I2C FUNCTIONS
// ==========================================

bool readRegister(uint8_t reg, uint8_t &value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

  if (Wire.endTransmission(false) != 0) {
    return false;
  }

  if (Wire.requestFrom(MPU_ADDR, (uint8_t)1) != 1) {
    return false;
  }

  value = Wire.read();
  return true;
}

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);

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
    MPU_ADDR, (uint8_t)length
  ) != length) {
    return false;
  }

  for (int i = 0; i < length; i++) {
    buffer[i] = Wire.read();
  }

  return true;
}

int16_t toInt16(uint8_t high, uint8_t low) {
  return (int16_t)(
    ((uint16_t)high << 8) | low
  );
}

// ==========================================
// 6. SETUP
// ==========================================

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println(
    "=== HYDRATION HOMIE: PHASE 1 ==="
  );

  // Initialize LCD
  tft.init(240, 280);
  tft.setRotation(0);

  drawScreen(currentState);

  Serial.println(
    "[LCD] Neutral avatar displayed"
  );

  // Initialize load cell
  scale.begin(HX_DOUT, HX_CLK);

  hxConnected = scale.wait_ready_timeout(2000);

  if (hxConnected) {
    Serial.println(
      "[HX711] Connected. Remove ALL weight from load cell."
    );

    delay(3000);

    if (scale.wait_ready_timeout(2000)) {
      scale.tare(10);

      Serial.println(
        "[HX711] Tare complete (RAW readings, not grams)"
      );
    } else {
      hxConnected = false;

      Serial.println(
        "[HX711] ERROR: timed out during tare"
      );
    }
  } else {
    Serial.println(
      "[HX711] ERROR: not detected"
    );
  }

  // Initialize gyroscope
  Wire.begin();
  Wire.setClock(100000);

  uint8_t whoami = 0;

  if (readRegister(0x75, whoami)) {
    Serial.print("[IMU] WHO_AM_I: 0x");
    Serial.println(whoami, HEX);

    imuConnected = writeRegister(0x6B, 0x00);

    delay(100);

    imuConnected =
      writeRegister(0x1C, 0x00) &&
      imuConnected;

    imuConnected =
      writeRegister(0x1B, 0x00) &&
      imuConnected;

    if (imuConnected) {
      Serial.println("[IMU] Initialized");
    } else {
      Serial.println(
        "[IMU] ERROR: initialization failed"
      );
    }
  } else {
    Serial.println(
      "[IMU] ERROR: not detected"
    );
  }

  Serial.println(
    "=== READY: move bottle and observe sensor values ==="
  );
}

// ==========================================
// 7. MAIN LOOP
// ==========================================

void loop() {
  if (millis() - lastSample < SAMPLE_INTERVAL_MS) {
    return;
  }

  lastSample = millis();

  // ----------------------------------------
  // Read load cell
  // ----------------------------------------

  if (hxConnected && scale.is_ready()) {
    long raw = scale.read_average(5);

    Serial.print(
      "[HX711] Raw (tare-relative): "
    );

    Serial.println(raw - scale.get_offset());
  } else {
    Serial.println("[HX711] No reading");
  }

  // ----------------------------------------
  // Read gyroscope and accelerometer
  // ----------------------------------------

  uint8_t data[14];

  if (
    imuConnected &&
    readBytes(0x3B, data, 14)
  ) {
    float ax =
      toInt16(data[0], data[1]) / 16384.0f;

    float ay =
      toInt16(data[2], data[3]) / 16384.0f;

    float az =
      toInt16(data[4], data[5]) / 16384.0f;

    float gx =
      toInt16(data[8], data[9]) / 131.0f;

    float gy =
      toInt16(data[10], data[11]) / 131.0f;

    float gz =
      toInt16(data[12], data[13]) / 131.0f;

    // Calculate total acceleration
    float magnitude = sqrtf(
      ax * ax +
      ay * ay +
      az * az
    );

    // Calculate total angular velocity
    float angularSpeed = sqrtf(
      gx * gx +
      gy * gy +
      gz * gz
    );

    // Basic movement detection
    bool moving =
      (fabsf(magnitude - 1.0f) > 0.15f ||
       angularSpeed > 20.0f);

    // Print sensor readings
    Serial.print("[IMU] Accel (g): ");

    Serial.print(ax, 2);
    Serial.print(", ");
    Serial.print(ay, 2);
    Serial.print(", ");
    Serial.print(az, 2);

    Serial.print(" | Gyro (deg/s): ");

    Serial.print(gx, 1);
    Serial.print(", ");
    Serial.print(gy, 1);
    Serial.print(", ");
    Serial.print(gz, 1);

    Serial.print(" | Magnitude: ");
    Serial.print(magnitude, 2);

    Serial.print(" | Motion: ");

    Serial.println(
      moving ? "MOVING" : "STILL"
    );

  } else {
    Serial.println("[IMU] No reading");
  }

  Serial.println("-------------------------");
}
