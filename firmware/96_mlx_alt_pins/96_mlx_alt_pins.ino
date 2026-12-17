/*
  MLX90614 alternatif pin testi + voltaj ölçümü + GPIO21/22 sağlık testi
  GEÇİCİ TEST BAĞLANTISI (yalnızca bu test için):
    MLX VIN -> 3V3, GND -> GND, SDA -> GPIO32 (D32), SCL -> GPIO33 (D33)
    D21/D22 boş. GPIO testi varsayılan KAPALI; açmak için GPIO_TEST_ENABLED 1 ve D21<->D22 jumper.

  1) VOLTAJ: I2C başlamadan önce GPIO32/33 giriş (pull yok) yapılıp ADC ile ölçülür.
     Hat boştayken modülün 4.7k pull-up'ları üzerinden regülatör çıkışını (= MLX VDD = I2C HIGH seviyesi) gösterir.
     ESP32 ADC (11 dB) ~3.1 V üstünü doğru ölçemez: >= 3000 mV "en az ~3.0 V" demektir.
  2) TARAMA: Wire.begin(32, 33), 100 kHz, yalnızca geçerli 7-bit adresler 0x08-0x77.
  3) OKUMA: 0x5A bulunursa Ta (0x06) ve Tobj (0x07) okunur; PEC (CRC-8) ve makul aralık
     (-40..125 C) kontrol edilir. Biri tutmazsa HATALI yazılır.
  4) GPIO21/22 (isteğe bağlı): açık-drenaj LOW çekme testi; pinler hiçbir zaman HIGH sürülmez.
  Test 4 saniyede bir tekrarlanır.
*/
#include <Wire.h>

#define SDA_ALT 32
#define SCL_ALT 33
#define MLX_ADDR 0x5A

uint8_t crc8(const uint8_t *d, int n) {
  uint8_t c = 0;
  for (int i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 0x80) ? (c << 1) ^ 0x07 : (c << 1);
  }
  return c;
}

// Dönüş: true yalnızca 3 bayt geldi, PEC doğru ve sıcaklık makul aralıktaysa
bool readTemp(uint8_t cmd, float &out, char *why, size_t whyLen) {
  Wire.beginTransmission(MLX_ADDR);
  Wire.write(cmd);
  uint8_t e = Wire.endTransmission(false);
  if (e != 0) { snprintf(why, whyLen, "komut yazilamadi (kod %u)", e); return false; }
  uint8_t n = Wire.requestFrom((uint8_t)MLX_ADDR, (uint8_t)3);
  if (n != 3) { snprintf(why, whyLen, "%u bayt geldi (3 bekleniyordu)", n); return false; }
  uint8_t lo = Wire.read(), hi = Wire.read(), pec = Wire.read();
  uint8_t buf[5] = {(uint8_t)(MLX_ADDR << 1), cmd, (uint8_t)((MLX_ADDR << 1) | 1), lo, hi};
  uint8_t calc = crc8(buf, 5);
  uint16_t raw = lo | (hi << 8);
  float t = raw * 0.02f - 273.15f;
  if (pec != calc) { snprintf(why, whyLen, "PEC hatali (gelen 0x%02X, hesap 0x%02X, ham 0x%04X)", pec, calc, raw); return false; }
  if (raw & 0x8000) { snprintf(why, whyLen, "sensor hata bayragi (ham 0x%04X)", raw); return false; }
  if (t < -40 || t > 125) { snprintf(why, whyLen, "deger mantik disi (%.2f C)", t); return false; }
  out = t;
  return true;
}

void measureVoltages() {
  Wire.end();
  pinMode(SDA_ALT, INPUT);   // pull-up/pull-down yok: yalnızca modülün dirençleri
  pinMode(SCL_ALT, INPUT);
  analogSetPinAttenuation(SDA_ALT, ADC_11db);
  analogSetPinAttenuation(SCL_ALT, ADC_11db);
  delay(10);
  uint32_t a = 0, b = 0;
  for (int i = 0; i < 16; i++) { a += analogReadMilliVolts(SDA_ALT); b += analogReadMilliVolts(SCL_ALT); delay(2); }
  a /= 16; b /= 16;
  Serial.printf("[VOLTAJ] SDA(GPIO32) bosta: %lu mV | SCL(GPIO33) bosta: %lu mV\n", (unsigned long)a, (unsigned long)b);
  uint32_t m = a < b ? a : b;
  if (m < 300) Serial.println("         -> Hat ~0 V: modul beslenmiyor veya kablolar D32/D33'e gelmiyor.");
  else if (m < 2600) Serial.println("         -> DUSUK: MLX90614 (3V surum) icin en az 2.6 V gerekir. Yetersiz besleme olasi.");
  else if (m >= 3000) Serial.println("         -> En az ~3.0 V (ADC ust siniri). Besleme yeterli, I2C seviyesi ESP32 icin guvenli (<3.6 V).");
  else Serial.println("         -> 2.6-3.0 V arasi: calisma araliginda, ESP32 icin guvenli.");
}

int scan() {
  Wire.begin(SDA_ALT, SCL_ALT, 100000);
  int found = 0;
  Serial.print("[TARAMA] 100 kHz, 0x08-0x77:");
  for (uint8_t a = 0x08; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); found++; }
  }
  Serial.printf("  (toplam %d)\n", found);
  return found;
}

void testMlx() {
  Wire.beginTransmission(MLX_ADDR);
  uint8_t e = Wire.endTransmission();
  if (e != 0) { Serial.printf("[MLX] 0x5A yanit vermiyor (kod %u) -> HATALI\n", e); return; }
  float ta, to; char why[96];
  bool ok1 = readTemp(0x06, ta, why, sizeof why);
  if (!ok1) { Serial.printf("[MLX] Ortam okumasi HATALI: %s\n", why); return; }
  bool ok2 = readTemp(0x07, to, why, sizeof why);
  if (!ok2) { Serial.printf("[MLX] Yuzey okumasi HATALI: %s\n", why); return; }
  Serial.printf("[MLX] BASARILI (PEC dogru) | Sensor ortam: %.2f C | Yuzey: %.2f C\n", ta, to);
}

// ---------------- GPIO21/22 testi (varsayılan KAPALI) ----------------
// 1 yapılırsa D21<->D22 jumper testi çalışır. Jumper takmadan önce 0 kalmalı.
#define GPIO_TEST_ENABLED 0

// GÜVENLİK: Pinler yalnızca OUTPUT_OPEN_DRAIN modunda ve yalnızca LOW sürülür.
// Açık-drenaj çıkış HIGH süremez; HIGH seviyesini dahili pull-up (~45 kOhm) verir.
// Bu yüzden iki pin aynı anda çıkış olsa bile birbirine karşı akım süremez (kısa devre imkânsız).
// Ayrıca her adımda yalnızca BİR pin çıkıştır; diğeri INPUT_PULLUP'tır.
bool sinkTest(int out, int in) {
  pinMode(out, INPUT_PULLUP);          // önce ikisi de giriş
  pinMode(in, INPUT_PULLUP);
  delay(2);
  int idle = digitalRead(in);          // beklenen 1 (pull-up)
  digitalWrite(out, LOW);              // çıkış latch'i önce LOW'a ayarlanır
  pinMode(out, OUTPUT_OPEN_DRAIN);     // sadece LOW'a çekebilir
  digitalWrite(out, LOW);
  delay(2);
  int pulled = digitalRead(in);        // jumper varsa ve pinler sağlamsa 0
  pinMode(out, INPUT_PULLUP);          // hemen bırak
  delay(2);
  int released = digitalRead(in);      // tekrar 1 olmalı
  Serial.printf("  GPIO%d -> GPIO%d: bosta=%d, cekildi=%d, birakildi=%d\n", out, in, idle, pulled, released);
  return idle == 1 && pulled == 0 && released == 1;
}

void testGpio2122() {
#if GPIO_TEST_ENABLED
  Serial.println("[GPIO21/22] acik-drenaj testi (jumper D21<->D22 gerekli):");
  bool fwd = sinkTest(21, 22);
  bool rev = sinkTest(22, 21);
  pinMode(21, INPUT); pinMode(22, INPUT);
  if (fwd && rev) Serial.println("  -> iki pin de cekme (LOW) ve okuma olarak SAGLAM");
  else Serial.println("  -> HATALI ya da jumper takili degil (cekildi=1 ise sinyal karsi pine ulasmiyor)");
#else
  Serial.println("[GPIO21/22] test KAPALI (GPIO_TEST_ENABLED 0) - D21/D22'ye dokunulmuyor");
#endif
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== MLX ALTERNATIF PIN TESTI (SDA=32, SCL=33) ===");
}

void loop() {
  Serial.println("----------------------------------------");
  measureVoltages();
  scan();
  testMlx();
  Wire.end();
  testGpio2122();
  delay(4000);
}
