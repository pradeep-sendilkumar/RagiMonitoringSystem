/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  STEP 3b of hardware bring-up: DHT11 + status logic + 3 status LEDs.

  One LED lights per state:
     SAFE    -> GREEN  on
     WARNING -> YELLOW on
     DANGER  -> RED    on

  Wiring (each LED needs its own resistor; all short legs to GND):
     DHT11 VCC -> 3V3 | DHT11 DATA -> GPIO 4 | DHT11 GND -> GND
     GREEN  LED: GPIO 25 -> resistor -> LED(+); LED(-) -> GND
     YELLOW LED: GPIO 26 -> resistor -> LED(+); LED(-) -> GND
     RED    LED: GPIO 27 -> resistor -> LED(+); LED(-) -> GND

  Thresholds below are PLACEHOLDERS for testing, not validated ragi
  storage figures (we confirm those later in docs/THRESHOLDS.md).
  Humidity is the main driver; temp limits are high so room temp
  stays SAFE and you can demo by breathing on the sensor.
*/

#include "DHT.h"

#define DHTPIN     4
#define DHTTYPE    DHT11
#define GREEN_LED  25
#define YELLOW_LED 26
#define RED_LED    27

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

Status levelFromHum(float h)  { if (h >= HUM_DANGER)  return DANGER; if (h >= HUM_WARN)  return WARNING; return SAFE; }
Status levelFromTemp(float t) { if (t >= TEMP_DANGER) return DANGER; if (t >= TEMP_WARN) return WARNING; return SAFE; }
Status worst(Status a, Status b) { return (a > b) ? a : b; }

const char* statusName(Status s) {
  switch (s) { case SAFE: return "SAFE"; case WARNING: return "WARNING"; default: return "DANGER"; }
}

// Light exactly one LED for the current status.
void setLeds(Status s) {
  digitalWrite(GREEN_LED,  s == SAFE    ? HIGH : LOW);
  digitalWrite(YELLOW_LED, s == WARNING ? HIGH : LOW);
  digitalWrite(RED_LED,    s == DANGER  ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Ragi Monitor - 3-LED status starting...");
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED,    OUTPUT);
  setLeds(SAFE);
  dht.begin();
}

void loop() {
  unsigned long now = millis();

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
      setLeds(status);
      Serial.print("Humidity: "); Serial.print(h, 1);
      Serial.print(" %   Temp: "); Serial.print(t, 1);
      Serial.print(" C   ->   STATUS: "); Serial.println(statusName(status));
    }
  }

  delay(20);
}
