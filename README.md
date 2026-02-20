# Vital Link - API Documentation

A simple hospital vitals monitoring dashboard that receives SpO2 and Heart Rate data from ESP32.

---

## Base URL

```
http://localhost:3000
```

---

## Routes

### 1. Dashboard (Home Page)

| Property | Value |
|----------|-------|
| **URL** | `/` |
| **Method** | `GET` |
| **Description** | Displays the vitals dashboard with current SpO2 and BPM values |

**Usage:**
```
Open in browser: http://localhost:3000
```

---

### 2. Update Vitals (ESP32 → Server)

| Property | Value |
|----------|-------|
| **URL** | `/api/vitals` |
| **Method** | `GET` |
| **Description** | Receives vitals data from ESP32 and updates the dashboard |

**Query Parameters:**

| Parameter | Type | Required | Description |
|-----------|------|----------|-------------|
| `spo2` | Number | Yes | Blood oxygen level (0-100) |
| `bpm` | Number | Yes | Heart rate in beats per minute |

**Example Request:**
```
GET http://localhost:3000/api/vitals?spo2=98&bpm=75
```

**Example Response:**
```json
{
  "status": "success"
}
```

**ESP32 Arduino Code Example:**
```cpp
#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverURL = "http://YOUR_SERVER_IP:3000/api/vitals";

void sendVitals(int spo2, int bpm) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    
    String url = String(serverURL) + "?spo2=" + String(spo2) + "&bpm=" + String(bpm);
    
    http.begin(url);
    int httpCode = http.GET();
    
    if (httpCode > 0) {
      Serial.println("Data sent successfully");
    }
    
    http.end();
  }
}
```

---

### 3. Test Route (Generate Random Data)

| Property | Value |
|----------|-------|
| **URL** | `/test` |
| **Method** | `GET` |
| **Description** | Generates random vitals for testing (SpO2: 94-100, BPM: 60-100) |

**Example Request:**
```
GET http://localhost:3000/test
```

**Example Response:**
```json
{
  "status": "success",
  "vitals": {
    "spo2": 97,
    "bpm": 72,
    "updatedAt": "2/20/2026, 3:00:00 PM"
  }
}
```

---

## Quick Test Commands

**Using curl:**
```bash
# Update vitals
curl "http://localhost:3000/api/vitals?spo2=98&bpm=75"

# Generate random vitals
curl "http://localhost:3000/test"
```

**Using PowerShell:**
```powershell
# Update vitals
Invoke-WebRequest "http://localhost:3000/api/vitals?spo2=98&bpm=75"

# Generate random vitals
Invoke-WebRequest "http://localhost:3000/test"
```

**Using Browser:**
```
http://localhost:3000/api/vitals?spo2=98&bpm=75
http://localhost:3000/test
```

---

## Running the Server

```bash
npm install
npm start
```

Server runs on port 3000 (or PORT environment variable for deployment).

---

## Deployment (Render)

1. Push code to GitHub
2. Create new Web Service on Render
3. Connect your repository
4. Set Build Command: `npm install`
5. Set Start Command: `npm start`
6. Deploy!

Your ESP32 URL will be: `https://your-app.onrender.com/api/vitals?spo2=98&bpm=75`
