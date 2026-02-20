/*
 * ============================================
 * VITAL LINK - NodeMCU with MAX30100
 * ============================================
 * 
 * Reads SpO2 and Heart Rate from MAX30100 sensor
 * and sends data to Vital Link server.
 * 
 * Hardware: NodeMCU ESP8266 + MAX30100
 * Wiring:
 *   MAX30100 VIN  -> 3.3V
 *   MAX30100 GND  -> GND
 *   MAX30100 SDA  -> D2
 *   MAX30100 SCL  -> D1
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <Wire.h>

// ============================================
// WIFI CONFIGURATION - CHANGE THESE!
// ============================================
const char* ssid = "realme";
const char* password = "12345678";

// ============================================
// SERVER CONFIGURATION
// ============================================
const char* serverURL = "https://vitallink-tyc6.onrender.com/api/vitals";

// ============================================
// MAX30100 SENSOR
// ============================================
#define MAX30100_ADDR 0x57

unsigned long lastBeatTime = 0;
unsigned long lastPrintTime = 0;
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 3000;  // Send data every 3 seconds

float bpm = 0;
float spo2 = 0;

float irAvg = 0;
float irPrev = 0;

bool fingerPresent = false;

// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("============================================");
  Serial.println("   VITAL LINK - NodeMCU MAX30100 Sensor");
  Serial.println("============================================");

  // Initialize I2C for NodeMCU
  Wire.begin(D2, D1);   // SDA, SCL
  delay(100);

  // Initialize MAX30100
  initMAX30100();
  Serial.println("MAX30100 Ready");

  // Connect to WiFi
  connectWiFi();

  Serial.println("============================================");
  Serial.println("Place your finger on the sensor...");
  Serial.println("============================================");
}

// ============================================
// MAIN LOOP
// ============================================
void loop() {

  long ir, red;
  readMAX30100(ir, red);

  // Moving average baseline
  irAvg = 0.95 * irAvg + 0.05 * ir;

  // ---- Finger detection ----
  if (irAvg < 2000) {
    if (fingerPresent) {
      Serial.println("Place finger on sensor");
      fingerPresent = false;
    }
    bpm = 0;
    spo2 = 0;
    delay(300);
    return;
  }
  fingerPresent = true;

  // ---- Heartbeat detection ----
  detectBeat(ir);

  // ---- SpO2 calculation ----
  if (bpm > 35) {
    spo2 = computeSpO2(ir, red);
  }

  // ---- Print every 2 seconds ----
  if (millis() - lastPrintTime > 2000) {

    if (bpm > 35) {
      Serial.print("Heart Rate: ");
      Serial.print(bpm, 1);
      Serial.print(" BPM | SpO2: ");
      Serial.print(spo2, 1);
      Serial.println(" %");
    } else {
      Serial.println("Measuring...");
    }

    lastPrintTime = millis();
  }

  // ---- Send data to server every 3 seconds ----
  if (millis() - lastSendTime >= sendInterval) {
    if (bpm > 35 && spo2 > 0) {
      sendVitalsToServer((int)spo2, (int)bpm);
    }
    lastSendTime = millis();
  }

  delay(25); // ~40 Hz
}

// ============================================
// SEND VITALS TO SERVER
// ============================================
void sendVitalsToServer(int spo2Value, int bpmValue) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected - reconnecting...");
    connectWiFi();
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();  // Skip certificate verification for HTTPS
  
  HTTPClient http;

  // Build URL with query parameters
  String url = String(serverURL) + "?spo2=" + String(spo2Value) + "&bpm=" + String(bpmValue);

  Serial.println("--------------------------------------------");
  Serial.print("Sending to: ");
  Serial.println(url);

  http.begin(client, url);
  
  int httpCode = http.GET();

  if (httpCode > 0) {
    Serial.print("Response code: ");
    Serial.println(httpCode);
    
    if (httpCode == HTTP_CODE_OK) {
      String response = http.getString();
      Serial.print("Response: ");
      Serial.println(response);
      Serial.println("Data sent successfully!");
    }
  } else {
    Serial.print("Error: ");
    Serial.println(http.errorToString(httpCode));
  }

  http.end();
  Serial.println("--------------------------------------------");
}

// ============================================
// CONNECT TO WIFI
// ============================================
void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
  }
}

// ============================================
// MAX30100 FUNCTIONS
// ============================================
void initMAX30100() {
  writeReg(0x06, 0x03);  // SpO2 + HR mode
  writeReg(0x07, 0x27);  // 100Hz sample rate
  writeReg(0x09, 0x24);  // LED current
}

void readMAX30100(long &ir, long &red) {
  Wire.beginTransmission(MAX30100_ADDR);
  Wire.write(0x05);
  Wire.endTransmission();

  Wire.requestFrom(MAX30100_ADDR, 4);

  ir  = ((long)Wire.read() << 8) | Wire.read();
  red = ((long)Wire.read() << 8) | Wire.read();
}

void detectBeat(long ir) {
  float signal = ir - irAvg;

  if (signal > 100 && irPrev <= 100) {
    unsigned long now = millis();

    if (lastBeatTime > 0) {
      float newBpm = 60000.0 / (now - lastBeatTime);
      bpm = (bpm == 0) ? newBpm : (0.7 * bpm + 0.3 * newBpm);
    }
    lastBeatTime = now;
  }
  irPrev = signal;
}

float computeSpO2(long ir, long red) {
  float ratio = (float)red / (float)ir;
  float val = 110.0 - (25.0 * ratio);

  if (val > 100) val = 100;
  if (val < 90)  val = 90;

  return val;
}

void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MAX30100_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}
