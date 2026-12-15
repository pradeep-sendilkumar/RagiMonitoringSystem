/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  FULL LOCAL DEVICE: DHT11 + 3 status LEDs + passive buzzer.

  Buzzer uses the "push-pull" two-pin drive (no transistor needed):
  the buzzer is connected BETWEEN GPIO 13 and GPIO 14, driven in
  opposite phase, which doubles the voltage swing for more volume.

  Behaviour:
     SAFE    -> GREEN  on,  buzzer silent
     WARNING -> YELLOW on,  buzzer silent
     DANGER  -> RED    on,  buzzer BEEPS

  Wiring:
     DHT11 VCC -> 3V3 | DHT11 DATA -> GPIO 4 | DHT11 GND -> GND
     GREEN  LED: GPIO 25 -> resistor -> LED(+); LED(-) -> GND
     YELLOW LED: GPIO 26 -> resistor -> LED(+); LED(-) -> GND
     RED    LED: GPIO 27 -> resistor -> LED(+); LED(-) -> GND
     Passive buzzer: leg1 -> GPIO 13 ;  leg2 -> GPIO 14   (NOT to GND)

  TONE_FREQ: set this to whichever frequency was LOUDEST in the sweep
  test (default 2730 Hz). Thresholds are placeholders to validate later.
*/

#include "DHT.h"

#define DHTPIN     4
#define DHTTYPE    DHT11
#define GREEN_LED  25
#define YELLOW_LED 26
#define RED_LED    27
#define BUZZER_A   13
#define BUZZER_B   14

const int TONE_FREQ = 2730;   // <-- change to your loudest frequency

// --- threshold placeholders (validate later) ---
const float HUM_WARN    = 60.0;   // %RH
const float HUM_DANGER  = 70.0;
const float TEMP_WARN   = 35.0;   // C
const float TEMP_DANGER = 40.0;

DHT dht(DHTPIN, DHTTYPE);

enum Status { SAFE = 0, WARNING = 1, DANGER = 2 };

float  lastHum = NAN, lastTemp = NAN;
Status status = SAFE;

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;

Status levelFromHum(float h)  { if (h >= HUM_DANGER)  return DANGER; if (h >= HUM_WARN)  return WARNING; return SAFE; }
Status levelFromTemp(float t) { if (t >= TEMP_DANGER) return DANGER; if (t >= TEMP_WARN) return WARNING; return SAFE; }
Status worst(Status a, Status b) { return (a > b) ? a : b; }

const char* statusName(Status s) {
  switch (s) { case SAFE: return "SAFE"; case WARNING: return "WARNING"; default: return "DANGER"; }
}

void setLeds(Status s) {
  digitalWrite(GREEN_LED,  s == SAFE    ? HIGH : LOW);
  digitalWrite(YELLOW_LED, s == WARNING ? HIGH : LOW);
  digitalWrite(RED_LED,    s == DANGER  ? HIGH : LOW);
}

// Push-pull tone across GPIO 13 and 14 (louder on 3.3V, no transistor).
void beepDiff(int freqHz, int durationMs) {
  long halfPeriodUs = 500000L / freqHz;
  long cycles = (long)durationMs * 1000L / (halfPeriodUs * 2);
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_A, HIGH);
    digitalWrite(BUZZER_B, LOW);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER_A, LOW);
    digitalWrite(BUZZER_B, HIGH);
    delayMicroseconds(halfPeriodUs);
  }
  digitalWrite(BUZZER_A, LOW);
  digitalWrite(BUZZER_B, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Ragi Monitor - full local device starting...");
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED,    OUTPUT);
  pinMode(BUZZER_A,   OUTPUT);
  pinMode(BUZZER_B,   OUTPUT);
  digitalWrite(BUZZER_A, LOW);
  digitalWrite(BUZZER_B, LOW);
  setLeds(SAFE);
  dht.begin();
}

void loop() {
  unsigned long now = millis();

  // 1) Read sensor every ~2s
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

  // 2) Buzzer: beep repeatedly while in DANGER, silent otherwise
  if (status == DANGER) {
    beepDiff(TONE_FREQ, 200);   // beep ...
    delay(150);                 // ... then a short gap
  } else {
    delay(20);
  }
}
