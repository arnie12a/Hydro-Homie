
#include <HX711.h>
#include <math.h>

#define HX711_DOUT 2
#define HX711_SCK 3

HX711 scale;

float calibrationFactor = 1.0f;
bool calibrated = false;

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("HYDRATION HOMIE - CALIBRATION");

  scale.begin(HX711_DOUT, HX711_SCK);

  if (!scale.wait_ready_timeout(3000)) {
    Serial.println("ERROR: HX711 not detected");
    return;
  }

  // Initially use raw units
  scale.set_scale(1.0f);

  Serial.println("Remove all weight.");
  Serial.println("Taring in 3 seconds...");
  delay(3000);

  scale.tare(20);

  Serial.println("Scale zeroed.");
  Serial.println("Place a known weight on the scale.");
  Serial.println("Enter the weight in grams.");
}

void loop() {
  if (!scale.wait_ready_timeout(1000)) {
    Serial.println("HX711 not responding");
    delay(500);
    return;
  }

  if (Serial.available()) {
    float knownWeight = Serial.parseFloat();

    while (Serial.available()) {
      Serial.read();
    }

    if (knownWeight > 0) {
      // Read difference from tare in raw units
      scale.set_scale(1.0f);
      float rawDifference = scale.get_value(15);

      calibrationFactor = rawDifference / knownWeight;

      if (fabs(calibrationFactor) < 0.001f) {
        Serial.println("Calibration failed");
        return;
      }

      scale.set_scale(calibrationFactor);
      calibrated = true;

      Serial.print("CALIBRATION FACTOR: ");
      Serial.println(calibrationFactor, 5);
    }
  }

  if (calibrated) {
    Serial.print("Weight: ");
    Serial.print(scale.get_units(5), 2);
    Serial.println(" g");
  } else {
    Serial.print("Raw difference: ");
    Serial.println(scale.get_value(5));
  }

  delay(500);
}
