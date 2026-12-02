
#pragma once

#include <Arduino.h>
#include <math.h>

#include "Config.h"
#include "StorageManager.h"

// ==========================================
// AVATAR STATES
// ==========================================

enum HydrationState {

  PARCHED,
  NEUTRAL,
  WELL_HYDRATED
};

// ==========================================
// HYDRATION TRACKER
// ==========================================

class HydrationTracker {

private:

  StorageManager& storage;

  float previousVolume = 0;
  float currentVolume = 0;

  bool hasBaseline = false;

public:

  HydrationTracker(StorageManager& database)
      : storage(database) {}

  // ========================================
  // PROCESS STABLE WATER MEASUREMENT
  // ========================================

  bool processStableVolume(float newVolume) {

    if (
        !isfinite(newVolume) ||
        newVolume < 0 ||
        newVolume > MAX_VOLUME_ML
    ) {

      Serial.println("[TRACKER] Invalid volume.");

      return false;
    }

    currentVolume = newVolume;

    // First reading establishes baseline
    if (!hasBaseline) {

      previousVolume = newVolume;

      hasBaseline = true;

      Serial.print("[BASELINE] ");
      Serial.print(newVolume, 1);
      Serial.println(" mL");

      return true;
    }

    float difference =
        previousVolume - newVolume;

    DailyRecord& today = storage.today();

    // Drinking event
    if (difference >= EVENT_THRESHOLD_ML) {

      today.consumedML += difference;

      today.drinkCount++;

      previousVolume = newVolume;

      Serial.print("[DRINK] ");
      Serial.print(difference, 1);
      Serial.println(" mL");

      storage.save();
    }

    // Refill event
    else if (difference <= -EVENT_THRESHOLD_ML) {

      float amount = -difference;

      today.refilledML += amount;

      today.refillCount++;

      previousVolume = newVolume;

      Serial.print("[REFILL] ");
      Serial.print(amount, 1);
      Serial.println(" mL");

      storage.save();
    }

    // Ignore insignificant fluctuations
    else {

      Serial.println(
          "[TRACKER] No significant change."
      );
    }

    return true;
  }

  // ========================================
  // SIMULATION EVENTS
  // ========================================

  bool simulateDrink(float amount) {

    if (
        !SIMULATION_MODE ||
        !hasBaseline ||
        !isfinite(amount) ||
        amount <= 0 ||
        amount > currentVolume
    ) {

      return false;
    }

    currentVolume -= amount;

    previousVolume = currentVolume;

    storage.today().consumedML += amount;
    storage.today().drinkCount++;

    storage.save();

    return true;
  }

  bool simulateRefill(float amount) {

    if (
        !SIMULATION_MODE ||
        !hasBaseline ||
        !isfinite(amount) ||
        amount <= 0
    ) {

      return false;
    }

    float newVolume = min(
        currentVolume + amount,
        MAX_VOLUME_ML
    );

    float actualAdded =
        newVolume - currentVolume;

    if (actualAdded <= 0) {
      return false;
    }

    currentVolume = newVolume;
    previousVolume = newVolume;

    storage.today().refilledML += actualAdded;
    storage.today().refillCount++;

    storage.save();

    return true;
  }

  // ========================================
  // GETTERS
  // ========================================

  float consumed() {

    return storage.today().consumedML;
  }

  float remaining() {

    return currentVolume;
  }

  bool volumeKnown() {

    return hasBaseline;
  }

  float goal() {

    return storage.data.dailyGoal;
  }

  float progress() {

    return consumed() / goal() * 100.0f;
  }

  HydrationState state() {

    float percentage = progress();

    if (percentage < 30.0f) {

      return PARCHED;
    }

    if (percentage < 75.0f) {

      return NEUTRAL;
    }

    return WELL_HYDRATED;
  }

  // ========================================
  // RESET AND SETTINGS
  // ========================================

  void resetBaseline() {

    hasBaseline = false;
  }

  void nextDay() {

    storage.nextDay();

    if (hasBaseline) {

      previousVolume = currentVolume;
    }
  }

  void resetToday() {

    storage.resetToday();

    if (hasBaseline) {

      previousVolume = currentVolume;
    }
  }

  void resetAll() {

    storage.resetAll();

    resetBaseline();
  }

  bool setGoal(float newGoal) {

    if (
        !isfinite(newGoal) ||
        newGoal <= 0 ||
        newGoal > 10000
    ) {

      return false;
    }

    storage.data.dailyGoal = newGoal;

    storage.save();

    return true;
  }

  // ========================================
  // PRINT STATUS
  // ========================================

  void printStatus() {

    DailyRecord& today = storage.today();

    Serial.println();
    Serial.println("=== HYDRATION STATUS ===");

    Serial.print("Day: ");
    Serial.println(today.dayNumber);

    Serial.print("Water remaining: ");

    if (hasBaseline) {

      Serial.print(currentVolume, 1);
      Serial.println(" mL");

    } else {

      Serial.println("Unknown");
    }

    Serial.print("Consumed: ");
    Serial.print(today.consumedML, 1);
    Serial.println(" mL");

    Serial.print("Refilled: ");
    Serial.print(today.refilledML, 1);
    Serial.println(" mL");

    Serial.print("Drinks: ");
    Serial.println(today.drinkCount);

    Serial.print("Refills: ");
    Serial.println(today.refillCount);

    Serial.print("Goal: ");
    Serial.print(goal(), 0);
    Serial.println(" mL");

    Serial.print("Progress: ");
    Serial.print(progress(), 1);
    Serial.println("%");

    Serial.println("========================");
  }
};
