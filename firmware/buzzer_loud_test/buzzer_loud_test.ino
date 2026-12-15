/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  LOUDER passive-buzzer test: two-pin "push-pull" drive.

  Instead of (buzzer -> one GPIO -> GND) we connect the buzzer
  BETWEEN TWO GPIO pins and drive them in opposite phase. That
  doubles the voltage swing across the buzzer (~3.3V -> ~6.6V),
  so it is clearly louder - with no extra parts.

  REWIRE (passive buzzer is not polarised, either leg either side):
     Buzzer leg 1 -> GPIO 13
     Buzzer leg 2 -> GPIO 14      (move it off GND onto GPIO 14)

  It sweeps frequencies so you can pick the loudest, now that it's
  driven harder. Tell me which Hz is loudest and I'll lock it in.
*/

#define BUZZER_A 13
#define BUZZER_B 14

const int freqs[] = { 2000, 2730, 3000, 4000, 5000 };
const int FREQ_COUNT = 5;

// Push-pull square wave across the two pins.
void playToneDiff(int freqHz, int durationMs) {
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
  Serial.println("LOUD buzzer test (push-pull) - note the loudest Hz.");
  pinMode(BUZZER_A, OUTPUT);
  pinMode(BUZZER_B, OUTPUT);
  digitalWrite(BUZZER_A, LOW);
  digitalWrite(BUZZER_B, LOW);
}

void loop() {
  for (int i = 0; i < FREQ_COUNT; i++) {
    Serial.print("Playing ");
    Serial.print(freqs[i]);
    Serial.println(" Hz");
    playToneDiff(freqs[i], 700);
    delay(500);
  }
  Serial.println("--- repeating ---");
  delay(1000);
}
