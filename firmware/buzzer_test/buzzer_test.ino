/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  Quick BUZZER-ONLY test. Beeps 3 times, pauses, repeats forever.
  Use this to confirm the buzzer is wired correctly, without needing
  the humidity to reach DANGER.

  Wiring:
     Active buzzer: + -> GPIO 13 ; - -> GND
     (3-pin module: VCC->3V3, GND->GND, I/O->GPIO 13)
*/

#define BUZZER 13

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Buzzer test - you should hear 3 beeps every 2 seconds.");
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
}

void loop() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER, HIGH);
    delay(150);
    digitalWrite(BUZZER, LOW);
    delay(150);
  }
  delay(1500);
}
