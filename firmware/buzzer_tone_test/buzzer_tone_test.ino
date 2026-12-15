/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  UNIVERSAL buzzer test. Generates a real ~2 kHz square-wave tone,
  so it makes sound whether the buzzer is ACTIVE or PASSIVE.
  Beeps the tone 3 times every 2 seconds.

  Wiring:
     Buzzer + (long leg) -> GPIO 13
     Buzzer - (short leg) -> GND
     (3-pin module: VCC->3V3, GND->GND, I/O->GPIO 13)

  If THIS makes sound but the earlier on/off test did not, your
  buzzer is PASSIVE and we'll use this tone method in the firmware.
*/

#define BUZZER 13

// Bit-bang a square wave to make an audible tone.
void playTone(int freqHz, int durationMs) {
  long halfPeriodUs = 500000L / freqHz;              // half a cycle, in microseconds
  long cycles = (long)durationMs * 1000L / (halfPeriodUs * 2);
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER, HIGH);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER, LOW);
    delayMicroseconds(halfPeriodUs);
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Universal buzzer tone test - 3 beeps every 2 seconds.");
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
}

void loop() {
  for (int i = 0; i < 3; i++) {
    playTone(2000, 200);   // 2 kHz for 200 ms
    delay(150);
  }
  delay(1500);
}
