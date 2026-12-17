/*
  Adım 4 - DHT22 ayrı test
  Bağlantı: DHT22 pin1 VCC -> 3V3, pin2 DATA -> GPIO4, pin3 boş, pin4 GND -> GND
  Kütüphane: "DHT sensor library" (Adafruit) + "Adafruit Unified Sensor"

  Not: Kütüphane DATA pinini zaten INPUT_PULLUP (ESP32 dahili ~45 kOhm) yapar.
  Başarı oranı %90'ın altındaysa DATA ile 3V3 arasına 10 kOhm direnç ekleyin.
  DHT22 en fazla 2 saniyede bir okunabilir; bu kod 2.5 sn'de bir okur.
*/
#include <DHT.h>

#define DHT_PIN  4
#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

unsigned long okCount = 0, failCount = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== DHT22 TEST (GPIO4) ===");
  dht.begin();
  delay(2000);  // sensörün açılışta kararlı hale gelmesi için
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();  // Celsius

  if (isnan(h) || isnan(t)) {
    failCount++;
    Serial.print("HATA: DHT22 okunamadi.");
  } else {
    okCount++;
    Serial.printf("Oda sicakligi: %.1f C | Nem: %%%.1f", t, h);
    if (t < 0 || t > 50 || h < 0 || h > 100) Serial.print("  (UYARI: deger mantik disi)");
  }

  unsigned long total = okCount + failCount;
  Serial.printf("  [basari: %lu/%lu = %%%lu]\n", okCount, total, total ? okCount * 100 / total : 0);

  if (failCount >= 5 && okCount == 0) {
    Serial.println("  -> Hic okuma yok: pin sirasini (1 VCC, 2 DATA, 4 GND) ve GPIO4 kablosunu kontrol edin.");
  } else if (total >= 20 && okCount * 100 / total < 90) {
    Serial.println("  -> Basari dusuk: DATA ile 3V3 arasina 10 kOhm direnc ekleyin.");
  }

  delay(2500);
}
