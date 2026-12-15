/*
  Ragi Grain Storage Monitoring System
  ------------------------------------------------------------
  LOUD buzzer via NPN TRANSISTOR driven from 5V.

  The transistor is a switch controlled by GPIO 13. We still toggle
  GPIO 13 at the tone frequency (a passive buzzer needs oscillation),
  but now the buzzer is switched against 5V with lots of current, so
  it is much louder.

  CIRCUIT (NPN low-side switch):
     ESP32 GPIO 13 --[ 1k resistor ]--> TRANSISTOR BASE
     ESP32 5V (VIN pin) ------------->  buzzer leg 1
     buzzer leg 2 -------------------->  TRANSISTOR COLLECTOR
     TRANSISTOR EMITTER -------------->  GND  (same GND rail as ESP32)
     (optional) diode across buzzer:  band/cathode -> 5V side,
                other end -> collector   (protects against spikes)

  TRANSISTOR PINOUT - flat face toward you, legs pointing down:
     2N2222 / PN2222A :  left=E  middle=B  right=C
     BC547           :  left=C  middle=B  right=E   (REVERSED!)
  Middle pin is BASE on both. Get E and C right or it won't work.

  Confirm which transistor you have before powering.
*/

#define BUZZER 13   // -> 1k -> transistor base

const int freqs[] = { 2000, 2730, 3000, 4000, 5000 };
const int FREQ_COUNT = 5;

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
  Serial.println("Transistor buzzer test - note the loudest Hz.");
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);
}

void loop() {
  for (int i = 0; i < FREQ_COUNT; i++) {
    Serial.print("Playing ");
    Serial.print(freqs[i]);
    Serial.println(" Hz");
    playTone(freqs[i], 700);
    delay(500);
  }
  Serial.println("--- repeating ---");
  delay(1000);
}
