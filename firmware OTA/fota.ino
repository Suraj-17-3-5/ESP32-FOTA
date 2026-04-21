#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Update.h>


#define TRIG 5
#define ECHO 18


const char* ssid = "WiFi_name";
const char* password = "Aryan123";

// 🔹 Version
String currentVersion = "5.0";

// 🔹 OTA URLs
const char* versionURL = "https://raw.githubusercontent.com/username/ESP32-FOTA/main/version.txt";
const char* firmwareURL = "https://raw.githubusercontent.com/username/ESP32-FOTA/main/firmware.bin";

// 🔹 Firebase
const char* firebaseHost = "https://db_id-default-rtdb.asia-southeast1.firebasedatabase.app/data.json";


// ================= ULTRASONIC =================
float getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);
  float distance = duration * 0.034 / 2;

  return distance;
}


// FIREBASE 
void sendToFirebase(float distance) {

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  if (https.begin(client, firebaseHost)) {

    https.addHeader("Content-Type", "application/json");

    String data = "{\"distance\":" + String(distance) + "}";

    
    int httpCode = https.POST(data);

    Serial.println("Firebase HTTP Code: " + String(httpCode));

    https.end();
  }
}


// OTA 
void performOTA() {
  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  Serial.println("Downloading firmware...");

  if (https.begin(client, firmwareURL)) {

    int httpCode = https.GET();
    Serial.println("HTTP Code: " + String(httpCode));

    if (httpCode == HTTP_CODE_OK) {

      int contentLength = https.getSize();
      Serial.println("Content Length: " + String(contentLength));

      if (contentLength <= 0) return;

      if (!Update.begin(contentLength)) {
        Serial.println("Not enough space");
        return;
      }

      WiFiClient& stream = https.getStream();

      size_t written = 0;
      uint8_t buff[128];

      while (https.connected() && written < contentLength) {
        size_t len = stream.readBytes(buff, sizeof(buff));

        if (len > 0) {
          Update.write(buff, len);
          written += len;
          Serial.print(".");
        }
      }

      Serial.println();

      if (Update.end() && Update.isFinished()) {
        Serial.println("OTA Complete!");
        delay(2000);
        ESP.restart();
      } else {
        Serial.println("OTA Failed");
      }
    }

    https.end();
  }
}


// VERSION CHECK
bool checkForUpdate() {

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient https;

  Serial.println("Checking version...");

  if (https.begin(client, versionURL)) {

    int httpCode = https.GET();

    if (httpCode == HTTP_CODE_OK) {

      String latest = https.getString();
      latest.trim();

      Serial.println("Latest: " + latest);
      Serial.println("Current: " + currentVersion);

      https.end();
      return latest != currentVersion;
    }
  }

  return false;
}


// SETUP 
void setup() {

  Serial.begin(115200);
  delay(1000);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  Serial.println("Booting...");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ Connected");

  if (checkForUpdate()) {
    performOTA();
  }
}


// LOOP 
unsigned long lastSend = 0;
unsigned long lastOTA = 0;

void loop() {

  // Send distance every 1 minute
  if (millis() - lastSend > 60000) {
    lastSend = millis();

    float dist = getDistance();

    Serial.println("Distance: " + String(dist));

    sendToFirebase(dist);
  }

  // OTA check every 30 sec
  if (millis() - lastOTA > 30000) {
    lastOTA = millis();

    Serial.println("Checking OTA...");
    if (checkForUpdate()) {
      performOTA();
    }
  }
}
