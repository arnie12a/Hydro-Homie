
#pragma once

#include <Arduino.h>

// ==========================================
// APPLICATION MODE
// ==========================================

// true: simulated water volume through Serial
// false: physical load cell measurements
constexpr bool SIMULATION_MODE = true;

// ==========================================
// HARDWARE CONFIGURATION
// ==========================================

// LCD
constexpr int TFT_CS = 10;
constexpr int TFT_DC = 9;
constexpr int TFT_RST = 8;

// HX711
constexpr int HX_DOUT = 2;
constexpr int HX_CLK = 3;

// GY-6500
constexpr uint8_t MPU_ADDR = 0x68;

// ==========================================
// LOAD CELL CALIBRATION
// ==========================================

// Replace after physical calibration
constexpr long EMPTY_READING = 26000;
constexpr long FULL_READING = 156000;

constexpr float MAX_VOLUME_ML = 900.0f;

constexpr float RAW_PER_ML =
    (FULL_READING - EMPTY_READING) / MAX_VOLUME_ML;

static_assert(
    FULL_READING != EMPTY_READING,
    "Invalid calibration references"
);

// ==========================================
// HYDRATION SETTINGS
// ==========================================

constexpr float DEFAULT_GOAL_ML = 2000.0f;

constexpr float EVENT_THRESHOLD_ML = 20.0f;

constexpr int HISTORY_DAYS = 7;

// ==========================================
// MOTION DETECTION
// ==========================================

constexpr float ACCEL_THRESHOLD = 0.15f;
constexpr float GYRO_THRESHOLD = 20.0f;

constexpr float MAX_UPRIGHT_TILT = 15.0f;

// Drinking animation
constexpr float DRINK_TILT_START = 35.0f;
constexpr float DRINK_TILT_END = 20.0f;

constexpr unsigned long DRINK_START_MS = 300;
constexpr unsigned long DRINK_END_MS = 500;

// ==========================================
// WEIGHT STABILIZATION
// ==========================================

constexpr float WEIGHT_STABILITY_ML = 15.0f;
constexpr float SUPPORT_TOLERANCE_ML = 30.0f;

constexpr unsigned long SETTLING_TIME_MS = 3000;

constexpr unsigned long IMU_INTERVAL_MS = 50;
constexpr unsigned long SENSOR_TIMEOUT_MS = 1000;

// ==========================================
// DISPLAY SETTINGS
// ==========================================

constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 280;

constexpr unsigned long ANIMATION_INTERVAL_MS = 80;

// ==========================================
// AUTOMATIC SCREEN NAVIGATION
// ==========================================

constexpr bool AUTO_SCREEN_CYCLE = true;

// Avatar displayed for 20 seconds
constexpr unsigned long HOME_SCREEN_DURATION_MS = 8000;

// History displayed for 5 seconds
constexpr unsigned long HISTORY_SCREEN_DURATION_MS = 3000;

// ==========================================
// SIMULATION SETTINGS
// ==========================================

constexpr unsigned long SIMULATED_DRINK_DURATION_MS = 3000;
