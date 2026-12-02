
#include <WiFi.h>
#include <HTTPClient.h>

// ==========================================
// WIFI CONFIGURATION
// ==========================================

const char* WIFI_SSID = "ArnavKarnikPhone";
const char* WIFI_PASSWORD = "passyword1281";

const char* BACKEND_URL =
    "http://10.201.39.193:8000/";

// ==========================================
// CONNECT TO WIFI
// ==========================================

bool connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");

    if (millis() - startTime > 20000) {
      Serial.println();
      Serial.println("WiFi connection timed out.");
      return false;
    }
  }

  Serial.println();
  Serial.println("WiFi connected!");

  Serial.print("ESP32 IP address: ");
  Serial.println(WiFi.localIP());

  return true;
}

// ==========================================
// TEST BACKEND CONNECTION
// ==========================================

void testBackend() {

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected.");
    return;
  }

  HTTPClient http;

  http.begin(BACKEND_URL);
  http.setConnectTimeout(3000);
  http.setTimeout(3000);

  int responseCode = http.GET();

  Serial.print("HTTP response code: ");
  Serial.println(responseCode);

  if (responseCode > 0) {

    Serial.print("Backend response: ");
    Serial.println(http.getString());

  } else {

    Serial.print("Request failed: ");
    Serial.println(http.errorToString(responseCode));
  }

  http.end();
}

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println("========================");
  Serial.println("HYDRATION HOMIE WIFI TEST");
  Serial.println("========================");

  connectWiFi();
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  } else {
    testBackend();
  }

  delay(5000);
}
