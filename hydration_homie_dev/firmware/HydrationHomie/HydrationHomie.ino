
#include <Arduino.h>
#include <stdlib.h>
#include <math.h>

#include "Config.h"
#include "StorageManager.h"
#include "HydrationTracker.h"
#include "DisplayManager.h"
#include "SensorManager.h"

// ==========================================
// APPLICATION OBJECTS
// ==========================================

StorageManager storage;
HydrationTracker tracker(storage);
DisplayManager display(tracker, storage);
SensorManager sensors;

// ==========================================
// SERIAL INPUT
// ==========================================

String inputBuffer = "";
bool inputOverflow = false;

// ==========================================
// ANIMATION VARIABLES
// ==========================================

bool manualAnimation = false;
bool simulatedDrinking = false;

unsigned long simulatedDrinkStart = 0;

float pendingDrinkAmount = 0;

// ==========================================
// AUTOMATIC SCREEN NAVIGATION
// ==========================================

unsigned long lastScreenChange = 0;

bool wasAnimating = false;

// ==========================================
// HELP MENU
// ==========================================

void printHelp() {

  Serial.println();
  Serial.println("=== HYDRATION HOMIE COMMANDS ===");

  Serial.println("status    - Hydration statistics");
  Serial.println("sensors   - Sensor diagnostics");
  Serial.println("history   - Seven-day history");

  Serial.println("right     - Weekly screen");
  Serial.println("left      - Home screen");

  Serial.println("animate   - Start animation");
  Serial.println("stop      - Stop manual animation");

  Serial.println("nextday   - Start new recorded day");
  Serial.println("reset     - Reset today's intake");
  Serial.println("resetall  - Clear entire history");
  Serial.println("goal N    - Change hydration goal");

  if (SIMULATION_MODE) {

    Serial.println("0-900     - Set simulated volume");
    Serial.println("drink N   - Simulate drinking");
    Serial.println("refill N  - Simulate refill");
    Serial.println("full      - Fill bottle");
  }

  Serial.println("help      - Display commands");
  Serial.println("================================");
}

// ==========================================
// NUMBER VALIDATION
// ==========================================

bool parseNumber(
    const String& text,
    float& value
) {

  const char* start = text.c_str();

  char* end;

  value = strtof(start, &end);

  return end != start &&
         *end == '\0' &&
         isfinite(value);
}

// ==========================================
// START SIMULATED DRINK
// ==========================================

void startSimulatedDrink(float amount) {

  if (!SIMULATION_MODE) {

    Serial.println("[ERROR] Simulation disabled.");
    return;
  }

  if (simulatedDrinking) {

    Serial.println("[ERROR] Already drinking.");
    return;
  }

  if (!tracker.volumeKnown()) {

    Serial.println("[ERROR] Enter full first.");
    return;
  }

  if (
      !isfinite(amount) ||
      amount <= 0 ||
      amount > tracker.remaining()
  ) {

    Serial.println("[ERROR] Invalid drinking amount.");
    return;
  }

  pendingDrinkAmount = amount;

  simulatedDrinking = true;
  simulatedDrinkStart = millis();

  manualAnimation = false;

  display.startDrinkingAnimation();

  Serial.print("[SIMULATION] Drinking ");
  Serial.print(amount, 1);
  Serial.println(" mL");
}

// ==========================================
// UPDATE SIMULATED DRINK
// ==========================================

void updateSimulatedDrink() {

  if (!simulatedDrinking) {
    return;
  }

  if (
      millis() - simulatedDrinkStart
      < SIMULATED_DRINK_DURATION_MS
  ) {

    return;
  }

  if (tracker.simulateDrink(pendingDrinkAmount)) {

    Serial.println("[SIMULATION] Drinking complete.");

  } else {

    Serial.println("[ERROR] Simulated drink failed.");
  }

  simulatedDrinking = false;
  pendingDrinkAmount = 0;

  tracker.printStatus();
}

// ==========================================
// SIMULATE REFILL
// ==========================================

void simulateRefill(float amount) {

  if (tracker.simulateRefill(amount)) {

    Serial.println("[SIMULATION] Refill complete.");

    display.render();
    tracker.printStatus();

  } else {

    Serial.println("[ERROR] Invalid refill or bottle full.");
  }
}

// ==========================================
// FILL BOTTLE
// ==========================================

void fillBottle() {

  if (!SIMULATION_MODE) {

    Serial.println("[ERROR] Simulation disabled.");
    return;
  }

  if (!tracker.volumeKnown()) {

    tracker.processStableVolume(MAX_VOLUME_ML);

  } else if (tracker.remaining() < MAX_VOLUME_ML) {

    tracker.simulateRefill(
        MAX_VOLUME_ML - tracker.remaining()
    );
  }

  display.render();
  tracker.printStatus();
}

// ==========================================
// PROCESS SERIAL COMMANDS
// ==========================================

void processCommand(String command) {

  command.trim();
  command.toLowerCase();

  if (command.length() == 0) {
    return;
  }

  if (
      simulatedDrinking &&
      command != "status" &&
      command != "sensors" &&
      command != "help"
  ) {

    Serial.println("[INFO] Wait for drinking to finish.");
    return;
  }

  // ----------------------------------------
  // HELP AND DIAGNOSTICS
  // ----------------------------------------

  if (command == "help") {

    printHelp();
    return;
  }

  if (command == "status") {

    tracker.printStatus();
    return;
  }

  if (command == "sensors") {

    sensors.printDiagnostics();
    return;
  }

  if (command == "history") {

    storage.printHistory();
    return;
  }

  // ----------------------------------------
  // MANUAL SCREEN NAVIGATION
  // ----------------------------------------

  if (command == "right") {

    display.swipeRight();

    lastScreenChange = millis();

    Serial.println("[DISPLAY] Weekly history");

    return;
  }

  if (command == "left") {

    display.swipeLeft();

    lastScreenChange = millis();

    Serial.println("[DISPLAY] Daily intake");

    return;
  }

  // ----------------------------------------
  // MANUAL ANIMATION
  // ----------------------------------------

  if (command == "animate") {

    manualAnimation = true;

    display.startDrinkingAnimation();

    return;
  }

  if (command == "stop") {

    manualAnimation = false;

    return;
  }

  // ----------------------------------------
  // SIMULATED DRINKING
  // ----------------------------------------

  if (command.startsWith("drink ")) {

    String argument = command.substring(6);

    argument.trim();

    float amount;

    if (parseNumber(argument, amount)) {

      startSimulatedDrink(amount);

    } else {

      Serial.println("[ERROR] Invalid drinking amount.");
    }

    return;
  }

  // ----------------------------------------
  // SIMULATED REFILL
  // ----------------------------------------

  if (command.startsWith("refill ")) {

    String argument = command.substring(7);

    argument.trim();

    float amount;

    if (parseNumber(argument, amount)) {

      simulateRefill(amount);

    } else {

      Serial.println("[ERROR] Invalid refill amount.");
    }

    return;
  }

  if (command == "full") {

    fillBottle();
    return;
  }

  // ----------------------------------------
  // DAILY RECORD MANAGEMENT
  // ----------------------------------------

  if (command == "nextday") {

    tracker.nextDay();

    display.render();
    tracker.printStatus();

    return;
  }

  if (command == "reset") {

    tracker.resetToday();

    display.render();
    tracker.printStatus();

    return;
  }

  if (command == "resetall") {

    tracker.resetAll();

    if (!SIMULATION_MODE) {

      sensors.requestStableVolume();
    }

    display.render();
    tracker.printStatus();

    return;
  }

  // ----------------------------------------
  // HYDRATION GOAL
  // ----------------------------------------

  if (command.startsWith("goal ")) {

    String argument = command.substring(5);

    argument.trim();

    float newGoal;

    if (
        parseNumber(argument, newGoal) &&
        tracker.setGoal(newGoal)
    ) {

      display.render();

      Serial.println("[SYSTEM] Goal updated.");

    } else {

      Serial.println("[ERROR] Invalid goal.");
    }

    return;
  }

  // ----------------------------------------
  // DIRECT SIMULATED VOLUME
  // ----------------------------------------

  float volume;

  if (
      SIMULATION_MODE &&
      parseNumber(command, volume)
  ) {

    if (tracker.processStableVolume(volume)) {

      display.render();
      tracker.printStatus();
    }

    return;
  }

  Serial.println("[ERROR] Unknown command. Enter help.");
}

// ==========================================
// READ SERIAL INPUT
// ==========================================

void readSerialCommands() {

  while (Serial.available() > 0) {

    char received = Serial.read();

    if (
        received == '\n' ||
        received == '\r'
    ) {

      if (inputOverflow) {

        Serial.println("[ERROR] Command too long.");

      } else if (inputBuffer.length() > 0) {

        processCommand(inputBuffer);
      }

      inputBuffer = "";
      inputOverflow = false;

    } else {

      if (inputBuffer.length() < 64) {

        inputBuffer += received;

      } else {

        inputOverflow = true;
      }
    }
  }
}

// ==========================================
// PHYSICAL HYDRATION TRACKING
// ==========================================

void updatePhysicalHydration() {

  if (SIMULATION_MODE) {
    return;
  }

  float stableVolume;

  if (sensors.takeStableVolume(stableVolume)) {

    if (tracker.processStableVolume(stableVolume)) {

      display.render();

      tracker.printStatus();
    }
  }
}

// ==========================================
// DRINKING ANIMATION STATE
// ==========================================

void updateAnimationState() {

  bool shouldAnimate =

      sensors.isDrinking() ||
      manualAnimation ||
      simulatedDrinking;

  if (shouldAnimate) {

    display.startDrinkingAnimation();

  } else {

    display.stopDrinkingAnimation();
  }
}

// ==========================================
// AUTOMATIC SCREEN NAVIGATION
// ==========================================

void updateAutomaticScreenNavigation() {

  unsigned long now = millis();

  // Drinking animation has highest priority.
  if (display.isAnimating()) {

    wasAnimating = true;

    return;
  }

  // After drinking, return to daily intake.
  if (wasAnimating) {

    wasAnimating = false;

    display.swipeLeft();

    lastScreenChange = now;

    Serial.println("[DISPLAY] Returned from animation");

    return;
  }

  if (!AUTO_SCREEN_CYCLE) {
    return;
  }

  // Screen switching is independent of
  // gyroscope movement and load cell readings.

  // ----------------------------------------
  // WEEKLY HISTORY -> DAILY INTAKE
  // ----------------------------------------

  if (display.isHistoryScreen()) {

    if (
        now - lastScreenChange
        >= HISTORY_SCREEN_DURATION_MS
    ) {

      display.swipeLeft();

      lastScreenChange = now;

      Serial.println("[DISPLAY] Daily intake");
    }
  }

  // ----------------------------------------
  // DAILY INTAKE -> WEEKLY HISTORY
  // ----------------------------------------

  else {

    if (
        now - lastScreenChange
        >= HOME_SCREEN_DURATION_MS
    ) {

      display.swipeRight();

      lastScreenChange = now;

      Serial.println("[DISPLAY] Weekly history");
    }
  }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  // No waiting for Serial connection.
  // Works without a laptop.

  delay(1500);

  Serial.println();
  Serial.println("============================");
  Serial.println("HYDRATION HOMIE - OFFLINE");
  Serial.println("============================");

  // Initialize persistent database.
  if (!storage.begin()) {

    Serial.println("[WARNING] Storage unavailable.");
  }

  // Initialize LCD.
  display.begin();

  Serial.println("[LCD] Initialized.");

  // Initialize gyroscope and load cell.
  bool sensorsReady = sensors.begin();

  if (!sensorsReady) {

    Serial.println("[WARNING] Sensor initialization incomplete.");
  }

  if (SIMULATION_MODE) {

    Serial.println("[MODE] SIMULATION");

  } else {

    Serial.println("[MODE] PHYSICAL SENSORS");
  }

  tracker.printStatus();

  printHelp();

  // Start on daily intake screen.
  display.swipeLeft();

  // Start automatic screen timer.
  lastScreenChange = millis();

  Serial.println("[SYSTEM] Automatic screen navigation ready.");
}

// ==========================================
// MAIN APPLICATION LOOP
// ==========================================

void loop() {

  // 1. Read gyroscope, accelerometer and load cell.
  sensors.update();

  // 2. Process optional computer commands.
  readSerialCommands();

  // 3. Complete simulated drinking events.
  updateSimulatedDrink();

  // 4. Start or stop drinking animation.
  updateAnimationState();

  // 5. Record real drinking and refill events.
  updatePhysicalHydration();

  // 6. Automatically switch between LCD screens.
  updateAutomaticScreenNavigation();

  // 7. Draw next animation frame.
  display.update();

  delay(1);
}
