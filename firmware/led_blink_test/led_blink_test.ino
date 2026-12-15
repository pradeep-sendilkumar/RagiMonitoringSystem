/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  STEP 2 of hardware bring-up: LED blink test ONLY (no sensor yet).

  Purpose: confirm each status LED is wired correctly. The sketch
  flashes the three status pins one after another, so whichever LED
  you have connected will blink on its turn.

  IMPORTANT: every LED needs its OWN resistor (~220 ohm - 1k) in
  series. With one 1k resistor, wire just the RED (danger) LED for now.

  Wiring for ONE LED (red) with your 1k resistor:
     ESP32 GPIO 27  ->  resistor (1k)  ->  LED long leg (+ / anode)
     LED short leg (- / cathode)        ->  ESP32 GND
  (The resistor can go on either leg; it just must be in series.)

  Full set later (one resistor each):
     Green  LED -> GPIO 25
     Yellow LED -> GPIO 26
     Red    LED -> GPIO 27
*/

const int GREEN_LED  = 25;
const int YELLOW_LED = 26;
const int RED_LED    = 27;

const int ledPins[] = { GREEN_LED, YELLOW_LED, RED_LED };
const char* ledNames[] = { "GREEN (GPIO25)", "YELLOW (GPIO26)", "RED (GPIO27)" };
const int LED_COUNT = 3;

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Ragi Monitor - LED blink test starting...");
  for (int i = 0; i < LED_COUNT; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
}

void loop() {
  for (int i = 0; i < LED_COUNT; i++) {
    Serial.print("ON  -> ");
    Serial.println(ledNames[i]);
    digitalWrite(ledPins[i], HIGH);
    delay(600);
    digitalWrite(ledPins[i], LOW);
    delay(300);
  }
  Serial.println("---");
  delay(600);
}
