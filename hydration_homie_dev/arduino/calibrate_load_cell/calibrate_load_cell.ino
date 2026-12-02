
#include "HX711.h"

#define HX_DOUT 2
#define HX_CLK 3

HX711 scale;

const int NUM_SAMPLES = 30;

void setup() {
  Serial.begin(115200);
  delay(1500);

  scale.begin(HX_DOUT, HX_CLK);

  Serial.println("=== LOAD CELL REPEATABILITY TEST ===");

  if (!scale.wait_ready_timeout(3000)) {
    Serial.println("HX711 not detected.");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("HX711 connected.");
}

void loop() {

  long minReading = 2147483647L;
  long maxReading = -2147483647L;

  int64_t sum = 0;
  int count = 0;

  for (int i = 0; i < NUM_SAMPLES; i++) {

    if (!scale.wait_ready_timeout(1000)) {
      Serial.println("HX711 timeout.");
      return;
    }

    long raw = scale.read();

    sum += raw;
    count++;

    if (raw < minReading) {
      minReading = raw;
    }

    if (raw > maxReading) {
      maxReading = raw;
    }
  }

  float average = (float)sum / count;

  Serial.println("----------------------------");

  Serial.print("Average: ");
  Serial.println(average, 0);

  Serial.print("Minimum: ");
  Serial.println(minReading);

  Serial.print("Maximum: ");
  Serial.println(maxReading);

  Serial.print("Range: ");
  Serial.println(maxReading - minReading);

  delay(1000);
}
