
#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

#include "Config.h"

// ==========================================
// DATABASE STRUCTURES
// ==========================================

struct DailyRecord {

  uint32_t dayNumber;

  float consumedML;
  float refilledML;

  uint32_t drinkCount;
  uint32_t refillCount;
};

struct HydrationDatabase {

  uint32_t version;
  uint32_t currentDay;
  uint32_t validDays;

  float dailyGoal;

  DailyRecord history[HISTORY_DAYS];
};

// ==========================================
// STORAGE MANAGER
// ==========================================

class StorageManager {

private:

  Preferences preferences;

  bool opened = false;

public:

  HydrationDatabase data = {};

  // Initialize database
  void initialize() {

    data = HydrationDatabase{};

    data.version = 1;
    data.currentDay = 1;
    data.validDays = 1;

    data.dailyGoal = DEFAULT_GOAL_ML;

    data.history[HISTORY_DAYS - 1].dayNumber = 1;
  }

  // Load existing database
  bool begin() {

    const char* storageNamespace =
        SIMULATION_MODE
            ? "hydro_sim"
            : "hydro_real";

    opened = preferences.begin(
        storageNamespace,
        false
    );

    if (!opened) {

      Serial.println("[DB] Storage unavailable.");

      initialize();

      return false;
    }

    if (
        preferences.getBytesLength("history")
        == sizeof(HydrationDatabase)
    ) {

      size_t loaded = preferences.getBytes(
          "history",
          &data,
          sizeof(data)
      );

      if (
          loaded == sizeof(data) &&
          data.version == 1 &&
          data.validDays >= 1 &&
          data.validDays <= HISTORY_DAYS &&
          isfinite(data.dailyGoal) &&
          data.dailyGoal > 0
      ) {

        Serial.println("[DB] History loaded.");

        return true;
      }
    }

    initialize();

    return save();
  }

  // Save database to flash
  bool save() {

    if (!opened) {
      return false;
    }

    size_t written = preferences.putBytes(
        "history",
        &data,
        sizeof(data)
    );

    if (written != sizeof(data)) {

      Serial.println("[DB] Save failed.");

      return false;
    }

    Serial.println("[DB] History saved.");

    return true;
  }

  // Return today's record
  DailyRecord& today() {

    return data.history[HISTORY_DAYS - 1];
  }

  // Advance to next day
  void nextDay() {

    for (int i = 0; i < HISTORY_DAYS - 1; i++) {

      data.history[i] = data.history[i + 1];
    }

    data.currentDay++;

    if (data.validDays < HISTORY_DAYS) {

      data.validDays++;
    }

    data.history[HISTORY_DAYS - 1] =
        DailyRecord{};

    today().dayNumber = data.currentDay;

    save();

    Serial.print("[DB] Started day ");
    Serial.println(data.currentDay);
  }

  // Reset today's intake
  void resetToday() {

    uint32_t day = today().dayNumber;

    today() = DailyRecord{};

    today().dayNumber = day;

    save();
  }

  // Reset entire database
  void resetAll() {

    initialize();

    save();

    Serial.println("[DB] All history cleared.");
  }

  // Calculate weekly total
  float weeklyTotal() {

    float total = 0;

    for (int i = 0; i < HISTORY_DAYS; i++) {

      total += data.history[i].consumedML;
    }

    return total;
  }

  // Calculate average across recorded days
  float weeklyAverage() {

    if (data.validDays == 0) {
      return 0;
    }

    return weeklyTotal() / data.validDays;
  }

  // Print database
  void printHistory() {

    Serial.println();
    Serial.println("=== HYDRATION HISTORY ===");

    for (int i = 0; i < HISTORY_DAYS; i++) {

      DailyRecord& record = data.history[i];

      if (record.dayNumber == 0) {
        continue;
      }

      Serial.print("Day ");
      Serial.print(record.dayNumber);

      Serial.print(" | Consumed: ");
      Serial.print(record.consumedML, 1);

      Serial.print(" mL | Drinks: ");
      Serial.print(record.drinkCount);

      Serial.print(" | Refills: ");
      Serial.println(record.refillCount);
    }

    Serial.print("Weekly total: ");
    Serial.print(weeklyTotal(), 1);
    Serial.println(" mL");

    Serial.print("Daily average: ");
    Serial.print(weeklyAverage(), 1);
    Serial.println(" mL");

    Serial.println("=========================");
  }
};
