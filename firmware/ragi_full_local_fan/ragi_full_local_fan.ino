/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  FULL LOCAL DEVICE + FAN: DHT11 + 3 LEDs + buzzer + 12V DC fan.

  Closed loop (auto-dryer):
     SAFE    -> GREEN  on,  buzzer off, fan OFF
     WARNING -> YELLOW on,  buzzer off, fan holds its state
     DANGER  -> RED    on,  buzzer beeps, fan ON

  Fan hysteresis (stops rapid on/off):
     - turns ON  when humidity >= HUM_DANGER (70%)
     - turns OFF when humidity <  HUM_WARN   (60%)
     - in between, it keeps whatever it was doing

  Fan driver = 2N2222 NPN low-side switch from a 12V supply:
     12V(+) --> fan(+ red)
     fan(- black) --> transistor COLLECTOR
     transistor EMITTER --> GND  (common with ESP32 GND and 12V GND)
     ESP32 GPIO 33 --[1k]--> transistor BASE
     flyback diode across fan: band(cathode)->12V(+) side, other->collector
     2N2222 pinout (flat face to you, legs down): E | B | C

  Full wiring (unchanged parts stay as they are):
     DHT11 VCC->3V3 | DATA->GPIO4 | GND->GND
     GREEN LED GPIO25, YELLOW GPIO26, RED GPIO27 (each via resistor to GND)
     Passive buzzer: leg1->GPIO13, leg2->GPIO14 (push-pull)
     Fan: via the 2N2222 circuit above, controlled by GPIO 33

  Thresholds are placeholders to validate later.
*/

#include "DHT.h"

#define DHTPIN     4
#define DHTTYPE    DHT11
#define GREEN_LED  25
#define YELLOW_LED 26
#define RED_LED    27
#define BUZZER_A   13
#define BUZZER_B   14
#define FAN_PIN    33

const int TONE_FREQ = 2730;   // buzzer tone (set to your loudest Hz)

// --- threshold placeholders (validate later) ---
const float HUM_WARN    = 60.0;   // %RH  (fan OFF below this)
const float HUM_DANGER  = 70.0;   // %RH  (fan ON at/above this)
const float TEMP_WARN   = 35.0;   // C
const float TEMP_DANGER = 40.0;

DHT dht(DHTPIN, DHTTYPE);

enum Status { SAFE = 0, WARNING = 1, DANGER = 2 };

float  lastHum = NAN, lastTemp = NAN;
Status status = SAFE;
bool   fanOn = false;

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

void beepDiff(int freqHz, int durationMs) {
  long halfPeriodUs = 500000L / freqHz;
  long cycles = (long)durationMs * 1000L / (halfPeriodUs * 2);
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_A, HIGH); digitalWrite(BUZZER_B, LOW);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER_A, LOW);  digitalWrite(BUZZER_B, HIGH);
    delayMicroseconds(halfPeriodUs);
  }
  digitalWrite(BUZZER_A, LOW); digitalWrite(BUZZER_B, LOW);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Ragi Monitor - full device + fan starting...");
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED,    OUTPUT);
  pinMode(BUZZER_A,   OUTPUT);
  pinMode(BUZZER_B,   OUTPUT);
  pinMode(FAN_PIN,    OUTPUT);
  digitalWrite(BUZZER_A, LOW);
  digitalWrite(BUZZER_B, LOW);
  digitalWrite(FAN_PIN,  LOW);     // fan off at boot
  setLeds(SAFE);
  dht.begin();
}

void loop() {
  unsigned long now = millis();

  // 1) Read sensor every ~2s and update status + fan decision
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

      // Fan hysteresis
      if (h >= HUM_DANGER)      fanOn = true;
      else if (h < HUM_WARN)    fanOn = false;   // else keep current state
      digitalWrite(FAN_PIN, fanOn ? HIGH : LOW);

      Serial.print("Humidity: "); Serial.print(h, 1);
      Serial.print(" %   Temp: "); Serial.print(t, 1);
      Serial.print(" C   STATUS: "); Serial.print(statusName(status));
      Serial.print("   FAN: "); Serial.println(fanOn ? "ON" : "off");
    }
  }

  // 2) Buzzer beeps while in DANGER
  if (status == DANGER) {
    beepDiff(TONE_FREQ, 200);
    delay(150);
  } else {
    delay(20);
  }
}
