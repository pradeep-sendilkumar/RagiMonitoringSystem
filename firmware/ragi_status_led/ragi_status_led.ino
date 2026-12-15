/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  STEP 3 of hardware bring-up: DHT11 + status logic + RED status LED.

  The red LED now reacts to the sensor:
     SAFE    -> LED off
     WARNING -> LED slow blink
     DANGER  -> LED solid on
  (green = SAFE and yellow = WARNING will be added once you have
   more resistors; red stays the DANGER light.)

  Wiring (both connected now):
     DHT11 VCC -> 3V3 | DHT11 DATA -> GPIO 4 | DHT11 GND -> GND
     Red LED: GPIO 27 -> resistor -> LED long leg(+); LED short leg(-) -> GND

  NOTE: the thresholds below are PLACEHOLDERS for testing the system,
  not validated storage figures. We will confirm proper ragi values
  later in docs/THRESHOLDS.md. Humidity is the main driver; the
  temperature limits are set high so normal room temp stays SAFE and
  you can demo by breathing on the sensor to push humidity up.
*/

#include "DHT.h"

#define DHTPIN   4
#define DHTTYPE  DHT11
#define RED_LED  27

// --- threshold placeholders (validate later) ---
const float HUM_WARN    = 60.0;   // %RH
const float HUM_DANGER  = 70.0;
const float TEMP_WARN   = 35.0;   // C (set high on purpose for the demo)
const float TEMP_DANGER = 40.0;

DHT dht(DHTPIN, DHTTYPE);

enum Status { SAFE = 0, WARNING = 1, DANGER = 2 };

float  lastHum = NAN, lastTemp = NAN;
Status status = SAFE;

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;   // DHT11: ~2s between reads

unsigned long lastBlink = 0;
bool blinkOn = false;
const unsigned long BLINK_INTERVAL = 400;   // warning blink speed

Status levelFromHum(float h)  { if (h >= HUM_DANGER)  return DANGER; if (h >= HUM_WARN)  return WARNING; return SAFE; }
Status levelFromTemp(float t) { if (t >= TEMP_DANGER) return DANGER; if (t >= TEMP_WARN) return WARNING; return SAFE; }
Status worst(Status a, Status b) { return (a > b) ? a : b; }

const char* statusName(Status s) {
  switch (s) { case SAFE: return "SAFE"; case WARNING: return "WARNING"; default: return "DANGER"; }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Ragi Monitor - status LED starting...");
  pinMode(RED_LED, OUTPUT);
  digitalWrite(RED_LED, LOW);
  dht.begin();
}

void loop() {
  unsigned long now = millis();

  // 1) Read the sensor every ~2 seconds
  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (isnan(h) || isnan(t)) {
      Serial.println("Read failed - keeping last good value");
    } else {
      lastHum = h;
      lastTemp = t;
      status = worst(levelFromHum(h), levelFromTemp(t));
      Serial.print("Humidity: "); Serial.print(h, 1);
      Serial.print(" %   Temp: "); Serial.print(t, 1);
      Serial.print(" C   ->   STATUS: "); Serial.println(statusName(status));
    }
  }

  // 2) Drive the red LED from the current status (runs continuously)
  if (status == DANGER) {
    digitalWrite(RED_LED, HIGH);                 // solid on
  } else if (status == WARNING) {
    if (now - lastBlink >= BLINK_INTERVAL) {     // slow blink
      lastBlink = now;
      blinkOn = !blinkOn;
      digitalWrite(RED_LED, blinkOn ? HIGH : LOW);
    }
  } else {
    digitalWrite(RED_LED, LOW);                  // SAFE: off
  }

  delay(20);
}
