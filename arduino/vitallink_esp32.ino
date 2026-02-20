/*
 * ============================================
 * VITAL LINK - ESP32/NodeMCU with MAX30105
 * ============================================
 * 
 * This code reads SpO2 and Heart Rate (BPM) from MAX30105 sensor
 * and sends data to the Vital Link server.
 * 
 * Hardware Connections (MAX30105 to ESP32/NodeMCU):
 * -------------------------------------------------
 * MAX30105    ->    ESP32/NodeMCU
 * VIN         ->    3.3V
 * GND         ->    GND
 * SDA         ->    GPIO 21 (ESP32) / D2 (NodeMCU)
 * SCL         ->    GPIO 22 (ESP32) / D1 (NodeMCU)
 * 
 * Required Libraries (Install via Arduino Library Manager):
 * - SparkFun MAX3010x Pulse and Proximity Sensor Library
 * - WiFi (built-in for ESP32)
 * - ESP8266WiFi (for NodeMCU)
 * - HTTPClient
 * 
 */

// ============================================
// SELECT YOUR BOARD (uncomment one)
// ============================================
#define ESP32_BOARD
// #define NODEMCU_BOARD

// ============================================
// INCLUDES
// ============================================
#ifdef ESP32_BOARD
  #include <WiFi.h>
#else
  #include <ESP8266WiFi.h>
#endif

#include <HTTPClient.h>
#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"

// ============================================
// WIFI CONFIGURATION - CHANGE THESE!
// ============================================
const char* ssid = "realme";           // Your WiFi name
const char* password = "12345678";    // Your WiFi password

// ============================================
// SERVER CONFIGURATION
// ============================================
const char* serverURL = "https://vitallink-tyc6.onrender.com/api/vitals";

// ============================================
// SENSOR SETUP
// ============================================
MAX30105 particleSensor;

// Variables for heart rate calculation
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;

// Variables for SpO2 calculation
uint32_t irBuffer[100];
uint32_t redBuffer[100];
int32_t spo2;
int8_t validSPO2;
int32_t heartRate;
int8_t validHeartRate;

// Timing
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 3000;  // Send data every 3 seconds

// ============================================
// SETUP
// ============================================
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("============================================");
  Serial.println("   VITAL LINK - ESP32 MAX30105 Sensor");
  Serial.println("============================================");

  // Initialize I2C
  #ifdef ESP32_BOARD
    Wire.begin(21, 22);  // SDA, SCL for ESP32
  #else
    Wire.begin(D2, D1);  // SDA, SCL for NodeMCU
  #endif

  // Initialize MAX30105 sensor
  Serial.print("Initializing MAX30105 sensor...");
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println(" FAILED!");
    Serial.println("MAX30105 not found. Check wiring.");
    while (1);
  }
  Serial.println(" SUCCESS!");

  // Configure sensor
  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);   // Turn Red LED to low
  particleSensor.setPulseAmplitudeGreen(0);    // Turn off Green LED
  particleSensor.setPulseAmplitudeIR(0x1F);    // IR LED for SpO2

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
  // Read sensor data
  readSensorData();

  // Send data to server every 3 seconds
  if (millis() - lastSendTime >= sendInterval) {
    if (beatAvg > 0 && spo2 > 0) {
      sendVitalsToServer(spo2, beatAvg);
    } else {
      Serial.println("No valid reading - place finger on sensor");
    }
    lastSendTime = millis();
  }
}

// ============================================
// READ SENSOR DATA
// ============================================
void readSensorData() {
  long irValue = particleSensor.getIR();

  // Check if finger is placed on sensor
  if (irValue < 50000) {
    Serial.println("No finger detected");
    beatAvg = 0;
    spo2 = 0;
    return;
  }

  // Check for beat
  if (checkForBeat(irValue) == true) {
    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;

      // Calculate average BPM
      beatAvg = 0;
      for (byte x = 0; x < RATE_SIZE; x++) {
        beatAvg += rates[x];
      }
      beatAvg /= RATE_SIZE;
    }
  }

  // Read SpO2 (simplified calculation)
  // For accurate SpO2, use the full algorithm with 100 samples
  uint32_t red = particleSensor.getRed();
  uint32_t ir = particleSensor.getIR();
  
  // Simple SpO2 estimation (for demo purposes)
  // Real SpO2 requires calibration and proper algorithm
  if (ir > 50000 && red > 50000) {
    float ratio = (float)red / (float)ir;
    // Simplified SpO2 formula (approximate)
    spo2 = 110 - 25 * ratio;
    if (spo2 > 100) spo2 = 100;
    if (spo2 < 0) spo2 = 0;
  }

  // Print readings
  Serial.print("IR: ");
  Serial.print(irValue);
  Serial.print(" | BPM: ");
  Serial.print(beatAvg);
  Serial.print(" | SpO2: ");
  Serial.print(spo2);
  Serial.println("%");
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

  HTTPClient http;

  // Build URL with query parameters
  String url = String(serverURL) + "?spo2=" + String(spo2Value) + "&bpm=" + String(bpmValue);

  Serial.println("--------------------------------------------");
  Serial.print("Sending to: ");
  Serial.println(url);

  http.begin(url);
  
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
