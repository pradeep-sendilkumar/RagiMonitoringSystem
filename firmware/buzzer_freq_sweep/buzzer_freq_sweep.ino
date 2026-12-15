/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  PASSIVE buzzer frequency finder.
  Plays several frequencies in turn and prints each one to Serial.
  Listen and note which number sounds the LOUDEST - that's your
  buzzer's resonant frequency. We'll use it for the alarm.

  Wiring:  Buzzer + -> GPIO 13 ;  Buzzer - -> GND
*/

#define BUZZER 13

const int freqs[] = { 1000, 2000, 2730, 3000, 4000, 5000 };
const int FREQ_COUNT = 6;

void playTone(int freqHz, int durationMs) {
  long halfPeriodUs = 500000L / freqHz;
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
  Serial.println("Buzzer frequency sweep - note which sounds loudest.");
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
}

void loop() {
  for (int i = 0; i < FREQ_COUNT; i++) {
    Serial.print("Playing ");
    Serial.print(freqs[i]);
    Serial.println(" Hz");
    playTone(freqs[i], 700);
    delay(600);
  }
  Serial.println("--- repeating ---");
  delay(1000);
}
