/*
  I2C / MLX90614 teşhis aracı
  1) SDA(21) ve SCL(22) boştaki seviyeleri: modülün pull-up'ları ESP32'ye ulaşıyor mu?
  2) SDA hattında PWM var mı? (MLX90614 PWM moduna ayarlıysa SDA/PWM pini kare dalga üretir)
  3) SMBus istek koşulu: SCL >2 ms LOW tutulur (datasheet: PWM -> SMBus geçişi için >1.44 ms)
  4) Tüm adreslerin (0x00-0x7F) taranması + 0x5A için hata kodu
     endTransmission: 0=OK, 2=adres NACK, 3=veri NACK, 4=diğer hata, 5=zaman aşımı
  5) MLX90614 RAM 0x06 (ortam) ve 0x07 (nesne) okuma denemesi (0x5A ve evrensel adres 0x00)
*/
#include <Wire.h>

#define SDA_PIN 21
#define SCL_PIN 22

int readWith(int pin, int mode) {
  pinMode(pin, mode);
  delay(5);
  return digitalRead(pin);
}

int countEdges(int pin, unsigned long ms) {
  pinMode(pin, INPUT);
  int last = digitalRead(pin), edges = 0;
  unsigned long end = millis() + ms;
  while (millis() < end) {
    int v = digitalRead(pin);
    if (v != last) { edges++; last = v; }
  }
  return edges;
}

void smbusRequest() {
  // SCL'yi 3 ms LOW tut (açık-drain benzeri: OUTPUT LOW, sonra bırak)
  pinMode(SCL_PIN, OUTPUT);
  digitalWrite(SCL_PIN, LOW);
  delay(3);
  pinMode(SCL_PIN, INPUT);
  delay(2);
}

uint8_t crc8(const uint8_t *d, int n) {
  uint8_t c = 0;
  for (int i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 0x80) ? (c << 1) ^ 0x07 : (c << 1);
  }
  return c;
}

// true yalnızca: 3 bayt geldi, PEC doğru, sıcaklık -40..125 C aralığında
bool readReg(uint8_t addr, uint8_t reg, float &out) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  uint8_t e = Wire.endTransmission(false);  // repeated start
  if (e != 0) { Serial.printf("    yazma hatasi (kod %u)\n", e); return false; }
  uint8_t n = Wire.requestFrom(addr, (uint8_t)3);
  if (n != 3) { Serial.printf("    okuma: %u bayt geldi (3 bekleniyordu)\n", n); return false; }
  uint8_t lo = Wire.read(), hi = Wire.read(), pec = Wire.read();
  uint8_t buf[5] = {(uint8_t)(addr << 1), reg, (uint8_t)((addr << 1) | 1), lo, hi};
  uint16_t raw = lo | (hi << 8);
  float t = raw * 0.02f - 273.15f;
  if (crc8(buf, 5) != pec) { Serial.printf("    HATALI: PEC tutmuyor (ham 0x%04X)\n", raw); return false; }
  if (t < -40 || t > 125) { Serial.printf("    HATALI: deger mantik disi (%.2f C)\n", t); return false; }
  out = t;
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== I2C / MLX90614 TESHIS v2 ===");

  // 1) Hat seviyeleri
  int pins[2] = {SDA_PIN, SCL_PIN};
  const char *names[2] = {"GPIO21 (SDA)", "GPIO22 (SCL)"};
  for (int i = 0; i < 2; i++) {
    int pd = readWith(pins[i], INPUT_PULLDOWN);
    int pu = readWith(pins[i], INPUT_PULLUP);
    Serial.printf("[1] %s pulldown:%s pullup:%s -> %s\n", names[i], pd ? "H" : "L", pu ? "H" : "L",
                  pd ? "harici pull-up VAR" : (pu ? "harici pull-up YOK" : "GND'ye kisa?"));
  }

  // 2) PWM kontrolü
  int e1 = countEdges(SDA_PIN, 200);
  int e2 = countEdges(SCL_PIN, 200);
  Serial.printf("[2] 200 ms'de kenar sayisi: SDA=%d SCL=%d -> %s\n", e1, e2,
                e1 > 10 ? "SDA'da PWM VAR (sensor PWM modunda)" : "PWM yok");

  // 3) SMBus istek koşulu
  smbusRequest();
  Serial.println("[3] SMBus istek kosulu gonderildi (SCL 3 ms LOW)");

  // 4) Tarama
  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);
  Serial.print("[4] Bulunan adresler (0x08-0x77):");
  int found = 0;
  for (uint8_t a = 0x08; a <= 0x77; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); found++; }
  }
  Serial.printf("  (toplam %d)\n", found);
  Wire.beginTransmission(0x5A);
  Serial.printf("    0x5A hata kodu: %u\n", Wire.endTransmission());

  // 5) Doğrudan okuma
  uint8_t addrs[1] = {0x5A};
  for (int i = 0; i < 1; i++) {
    float ta, to;
    Serial.printf("[5] Adres 0x%02X okuma:\n", addrs[i]);
    if (readReg(addrs[i], 0x06, ta) && readReg(addrs[i], 0x07, to)) {
      Serial.printf("    BASARILI  ortam=%.2f C  nesne=%.2f C\n", ta, to);
    }
  }
  Serial.println("TESHIS BITTI");
}

void loop() {}
