#include <Arduino.h>
#if !defined(__AVR_ATmega328P__) || F_CPU != 16000000UL
#error Select classic Nano ATmega328P 16 MHz
#endif

// D2 and D3 are inputs only. Timer1 runs at 2 MHz.
// Packed record: elapsed ticks (14 bits), D3:D2 levels (2 bits).
static uint16_t samples[600];

void setup() {
  pinMode(2, INPUT);
  pinMode(3, INPUT);
  Serial.begin(115200);
  TCCR1A = 0;
  TCCR1B = _BV(CS11);
}

void loop() {
  Serial.flush();
  noInterrupts();
  uint8_t state = (PIND >> 2) & 3;
  samples[0] = state;
  uint16_t n = 1, prev = 0, now;
  TCNT1 = 0;
  do {
    const uint8_t s = (PIND >> 2) & 3;
    now = TCNT1;
    const uint16_t dt = now - prev;
    if (s != state || dt >= 12000 || now >= 50000) {
      samples[n++] = (dt << 2) | s;
      state = s;
      prev = now;
    }
  } while (now < 50000 && n < 600);
  interrupts();
  Serial.print(F("NP1,"));
  Serial.print(n);
  for (uint16_t i=0; i<n; i++) {
    Serial.print(',');
    Serial.print(samples[i]);
  }
  Serial.println();
  delay(120);
}
