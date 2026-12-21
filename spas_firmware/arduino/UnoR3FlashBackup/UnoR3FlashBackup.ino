// SPDX-License-Identifier: MIT
// Adapted from MSkjel/arduino_frm3_bdm. See LICENSE.
// Uno R3, ATmega328P 16 MHz. Detached bench only. Use backup.py.
// For this owner's confirmed unprotected C483/FE module only.
// No target reset, CPU halt, flash programming, erase, or unsecuring.
// The BDM peripheral's own volatile page selector is changed and checked.
// D2 through 1k to verified BKGD, common ground. Keep D3 disconnected.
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

// Clock frames MSB first. No UART activity in a frame.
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
  if (syncTicks<470 || syncTicks>560) return F("CLOCK");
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

// Only fixed requests are accepted from the PC. All words are big-endian.
// MCU reference manual tables 1-6, 7-6, 26-2, 26-6, and section 7.3.2.4.
#include <util/crc16.h>
static uint8_t blockData[256];
static uint16_t frameIndex;
static const uint16_t pBlocks = 1536, dBlocks = 128;
static const uint16_t totalBlocks = 2*(pBlocks + dBlocks);
static bool running;
static bool pageUncertain;
static uint16_t lastStat, lastTags;

static bool readPairAt(uint8_t op, uint16_t addr, uint16_t &out) {
  if (!dataHigh()) return false;
  const uint8_t saved = SREG;
  cli();
  tx8(op); tx8(addr >> 8); tx8(uint8_t(addr));
  bool ok=ackPulse();
  if (ok) out=receivePair();
  SREG=saved;
  delayMicroseconds(12);
  return ok && dataHigh();
}

static bool pageIs(uint8_t expected) {
  uint16_t pair;
  return readPairAt(0xE4,0xFF08,pair) && uint8_t(pair >> 8)==expected;
}

// The only setter is for the debugger's own volatile global page latch.
// Never use application PPAGE/EPAGE, or ordinary writes to target memory.
static bool setDebugPage(uint8_t page) {
  switch(page) {
    case 0: case 0xF8: case 0xF9: case 0xFC: case 0xFD: case 0xFE:
    case 0xFF: case 0x90: break;
    default: return false;
  }
  if (!dataHigh()) return false;
  pageUncertain=true;
  const uint8_t saved=SREG;
  cli();
  tx8(0xC4); tx8(0xFF); tx8(0x08); tx8(page); tx8(page);
  bool ok=ackPulse();
  SREG=saved;
  delayMicroseconds(20);
  if (!ok || !dataHigh() || !pageIs(page)) return false;
  pageUncertain=(page!=0);
  return true;
}

// Snapshot checks only, not an atomic freeze. Never clear any error flag.
static const __FlashStringHelper *idleCheck() {
  for (uint8_t attempt=0; attempt<25; ++attempt) {
    if (!readPairAt(0xE8,0x010C,lastTags) ||
        !readPairAt(0xE8,0x0106,lastStat)) return F("MONITOR_LINK");
    // FSTAT high byte: CCIF bit 7, MGBUSY bit 3. FERSTAT low byte.
    if (lastStat & 0x37FF) return F("FLASH_FLAGS");
    if (lastStat==0x8000 && lastTags==0) return nullptr;
    delay(2);
  }
  return F("FLASH_BUSY");
}

static const __FlashStringHelper *identity() {
  uint16_t id, v;
  if (!pageIs(0)) return F("LOCAL_PAGE");
  if (!statusFrame(true,id) || id!=expectedId) return F("ID");
  if (!statusFrame(false,v) || uint8_t(v)!=0xFE) return F("FSEC");
  return nullptr;
}

// Independent local fixed window comparison for 0x7F_C000..0x7F_FFFF.
static const __FlashStringHelper *anchor() {
  uint16_t localA,localB,globalA,globalB;
  if (!readPairAt(0xE8,0xFF0E,localA) || uint8_t(localA)!=0xFE ||
      !readPairAt(0xE8,0xFFFE,localB) || localB==0 || localB==0xFFFF)
    return F("LOCAL_ANCHOR");
  if (!setDebugPage(0xFF)) return F("PAGE");
  if (!readPairAt(0xE8,0xFF0E,globalA) || !readPairAt(0xE8,0xFFFE,globalB))
    return F("ANCHOR_LINK");
  if (!setDebugPage(0)) return F("RESTORE");
  if (localA!=globalA || localB!=globalB) return F("ANCHOR_MISMATCH");
  return nullptr;
}

static const __FlashStringHelper *startChecks() {
  const __FlashStringHelper *err=checkState();
  if (err) return err;
  if (secByte!=0xFE) return F("FSEC");
  if (syncTicks<470 || syncTicks>560) return F("CLOCK");
  if ((err=identity())) return err;
  if ((err=idleCheck())) return err;
  if ((err=anchor())) return err;
  return identity();
}

static uint32_t blockAddress(uint16_t seq) {
  if (seq>=2*pBlocks) return 0x100000UL+uint32_t((seq-2*pBlocks)%dBlocks)*256;
  const uint32_t off=uint32_t(seq%pBlocks)*256;
  return off<0x20000UL ? 0x780000UL+off : 0x7C0000UL+(off-0x20000UL);
}

static const __FlashStringHelper *readFrameAt(uint32_t addr) {
  const __FlashStringHelper *err=identity();
  if (err) return err;
  if ((err=idleCheck())) return err;
  uint8_t page=0x80 | uint8_t(addr >> 16);
  if (!setDebugPage(page)) return F("PAGE");
  for (uint16_t i=0; i<256; i+=2) {
    uint16_t w;
    if (!readPairAt(0xE8,uint16_t(addr)+i,w)) return F("DATA_LINK");
    blockData[i]=w>>8;
    blockData[i+1]=uint8_t(w);
  }
  if (!pageIs(page)) return F("PAGE_CHANGED");
  if (!setDebugPage(0)) return F("RESTORE");
  if ((err=idleCheck())) return err;
  if ((err=identity())) return err;
  if (addr==0x7FFF00UL) {
    uint16_t a,b;
    if (!readPairAt(0xE8,0xFF0E,a) || !readPairAt(0xE8,0xFFFE,b) ||
        a!=word(blockData[14],blockData[15]) || b!=word(blockData[254],blockData[255]))
      return F("VECTOR_MISMATCH");
  }
  return nullptr;
}

static void fail(const __FlashStringHelper *msg) {
  running=false;
  releaseData();
  Serial.print(F("ERR ")); Serial.print(msg);
  Serial.print(F(" BLOCK=")); Serial.print(frameIndex);
  Serial.print(F(" STAT=")); Serial.print(lastStat,HEX);
  Serial.print(F(" ETAG=")); Serial.print(lastTags,HEX);
  if (pageUncertain) Serial.print(F(" DEBUG_PAGE_UNCONFIRMED"));
  Serial.println();
}

static void sendBlock() {
  const uint32_t addr=blockAddress(frameIndex);
  const __FlashStringHelper *err=readFrameAt(addr);
  if (err) {fail(err);return;}
  releaseData();
  // Frame: 'B', sequence u16be, global address u24be, data, CRC16-XMODEM.
  const uint8_t h[]={'B',uint8_t(frameIndex>>8),uint8_t(frameIndex),
                     uint8_t(addr>>16),uint8_t(addr>>8),uint8_t(addr)};
  uint16_t crc=0;
  for (uint8_t x:h) crc=_crc_xmodem_update(crc,x);
  for (uint8_t x:blockData) crc=_crc_xmodem_update(crc,x);
  Serial.write(h,sizeof h);
  Serial.write(blockData,sizeof blockData);
  Serial.write(uint8_t(crc>>8)); Serial.write(uint8_t(crc));
  ++frameIndex;
  if (frameIndex==totalBlocks) running=false;
}

void setup() {
  releaseData();
  TCCR1A=0;
  TCCR1B=_BV(CS10);
  Serial.begin(115200);
}

static void request(const char *s) {
  Serial.flush();
  if (!strcmp(s,"INFO")) {
    Serial.println(F("UNO_R3_SPAS_BACKUP_V1"));
  } else if (!strcmp(s,"BACKUP") && !attempted) {
    attempted=true;
    const __FlashStringHelper *err=startChecks();
    releaseData();
    if (err) {fail(err);return;}
    running=true;
    Serial.print(F("READY C483 FE ")); Serial.println(syncTicks);
  } else if (!strcmp(s,"NEXT") && running && frameIndex<totalBlocks) {
    sendBlock();
  } else {
    fail(F("COMMAND"));
  }
}

void loop() {
  static char line[8]; static uint8_t len=0;
  if (!Serial.available()) return;
  char c=Serial.read();
  if (c=='\n' || c=='\r') {
    if (len==sizeof line) fail(F("FORMAT"));
    else if (len) {line[len]=0; request(line);}
    len=0;
  } else if (c<'A' || c>'Z') len=sizeof line;
  else if (len<sizeof line) line[len++]=c;
}
