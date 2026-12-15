/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  FULL DEVICE + WiFi: DHT11 + LEDs + buzzer + fan, and POSTs readings
  to the web dashboard over WiFi.

  >>> FILL IN THESE 3 THINGS before uploading: <<<
     WIFI_SSID   - your WiFi name  (must be 2.4 GHz - ESP32 can't use 5 GHz)
     WIFI_PASS   - your WiFi password
     SERVER_URL  - http://<YOUR-LAPTOP-IP>:3000/api/readings
                   Find the laptop IP: open PowerShell, run  ipconfig
                   use the "IPv4 Address" (e.g. 192.168.1.5). NOT localhost -
                   the ESP32 must reach the laptop by its real network IP, and
                   both must be on the SAME WiFi.

  Keep the backend running (npm start) and allow Node through the
  Windows firewall if it asks. Wiring is unchanged from ragi_full_local_fan.
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

// ====== EDIT THESE ======
const char* WIFI_SSID  = "YOUR_WIFI_NAME";
const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "http://10.115.72.24:3000/api/readings";  // <-- laptop IP on the hotspot
const char* DEVICE_ID  = "esp32-1";
const char* DEVICE_NAME = "Ragi store";
// ========================

#define DHTPIN     4
#define DHTTYPE    DHT11
#define GREEN_LED  25
#define YELLOW_LED 26
#define RED_LED    27
#define BUZZER_A   13
#define BUZZER_B   14
#define FAN_PIN    33

const int TONE_FREQ = 2730;
const float HUM_WARN    = 60.0;
const float HUM_DANGER  = 70.0;
const float TEMP_WARN   = 35.0;
const float TEMP_DANGER = 40.0;

DHT dht(DHTPIN, DHTTYPE);
enum Status { SAFE = 0, WARNING = 1, DANGER = 2 };
float lastHum = NAN, lastTemp = NAN;
Status status = SAFE;
bool fanOn = false;

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;
unsigned long lastPost = 0;
const unsigned long POST_INTERVAL = 5000;   // send to dashboard every 5s

Status levelFromHum(float h)  { if (h >= HUM_DANGER)  return DANGER; if (h >= HUM_WARN)  return WARNING; return SAFE; }
Status levelFromTemp(float t) { if (t >= TEMP_DANGER) return DANGER; if (t >= TEMP_WARN) return WARNING; return SAFE; }
Status worst(Status a, Status b) { return (a > b) ? a : b; }
const char* statusName(Status s){ switch(s){case SAFE:return "SAFE";case WARNING:return "WARNING";default:return "DANGER";} }

void setLeds(Status s) {
  digitalWrite(GREEN_LED,  s == SAFE    ? HIGH : LOW);
  digitalWrite(YELLOW_LED, s == WARNING ? HIGH : LOW);
  digitalWrite(RED_LED,    s == DANGER  ? HIGH : LOW);
}
void beepDiff(int freqHz, int durationMs) {
  long hp = 500000L / freqHz;
  long cycles = (long)durationMs * 1000L / (hp * 2);
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_A, HIGH); digitalWrite(BUZZER_B, LOW); delayMicroseconds(hp);
    digitalWrite(BUZZER_A, LOW);  digitalWrite(BUZZER_B, HIGH); delayMicroseconds(hp);
  }
  digitalWrite(BUZZER_A, LOW); digitalWrite(BUZZER_B, LOW);
}

void connectWiFi() {
  Serial.print("Connecting to WiFi '"); Serial.print(WIFI_SSID); Serial.print("' ");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(" connected! IP: "); Serial.println(WiFi.localIP());
  } else {
    Serial.println(" FAILED (device still works locally; will keep retrying).");
  }
}

void postReading() {
  if (WiFi.status() != WL_CONNECTED || isnan(lastHum) || isnan(lastTemp)) return;
  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  String payload = String("{\"deviceId\":\"") + DEVICE_ID +
    "\",\"name\":\"" + DEVICE_NAME +
    "\",\"humidity\":" + String(lastHum, 1) +
    ",\"tempC\":" + String(lastTemp, 1) +
    ",\"status\":\"" + statusName(status) +
    "\",\"fanOn\":" + (fanOn ? "true" : "false") + "}";
  int code = http.POST(payload);
  Serial.print("POST -> "); Serial.print(code); Serial.print("  "); Serial.println(payload);
  http.end();
}

void setup() {
  Serial.begin(115200); delay(500); Serial.println();
  Serial.println("Ragi Monitor - WiFi version starting...");
  pinMode(GREEN_LED,OUTPUT); pinMode(YELLOW_LED,OUTPUT); pinMode(RED_LED,OUTPUT);
  pinMode(BUZZER_A,OUTPUT); pinMode(BUZZER_B,OUTPUT); pinMode(FAN_PIN,OUTPUT);
  digitalWrite(BUZZER_A,LOW); digitalWrite(BUZZER_B,LOW); digitalWrite(FAN_PIN,LOW);
  setLeds(SAFE);
  dht.begin();
  connectWiFi();
}

void loop() {
  unsigned long now = millis();

  // 1) Read sensor + update status/fan every ~2s
  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (isnan(h) || isnan(t)) {
      Serial.println("Read failed - keeping last good value");
    } else {
      lastHum = h; lastTemp = t;
      status = worst(levelFromHum(h), levelFromTemp(t));
      setLeds(status);
      if (h >= HUM_DANGER)   fanOn = true;
      else if (h < HUM_WARN) fanOn = false;
      digitalWrite(FAN_PIN, fanOn ? HIGH : LOW);
      Serial.print("H="); Serial.print(h,1); Serial.print("% T="); Serial.print(t,1);
      Serial.print("C  "); Serial.print(statusName(status));
      Serial.print(" fan="); Serial.println(fanOn ? "ON" : "off");
    }
  }

  // 2) Send to the dashboard every ~5s
  if (now - lastPost >= POST_INTERVAL) {
    lastPost = now;
    postReading();
  }

  // 3) Buzzer beeps in DANGER
  if (status == DANGER) { beepDiff(TONE_FREQ, 200); delay(150); }
  else { delay(20); }
}
