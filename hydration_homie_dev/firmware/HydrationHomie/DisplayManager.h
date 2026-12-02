
#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <math.h>

#include "Config.h"
#include "HydrationTracker.h"
#include "StorageManager.h"

// ==========================================
// DISPLAY SCREENS
// ==========================================

enum Screen {

  HOME_SCREEN,
  WEEKLY_SCREEN
};

class DisplayManager {

private:

  Adafruit_ST7789 tft;

  HydrationTracker& tracker;
  StorageManager& storage;

  Screen currentScreen = HOME_SCREEN;

  bool drinkingAnimation = false;

  unsigned long lastAnimationFrame = 0;
  unsigned long animationStart = 0;

  const uint16_t BG = 0x10A3;
  const uint16_t BLUE = 0x2DDF;
  const uint16_t LIGHT_BLUE = 0x7D7C;
  const uint16_t FACE = 0x0841;

  // Offscreen animation buffer
  GFXcanvas16 animationCanvas{240, 200};

  // ========================================
  // TEXT
  // ========================================

  void centeredText(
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

    tft.setCursor(
        (SCREEN_WIDTH - w) / 2,
        y
    );

    tft.print(text);
  }

  // ========================================
  // PAGE INDICATORS
  // ========================================

  void drawPageIndicators() {

    tft.fillCircle(
        114, 273, 3,
        currentScreen == HOME_SCREEN
            ? ST77XX_WHITE
            : 0x4208
    );

    tft.fillCircle(
        126, 273, 3,
        currentScreen == WEEKLY_SCREEN
            ? ST77XX_WHITE
            : 0x4208
    );
  }

  // ========================================
  // AVATAR DRAWING
  // ========================================

  void drawWaterDrop(uint16_t color) {

    tft.fillTriangle(
        120, 45,
        65, 125,
        175, 125,
        color
    );

    tft.fillCircle(
        120, 125, 55, color
    );
  }

  void drawEyes() {

    tft.fillCircle(99, 125, 6, FACE);
    tft.fillCircle(141, 125, 6, FACE);
  }

  void drawAvatar(HydrationState state) {

    if (state == PARCHED) {

      drawWaterDrop(LIGHT_BLUE);
      drawEyes();

      // Frown
      tft.drawLine(102, 159, 111, 150, FACE);
      tft.drawLine(111, 150, 129, 150, FACE);
      tft.drawLine(129, 150, 138, 159, FACE);
    }

    else if (state == NEUTRAL) {

      drawWaterDrop(BLUE);
      drawEyes();

      // Straight mouth
      tft.drawFastHLine(
          105, 155, 30, FACE
      );
    }

    else {

      drawWaterDrop(ST77XX_CYAN);
      drawEyes();

      // Smile
      tft.drawLine(102, 148, 111, 158, FACE);
      tft.drawLine(111, 158, 129, 158, FACE);
      tft.drawLine(129, 158, 138, 148, FACE);
    }
  }

  // ========================================
  // PROGRESS BAR
  // ========================================

  void drawProgressBar() {

    float progress = constrain(
        tracker.progress(),
        0.0f,
        100.0f
    );

    tft.drawRect(
        20, 235, 200, 12,
        ST77XX_WHITE
    );

    int width = 198 * progress / 100.0f;

    if (width > 0) {

      tft.fillRect(
          21, 236, width, 10,
          ST77XX_CYAN
      );
    }

    centeredText(
        String(tracker.progress(), 0) + "% of goal",
        254,
        ST77XX_WHITE,
        1
    );
  }

public:

  DisplayManager(
      HydrationTracker& hydrationTracker,
      StorageManager& database
  )
      : tft(TFT_CS, TFT_DC, TFT_RST),
        tracker(hydrationTracker),
        storage(database) {}

  // ========================================
  // INITIALIZE LCD
  // ========================================

  void begin() {

    tft.init(
        SCREEN_WIDTH,
        SCREEN_HEIGHT
    );

    tft.setRotation(0);

    tft.setTextWrap(false);

    if (!animationCanvas.getBuffer()) {

      Serial.println(
          "[LCD] Animation buffer unavailable."
      );
    }

    render();
  }

  // ========================================
  // HOME SCREEN
  // ========================================

  void drawHome() {

    tft.fillScreen(BG);

    centeredText(
        "HYDRATION HOMIE",
        15,
        ST77XX_WHITE,
        2
    );

    HydrationState state = tracker.state();

    drawAvatar(state);

    switch (state) {

      case PARCHED:

        centeredText(
            "PARCHED",
            190,
            ST77XX_RED,
            2
        );

        break;

      case NEUTRAL:

        centeredText(
            "NEUTRAL",
            190,
            ST77XX_YELLOW,
            2
        );

        break;

      case WELL_HYDRATED:

        centeredText(
            "WELL HYDRATED",
            190,
            ST77XX_GREEN,
            2
        );

        break;
    }

    String intake =
        String(tracker.consumed(), 0) +
        " / " +
        String(tracker.goal(), 0) +
        " mL";

    centeredText(
        intake,
        216,
        ST77XX_WHITE,
        1
    );

    drawProgressBar();

    drawPageIndicators();
  }

  // ========================================
  // WEEKLY HISTORY SCREEN
  // ========================================

  void drawWeeklyChart() {

    tft.fillScreen(BG);

    centeredText(
        "WEEKLY INTAKE",
        15,
        ST77XX_WHITE,
        2
    );

    centeredText(
        "Last 7 recorded days",
        39,
        ST77XX_WHITE,
        1
    );

    float maxVolume = tracker.goal();

    for (int i = 0; i < HISTORY_DAYS; i++) {

      maxVolume = max(
          maxVolume,
          storage.data.history[i].consumedML
      );
    }

    maxVolume =
        ceilf(maxVolume / 500.0f) * 500.0f;

    maxVolume = max(maxVolume, 500.0f);

    const int chartLeft = 35;
    const int chartBottom = 195;
    const int chartHeight = 125;

    // Draw horizontal grid
    for (int i = 0; i <= 2; i++) {

      float value =
          maxVolume * i / 2.0f;

      int y = chartBottom -
          chartHeight * value / maxVolume;

      tft.drawFastHLine(
          chartLeft,
          y,
          195,
          0x4208
      );

      tft.setTextSize(1);
      tft.setTextColor(ST77XX_WHITE);
      tft.setCursor(1, y - 4);

      tft.print(value / 1000.0f, 1);
      tft.print("L");
    }

    // Draw daily bars
    for (int i = 0; i < HISTORY_DAYS; i++) {

      DailyRecord& record =
          storage.data.history[i];

      int x = 40 + i * 27;

      int barHeight =
          chartHeight *
          record.consumedML / maxVolume;

      barHeight = constrain(
          barHeight,
          0,
          chartHeight
      );

      uint16_t color =
          i == HISTORY_DAYS - 1
              ? ST77XX_CYAN
              : BLUE;

      if (barHeight > 0) {

        tft.fillRect(
            x,
            chartBottom - barHeight,
            18,
            barHeight,
            color
        );
      }

      tft.setTextSize(1);
      tft.setTextColor(ST77XX_WHITE);
      tft.setCursor(x, 204);

      if (record.dayNumber == 0) {

        tft.print("--");
      }

      else if (i == HISTORY_DAYS - 1) {

        tft.print("Now");
      }

      else {

        tft.print("-");
        tft.print(HISTORY_DAYS - 1 - i);
      }
    }

    // Hydration goal line
    int goalY = chartBottom -
        chartHeight * tracker.goal() / maxVolume;

    for (int x = chartLeft; x < 230; x += 8) {

      tft.drawFastHLine(
          x, goalY, 4, ST77XX_GREEN
      );
    }

    centeredText(
        "Daily average",
        225,
        ST77XX_WHITE,
        1
    );

    centeredText(
        String(storage.weeklyAverage(), 0) + " mL",
        240,
        ST77XX_CYAN,
        2
    );

    drawPageIndicators();
  }

  // ========================================
  // START DRINKING ANIMATION
  // ========================================

  void startDrinkingAnimation() {

    if (drinkingAnimation) {
      return;
    }

    drinkingAnimation = true;

    animationStart = millis();
    lastAnimationFrame = millis();

    tft.fillScreen(BG);

    centeredText(
        "DRINKING...",
        15,
        ST77XX_WHITE,
        2
    );

    centeredText(
        "Keep sipping!",
        255,
        ST77XX_WHITE,
        1
    );

    drawAnimationFrame();
  }

  // ========================================
  // WATER FLOW ANIMATION
  // ========================================

  void drawAnimationFrame() {

    if (!animationCanvas.getBuffer()) {

      tft.fillRect(
          0, 45, 240, 200,
          BLUE
      );

      return;
    }

    float time =
        (millis() - animationStart) / 1000.0f;

    animationCanvas.fillScreen(BG);

    uint16_t waveColors[] = {

      0x0350,
      0x0499,
      0x2DDF
    };

    // Animated wave layers
    for (int layer = 0; layer < 3; layer++) {

      float phase =
          time * (2.0f + layer * 0.4f);

      int baseY = 45 + layer * 42;

      for (int x = 0; x < 240; x++) {

        int waveY = baseY +
            12 * sinf(
                x * 0.055f + phase
            );

        waveY = constrain(
            waveY, 0, 199
        );

        animationCanvas.drawFastVLine(
            x,
            waveY,
            200 - waveY,
            waveColors[layer]
        );
      }
    }

    // Animated rising bubbles
    for (int i = 0; i < 9; i++) {

      int x = 15 + (i * 29) % 210;

      x += 5 * sinf(
          time * 2.0f + i
      );

      int y = 195 -
          (
              (int)(time * (20 + i * 3))
              + i * 23
          ) % 155;

      int radius = 3 + i % 5;

      animationCanvas.drawCircle(
          x,
          y,
          radius,
          0xBFFF
      );
    }

    // Transfer frame to LCD
    tft.drawRGBBitmap(
        0,
        45,
        animationCanvas.getBuffer(),
        240,
        200
    );
  }

  // ========================================
  // STOP ANIMATION
  // ========================================

  void stopDrinkingAnimation() {

    if (!drinkingAnimation) {
      return;
    }

    drinkingAnimation = false;

    render();
  }

  // ========================================
  // ANIMATION UPDATE
  // ========================================

  void update() {

    if (!drinkingAnimation) {
      return;
    }

    unsigned long now = millis();

    if (
        now - lastAnimationFrame
        >= ANIMATION_INTERVAL_MS
    ) {

      lastAnimationFrame = now;

      drawAnimationFrame();
    }
  }

  bool isAnimating() {

    return drinkingAnimation;
  }

  bool isHistoryScreen() {

    return currentScreen == WEEKLY_SCREEN;
  }

  // ========================================
  // SCREEN NAVIGATION
  // ========================================

  void swipeRight() {

    currentScreen = WEEKLY_SCREEN;

    render();
  }

  void swipeLeft() {

    currentScreen = HOME_SCREEN;

    render();
  }

  void render() {

    if (drinkingAnimation) {
      return;
    }

    if (currentScreen == HOME_SCREEN) {

      drawHome();

    } else {

      drawWeeklyChart();
    }
  }
};
