
#include <Arduino.h>
#include <HX711.h>
#include <math.h>

// ==========================================
// HARDWARE CONFIGURATION
// ==========================================

constexpr int HX_DOUT = 2;
constexpr int HX_CLK = 3;

HX711 scale;

// ==========================================
// CALIBRATION SETTINGS
// ==========================================

constexpr float CAPACITY_ML = 900.0f;
constexpr int NUM_SAMPLES = 30;

// ==========================================
// CALIBRATION VARIABLES
// ==========================================

long emptyReading = 0;
long fullReading = 0;

bool emptyRecorded = false;
bool fullRecorded = false;

float rawPerML = 0;

struct Measurement {
  long average;
  long minimum;
  long maximum;
  long range;
};

String inputBuffer = "";

// ==========================================
// COLLECT RAW MEASUREMENTS
// ==========================================

bool collectMeasurement(Measurement& result) {

  int64_t sum = 0;

  long minimum = LONG_MAX;
  long maximum = LONG_MIN;

  Serial.println("Collecting measurements...");

  for (int i = 0; i < NUM_SAMPLES; i++) {

    if (!scale.wait_ready_timeout(1000)) {

      Serial.println("[ERROR] HX711 timeout.");

      return false;
    }

    long raw = scale.read();

    sum += raw;

    minimum = min(minimum, raw);
    maximum = max(maximum, raw);
  }

  result.average =
      lround((double)sum / NUM_SAMPLES);

  result.minimum = minimum;
  result.maximum = maximum;
  result.range = maximum - minimum;

  return true;
}

// ==========================================
// PRINT MEASUREMENT
// ==========================================

void printMeasurement(
    const Measurement& measurement
) {

  Serial.println("------------------------");

  Serial.print("Average: ");
  Serial.println(measurement.average);

  Serial.print("Minimum: ");
  Serial.println(measurement.minimum);

  Serial.print("Maximum: ");
  Serial.println(measurement.maximum);

  Serial.print("Range: ");
  Serial.println(measurement.range);

  Serial.println("------------------------");
}

// ==========================================
// RECORD EMPTY BOTTLE
// ==========================================

void recordEmpty() {

  Measurement measurement;

  if (!collectMeasurement(measurement)) {
    return;
  }

  printMeasurement(measurement);

  emptyReading = measurement.average;

  emptyRecorded = true;

  Serial.print("[CALIBRATION] Empty reference: ");
  Serial.println(emptyReading);
}

// ==========================================
// RECORD FULL BOTTLE
// ==========================================

void recordFull() {

  Measurement measurement;

  if (!collectMeasurement(measurement)) {
    return;
  }

  printMeasurement(measurement);

  fullReading = measurement.average;

  fullRecorded = true;

  Serial.print("[CALIBRATION] Full reference: ");
  Serial.println(fullReading);
}

// ==========================================
// CALCULATE CALIBRATION
// ==========================================

bool calculateCalibration() {

  if (!emptyRecorded || !fullRecorded) {

    Serial.println(
        "[ERROR] Record empty and full first."
    );

    return false;
  }

  if (emptyReading == fullReading) {

    Serial.println(
        "[ERROR] No measurable weight difference."
    );

    return false;
  }

  rawPerML =
      (fullReading - emptyReading)
      / CAPACITY_ML;

  return true;
}

// ==========================================
// CONVERT RAW READING TO VOLUME
// ==========================================

float rawToVolume(long raw) {

  return (raw - emptyReading) / rawPerML;
}

// ==========================================
// PRINT FINAL CALIBRATION CONSTANTS
// ==========================================

void printCalibration() {

  if (!calculateCalibration()) {
    return;
  }

  Serial.println();
  Serial.println("=== CALIBRATION RESULTS ===");

  Serial.print("Empty reading: ");
  Serial.println(emptyReading);

  Serial.print("Full reading: ");
  Serial.println(fullReading);

  Serial.print("Raw units per mL: ");
  Serial.println(rawPerML, 6);

  Serial.println();
  Serial.println("Copy into Config.h:");
  Serial.println();

  Serial.print("constexpr long EMPTY_READING = ");
  Serial.print(emptyReading);
  Serial.println(";");

  Serial.print("constexpr long FULL_READING = ");
  Serial.print(fullReading);
  Serial.println(";");

  Serial.print("constexpr float MAX_VOLUME_ML = ");
  Serial.print(CAPACITY_ML, 2);
  Serial.println("f;");

  Serial.println();
  Serial.println("===========================");
}

// ==========================================
// TEST CURRENT WATER VOLUME
// ==========================================

void testVolume() {

  if (!calculateCalibration()) {
    return;
  }

  Measurement measurement;

  if (!collectMeasurement(measurement)) {
    return;
  }

  printMeasurement(measurement);

  float estimatedVolume =
      rawToVolume(measurement.average);

  float noiseML =
      measurement.range / fabsf(rawPerML);

  Serial.print("Estimated water volume: ");
  Serial.print(estimatedVolume, 2);
  Serial.println(" mL");

  Serial.print("Measurement variation: ");
  Serial.print(noiseML, 2);
  Serial.println(" mL");

  // Do not clamp during calibration.
  // Negative readings help diagnose errors.
}

// ==========================================
// RAW MEASUREMENT
// ==========================================

void measureRaw() {

  Measurement measurement;

  if (collectMeasurement(measurement)) {

    printMeasurement(measurement);
  }
}

// ==========================================
// HELP MENU
// ==========================================

void printHelp() {

  Serial.println();
  Serial.println("=== CALIBRATION COMMANDS ===");

  Serial.println("raw       - Collect raw measurements");
  Serial.println("empty     - Record empty bottle");
  Serial.println("full      - Record full bottle");
  Serial.println("calculate - Generate calibration constants");
  Serial.println("test      - Estimate current water volume");
  Serial.println("help      - Show commands");

  Serial.println("============================");
}

// ==========================================
// PROCESS COMMANDS
// ==========================================

void processCommand(String command) {

  command.trim();
  command.toLowerCase();

  if (command == "raw") {

    measureRaw();

  } else if (command == "empty") {

    recordEmpty();

  } else if (command == "full") {

    recordFull();

  } else if (command == "calculate") {

    printCalibration();

  } else if (command == "test") {

    testVolume();

  } else if (command == "help") {

    printHelp();

  } else {

    Serial.println("[ERROR] Unknown command.");
  }
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  delay(1500);

  scale.begin(HX_DOUT, HX_CLK);

  Serial.println();
  Serial.println("HYDRATION HOMIE CALIBRATION");

  if (!scale.wait_ready_timeout(3000)) {

    Serial.println("[ERROR] HX711 not detected.");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("[HX711] Connected.");

  // Allow sensor to settle
  delay(3000);

  printHelp();
}

// ==========================================
// LOOP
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

  delay(1);
}
