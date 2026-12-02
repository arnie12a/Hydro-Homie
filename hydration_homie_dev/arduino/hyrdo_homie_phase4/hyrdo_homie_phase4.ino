
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <math.h>
#include <stdlib.h>

// ==========================================
// 1. HARDWARE CONFIGURATION
// ==========================================

#define TFT_CS 10
#define TFT_DC 9
#define TFT_RST 8

Adafruit_ST7789 tft(TFT_CS, TFT_DC, TFT_RST);

// ==========================================
// 2. HYDRATION CONFIGURATION
// ==========================================

const float MAX_VOLUME_ML = 900.0;
const float DAILY_GOAL_ML = 2000.0;
const float EVENT_THRESHOLD_ML = 20.0;

// ==========================================
// 3. HYDRATION TRACKING VARIABLES
// ==========================================

float previousStableVolume = 0.0;
float currentVolume = 0.0;

float totalWaterConsumed = 0.0;
float totalWaterRefilled = 0.0;

int drinkCount = 0;
int refillCount = 0;

bool hasBaseline = false;

// ==========================================
// 4. AVATAR CONFIGURATION
// ==========================================

#define DARK_BLUE 0x10A3
#define LIGHT_BLUE 0x7D7C
#define CYAN_BLUE 0x2DDF
#define FACE_COLOR 0x0841

enum HydrationState {
  PARCHED,
  NEUTRAL,
  WELL_HYDRATED
};

HydrationState currentState = PARCHED;

// ==========================================
// 5. SERIAL INPUT
// ==========================================

String inputBuffer = "";

// ==========================================
// 6. HYDRATION STATE CALCULATION
// ==========================================

float getHydrationProgress() {
  return (totalWaterConsumed / DAILY_GOAL_ML) * 100.0;
}

HydrationState calculateHydrationState() {

  float progress = getHydrationProgress();

  if (progress < 30.0) {
    return PARCHED;
  }

  if (progress < 75.0) {
    return NEUTRAL;
  }

  return WELL_HYDRATED;
}

const char* hydrationStateName() {

  switch (currentState) {

    case PARCHED:
      return "PARCHED";

    case NEUTRAL:
      return "NEUTRAL";

    case WELL_HYDRATED:
      return "WELL HYDRATED";
  }

  return "UNKNOWN";
}

// ==========================================
// 7. LCD TEXT FUNCTIONS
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

// ==========================================
// 8. LCD AVATAR FUNCTIONS
// ==========================================

void drawWaterDrop(uint16_t color) {

  tft.fillTriangle(
      120, 45,
      65, 125,
      175, 125,
      color
  );

  tft.fillCircle(120, 125, 55, color);
}

void drawEyes() {

  tft.fillCircle(99, 125, 6, FACE_COLOR);
  tft.fillCircle(141, 125, 6, FACE_COLOR);
}

void drawParchedFace() {

  drawWaterDrop(LIGHT_BLUE);
  drawEyes();

  // Frowning mouth
  tft.drawLine(102, 159, 111, 150, FACE_COLOR);
  tft.drawLine(111, 150, 129, 150, FACE_COLOR);
  tft.drawLine(129, 150, 138, 159, FACE_COLOR);
}

void drawNeutralFace() {

  drawWaterDrop(CYAN_BLUE);
  drawEyes();

  // Straight mouth
  tft.drawFastHLine(105, 155, 30, FACE_COLOR);
}

void drawHappyFace() {

  drawWaterDrop(ST77XX_CYAN);
  drawEyes();

  // Smiling mouth
  tft.drawLine(102, 148, 111, 158, FACE_COLOR);
  tft.drawLine(111, 158, 129, 158, FACE_COLOR);
  tft.drawLine(129, 158, 138, 148, FACE_COLOR);
}

// ==========================================
// 9. LCD PROGRESS BAR
// ==========================================

void drawProgressBar() {

  float progress = getHydrationProgress();

  float displayProgress =
      constrain(progress, 0.0f, 100.0f);

  int barX = 20;
  int barY = 235;
  int barWidth = 200;
  int barHeight = 12;

  tft.drawRect(
      barX,
      barY,
      barWidth,
      barHeight,
      ST77XX_WHITE
  );

  int fillWidth =
      (barWidth - 2) * displayProgress / 100.0;

  if (fillWidth > 0) {

    tft.fillRect(
        barX + 1,
        barY + 1,
        fillWidth,
        barHeight - 2,
        ST77XX_CYAN
    );
  }

  String progressText =
      String(progress, 0) + "% of goal";

  drawCenteredText(
      progressText,
      257,
      ST77XX_WHITE,
      1
  );
}

// ==========================================
// 10. UPDATE LCD
// ==========================================

void updateDisplay() {

  currentState = calculateHydrationState();

  tft.fillScreen(DARK_BLUE);

  drawCenteredText(
      "HYDRATION HOMIE",
      15,
      ST77XX_WHITE,
      2
  );

  switch (currentState) {

    case PARCHED:

      drawParchedFace();

      drawCenteredText(
          "PARCHED",
          190,
          ST77XX_RED,
          2
      );

      break;

    case NEUTRAL:

      drawNeutralFace();

      drawCenteredText(
          "NEUTRAL",
          190,
          ST77XX_YELLOW,
          2
      );

      break;

    case WELL_HYDRATED:

      drawHappyFace();

      drawCenteredText(
          "WELL HYDRATED",
          190,
          ST77XX_GREEN,
          2
      );

      break;
  }

  String intakeText =
      String(totalWaterConsumed, 0) +
      " / " +
      String(DAILY_GOAL_ML, 0) +
      " mL";

  drawCenteredText(
      intakeText,
      216,
      ST77XX_WHITE,
      1
  );

  drawProgressBar();
}

// ==========================================
// 11. PRINT HYDRATION STATISTICS
// ==========================================

void printStatistics() {

  Serial.println();
  Serial.println("=== HYDRATION STATISTICS ===");

  Serial.print("Water remaining: ");
  Serial.print(currentVolume, 1);
  Serial.println(" mL");

  Serial.print("Total consumed: ");
  Serial.print(totalWaterConsumed, 1);
  Serial.println(" mL");

  Serial.print("Total refilled: ");
  Serial.print(totalWaterRefilled, 1);
  Serial.println(" mL");

  Serial.print("Drink count: ");
  Serial.println(drinkCount);

  Serial.print("Refill count: ");
  Serial.println(refillCount);

  Serial.print("Daily goal: ");
  Serial.print(DAILY_GOAL_ML, 0);
  Serial.println(" mL");

  Serial.print("Goal progress: ");
  Serial.print(getHydrationProgress(), 1);
  Serial.println("%");

  Serial.print("Avatar state: ");
  Serial.println(hydrationStateName());

  Serial.println("============================");
  Serial.println();
}

// ==========================================
// 12. PROCESS STABLE WATER VOLUME
// ==========================================

void processStableVolume(float newVolume) {

  // Reject invalid measurements
  if (!isfinite(newVolume) ||
      newVolume < 0 ||
      newVolume > MAX_VOLUME_ML) {

    Serial.println("[ERROR] Invalid water volume.");
    return;
  }

  currentVolume = newVolume;

  // First measurement establishes baseline
  if (!hasBaseline) {

    previousStableVolume = newVolume;
    hasBaseline = true;

    Serial.print("[BASELINE] Initial volume: ");
    Serial.print(newVolume, 1);
    Serial.println(" mL");

    updateDisplay();
    printStatistics();

    return;
  }

  // Compare previous and current volume
  float difference =
      previousStableVolume - newVolume;

  // ----------------------------------------
  // DRINKING EVENT
  // ----------------------------------------

  if (difference >= EVENT_THRESHOLD_ML) {

    totalWaterConsumed += difference;
    drinkCount++;

    Serial.println("[EVENT] DRINK");

    Serial.print("Water consumed: ");
    Serial.print(difference, 1);
    Serial.println(" mL");

    previousStableVolume = newVolume;
  }

  // ----------------------------------------
  // REFILL EVENT
  // ----------------------------------------

  else if (difference <= -EVENT_THRESHOLD_ML) {

    float refillAmount = -difference;

    totalWaterRefilled += refillAmount;
    refillCount++;

    Serial.println("[EVENT] REFILL");

    Serial.print("Water added: ");
    Serial.print(refillAmount, 1);
    Serial.println(" mL");

    previousStableVolume = newVolume;
  }

  // ----------------------------------------
  // INSIGNIFICANT CHANGE
  // ----------------------------------------

  else {

    Serial.println("[EVENT] NO SIGNIFICANT CHANGE");

    Serial.print("Difference: ");
    Serial.print(difference, 1);
    Serial.println(" mL");

    // Preserve baseline so that several
    // small changes can accumulate.
  }

  updateDisplay();
  printStatistics();
}

// ==========================================
// 13. RESET HYDRATION TRACKING
// ==========================================

void resetTracking() {

  totalWaterConsumed = 0.0;
  totalWaterRefilled = 0.0;

  drinkCount = 0;
  refillCount = 0;

  // Keep current bottle volume as baseline
  if (hasBaseline) {
    previousStableVolume = currentVolume;
  }

  Serial.println("[SYSTEM] Hydration totals reset.");

  updateDisplay();
  printStatistics();
}

// ==========================================
// 14. PROCESS SERIAL COMMAND
// ==========================================

void processCommand(String command) {

  command.trim();
  command.toLowerCase();

  if (command.length() == 0) {
    return;
  }

  if (command == "reset") {

    resetTracking();
    return;
  }

  if (command == "status") {

    printStatistics();
    return;
  }

  if (command == "help") {

    Serial.println("Available commands:");
    Serial.println("0-900: Set simulated water volume");
    Serial.println("status: Display statistics");
    Serial.println("reset: Reset hydration totals");
    Serial.println("help: Display commands");

    return;
  }

  // Convert input to a number
  const char* start = command.c_str();
  char* end;

  float volume = strtof(start, &end);

  // Reject invalid numeric input
  if (end == start || *end != '\0' ||
      !isfinite(volume)) {

    Serial.println("[ERROR] Invalid command.");
    return;
  }

  processStableVolume(volume);
}

// ==========================================
// 15. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  // Initialize LCD
  tft.init(240, 280);
  tft.setRotation(0);

  updateDisplay();

  Serial.println();
  Serial.println("==============================");
  Serial.println("HYDRATION HOMIE - PHASE 4");
  Serial.println("==============================");

  Serial.println("SIMULATION MODE");
  Serial.println("Enter a water volume from 0 to 900 mL.");
  Serial.println("The first volume establishes a baseline.");

  Serial.println();
  Serial.println("Commands:");
  Serial.println("status - Show statistics");
  Serial.println("reset  - Reset hydration totals");
  Serial.println("help   - Show commands");
  Serial.println();
}

// ==========================================
// 16. MAIN LOOP
// ==========================================

void loop() {

  while (Serial.available() > 0) {

    char received = Serial.read();

    if (received == '\n' || received == '\r') {

      if (inputBuffer.length() > 0) {

        processCommand(inputBuffer);

        inputBuffer = "";
      }

    } else {

      if (inputBuffer.length() < 64) {
        inputBuffer += received;
      }
    }
  }
}
