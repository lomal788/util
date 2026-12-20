// SPDX-License-Identifier: MIT
// Status-only adaptation of MSkjel/arduino_frm3_bdm (see LICENSE).
// ATmega328P UNO R3 16 MHz. Detached bench only. D3 must be disconnected.
// STATUS only. No reset, mode strap, CPU halt or retries with another mode.
// D2 is ACTIVE during the probe. Verify BKGD and target voltage beforehand.
// Normal single-chip secure mode disables BDM. Silence is inconclusive.
// MC9S12XEP100RMV1 Rev 1.25, table 1-6, ch 7, table 26-12.
// No raw command/address input, flash access, erase, programming, or unlock.
// D2 via 1k to confirmed BKGD; common GND. No other ECU connection to Uno.
#include <Arduino.h>
#include <avr/interrupt.h>
#include <string.h>
#if !defined(__AVR_ATmega328P__) || F_CPU != 16000000UL
#error Use Arduino Uno R3 (ATmega328P at 16 MHz).
#endif

static const uint8_t BK = _BV(PD2);
static const uint16_t expectedId = 0xC483; // 0M12S; shared with other variants
static uint8_t shortN, longN, restN, sampleN;
static uint16_t syncTicks, seenId;
static uint8_t secByte;
static bool attempted;

static void releaseData() {
  DDRD &= ~BK;
  PORTD &= ~BK;
}

static bool dataHigh() {
  return (PIND & BK) != 0;
}

// External pull-ups required. Only D2 gets a brief TX speed-up pulse.
static inline void riseD2() {
  asm volatile("sbi %0,2\n\tnop\n\tcbi %1,2\n\tcbi %0,2"
               :: "I" (_SFR_IO_ADDR(PORTD)), "I" (_SFR_IO_ADDR(DDRD)) : "memory");
}

// Timer1 ticks count the low portion of the target SYNC reply.
static uint16_t measureSync() {
  if (!dataHigh()) return 0;
  DDRD |= BK;
  delayMicroseconds(300);
  TCNT1 = 0;
  riseD2();
  while (!(PIND & BK)) if (TCNT1 > 5000) return 0;
  while (PIND & BK) if (TCNT1 > 5000) return 0;
  uint16_t t = TCNT1;
  while (!(PIND & BK)) if (TCNT1 > 10000) return 0;
  return TCNT1 - t;
}

// dec/brne = 3*n-1 AVR clocks. SBI and CBI each take two.
// Measure three times. Reject unsupported speeds and inconsistent replies.
static bool calibrate() {
  uint32_t total = 0;
  uint16_t hi = 0, lo = 65535;
  for (byte i=0; i<3; ++i) {
    delayMicroseconds(260);
    uint8_t old = SREG;
    cli();
    uint16_t v = measureSync();
    SREG = old;
    if (v < 190 || v > 2120) return false;
    if (v < lo) lo = v;
    if (v > hi) hi = v;
    total += v;
  }
  if (hi - lo > 7 + lo / 32) return false;
  syncTicks = (total + 1) / 3; // 128 target clocks
  shortN = (4UL * syncTicks + 64) / 384;  // ~4 T low
  longN  = (13UL * syncTicks + 64) / 384; // ~13 T low
  restN = (13UL * syncTicks + 192) / 384;
  sampleN = (21UL * syncTicks + 128) / 768 - shortN;
  return shortN && sampleN;
}

// Clock the fixed status frames MSB first. No UART activity in a frame.
// The fixed delay after either TX pulse leaves time for line recovery.
static inline __attribute__((always_inline)) void tx8(uint8_t x) {
  for (uint8_t m=128; m; m>>=1) {
    uint8_t a = (x & m) ? shortN : longN;
    uint8_t b = restN;
    asm volatile(
      "sbi %[dd],2\n\t"
      "1: dec %[a]\n\tbrne 1b\n\t"
      "sbi %[po],2\n\tnop\n\tcbi %[dd],2\n\tcbi %[po],2\n\t"
      "2: dec %[b]\n\tbrne 2b"
      : [a] "+&r"(a), [b] "+r"(b)
      : [dd] "I" (_SFR_IO_ADDR(DDRD)), [po] "I" (_SFR_IO_ADDR(PORTD))
      : "cc", "memory");
  }
}

static inline __attribute__((always_inline)) bool ackPulse() {
  // Require high, falling edge, then release. Each poll is 6 CPU cycles.
  if (!(PIND & BK)) return false;
  uint16_t n = 1800;
  asm volatile("1: sbis %1,2\n\trjmp 2f\n\tsbiw %0,1\n\tbrne 1b\n2:"
               : "+w"(n) : "I" (_SFR_IO_ADDR(PIND)) : "cc", "memory");
  if (!n) return false;
  n = 120;
  asm volatile("1: sbic %1,2\n\trjmp 2f\n\tsbiw %0,1\n\tbrne 1b\n2:"
               : "+w"(n) : "I" (_SFR_IO_ADDR(PIND)) : "cc", "memory");
  return n != 0;
}

static uint16_t receivePair() {
  uint16_t w=0;
  for (uint8_t i=0; i<16; ++i) {
    uint8_t a=shortN, b=sampleN, k=restN, sample;
    // Release before the target's speed-up pulse. Sample near 10.5 T.
    asm volatile(
      "sbi %[dd],2\n\t"
      "1: dec %[a]\n\tbrne 1b\n\t"
      "cbi %[dd],2\n\t"
      "2: dec %[b]\n\tbrne 2b\n\t"
      "nop\n\tnop\n\tin %[s],%[pi]\n\t"
      "3: dec %[k]\n\tbrne 3b"
      : [a] "+&r"(a), [b] "+&r"(b), [s] "=&r"(sample), [k] "+r"(k)
      : [dd] "I" (_SFR_IO_ADDR(DDRD)), [pi] "I" (_SFR_IO_ADDR(PIND))
      : "cc", "memory");
    w = (w<<1) | ((sample & BK) != 0);
  }
  return w;
}

// Only silicon ID and security status. No address or opcode from the user.
static bool statusFrame(bool id, uint16_t &out) {
  if (!dataHigh()) return false;
  uint8_t old = SREG;
  cli();
  if (id) {
    tx8(0xE8); tx8(0x00); tx8(0x1A); // PARTID word
  } else {
    tx8(0xE0); tx8(0x01); tx8(0x01); // FSEC byte, odd -> low lane
  }
  bool ok = ackPulse();
  if (ok) out = receivePair();
  SREG = old;
  delayMicroseconds(50);
  return ok && dataHigh();
}

static const __FlashStringHelper* checkState() {
  releaseData();
  for (byte i=0;i<20;i++) {
    if (!dataHigh()) return F("IDLE_LOW");
    delay(1);
  }
  // Never touch RESET. Try only ordinary hardware status queries on a
  // target already running and accepting the documented interface.
  if (!calibrate()) return F("SYNC");
  delayMicroseconds(300);
  if (!dataHigh()) return F("LINE_LOW");
  uint8_t old=SREG;
  cli();
  tx8(0xD5); // Enable the BDM link acknowledgement only
  bool ok = ackPulse();
  SREG=old;
  if (!ok) return F("ACK");
  delayMicroseconds(50);
  for (byte i=0; i<3; ++i) {
    uint16_t v;
    if (!statusFrame(true, seenId)) return F("ID_LINK");
    if (seenId != expectedId) return F("PARTID");
    if (!statusFrame(false, v)) return F("FSEC_LINK");
    if (i && (uint8_t)v != secByte) return F("UNSTABLE");
    secByte = (uint8_t)v;
  }
  if (!statusFrame(true,seenId) || seenId != expectedId) return F("FINAL_ID");
  return nullptr;
}

static void checkOnce() {
  if (attempted) { Serial.println(F("Already attempted. No automatic retry.")); return; }
  attempted = true;
  Serial.println(F("NO RESET / trying status in normal operation."));
  Serial.flush();
  const __FlashStringHelper *error = checkState();
  releaseData();
  if (syncTicks) {
    Serial.print(F("SYNC_TICKS=")); Serial.println(syncTicks);
  }
  if (seenId) {
    Serial.print(F("PARTID=0x")); Serial.println(seenId,HEX);
  }
  if (error) {
    Serial.print(F("UNKNOWN ")); Serial.println(error);
  } else {
    Serial.print(F("FSEC=0x"));
    if (secByte < 16) Serial.print('0');
    Serial.print(secByte,HEX);
    Serial.print(F(" SEC=")); Serial.print((secByte>>1)&1); Serial.println(secByte&1);
    // Unexpected for a secured normal single-chip target to answer.
    if ((secByte & 3) == 2) Serial.println(F("UNSECURED"));
    else Serial.println(F("UNKNOWN FSEC_CONFLICT"));
  }
  Serial.println(F("D2 released. No reset requested."));
}

void setup() {
  releaseData();
  TCCR1A=0;
  TCCR1B=_BV(CS10);
  Serial.begin(115200);
  Serial.println(F("UNO R3 NO RESET / D3 DISCONNECTED / bench only / STATUS + Enter"));
}

void loop() {
  static char buf[7];
  static uint8_t len=0;
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c=='\r' || c=='\n') {
    if (len==6 && !memcmp(buf, "STATUS", 6)) checkOnce();
    else if (len) Serial.println(F("Ignored. Use STATUS + Enter."));
    len=0;
  } else if (len < sizeof(buf)) {
    buf[len++]=c; // overlong lines saturate at seven and are rejected
  }
}
