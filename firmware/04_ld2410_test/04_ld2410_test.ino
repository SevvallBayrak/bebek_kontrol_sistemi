/*
  Adım 6 - HLK-LD2410B radar ayrı test
  Bağlantı: VCC -> VIN (5V), GND -> GND,
            radar TX -> GPIO16 (ESP32 RX2), radar RX -> GPIO17 (ESP32 TX2), OUT bağlı değil
  Kütüphane: "MyLD2410" (Iavor Veltchev) - LD2410B destekli
  UART: 256000 baud, 8N1 (radarın fabrika ayarı)

  Sinyal (enerji) değerleri 0-100 arasıdır; mesafeler cm cinsindendir.
  Radar varlık algılar; bebeği başka bir insandan AYIRT EDEMEZ.
*/
#include <MyLD2410.h>

#define RADAR_RX_PIN 16  // ESP32 RX2 <- radar TX
#define RADAR_TX_PIN 17  // ESP32 TX2 -> radar RX
#define RADAR_BAUD   256000

HardwareSerial &radarSerial = Serial2;
MyLD2410 radar(radarSerial);

unsigned long lastPrint = 0;
unsigned long lastFrameMs = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== HLK-LD2410B TEST ===");

  radarSerial.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  delay(500);

  if (!radar.begin()) {
    Serial.println("HATA: Radardan veri gelmiyor.");
    Serial.println(" - TX/RX capraz mi? (radar TX -> GPIO16, radar RX -> GPIO17)");
    Serial.println(" - VCC VIN'e (5V) bagli mi? Radar 3.3V ile calismaz.");
    Serial.println(" - Baud hizi 256000 disinda ayarlanmis olabilir.");
  } else {
    Serial.println("Radar baglandi.");
    if (radar.requestFirmware()) {
      Serial.print("Radar firmware: ");
      Serial.println(radar.getFirmware());
    }
    if (radar.requestParameters()) {
      Serial.printf("Maks. menzil: %lu cm, bos-kalma suresi: %d sn\n",
                    radar.getRange_cm(), radar.getNoOneWindow());
    }
  }
  lastFrameMs = millis();
}

void loop() {
  if (radar.check() == MyLD2410::Response::DATA) {
    lastFrameMs = millis();
  }

  if (millis() - lastPrint < 1000) return;
  lastPrint = millis();

  if (millis() - lastFrameMs > 3000) {
    Serial.println("UYARI: 3 saniyedir radar verisi yok (baglanti kopuk?)");
    return;
  }

  Serial.printf("[%lu kare] %-26s", radar.getFrameCount(), radar.statusString());
  if (radar.presenceDetected()) {
    Serial.printf(" | mesafe: %lu cm", radar.detectedDistance());
  }
  if (radar.movingTargetDetected()) {
    Serial.printf(" | HAREKETLI enerji %u @ %lu cm",
                  radar.movingTargetSignal(), radar.movingTargetDistance());
  }
  if (radar.stationaryTargetDetected()) {
    Serial.printf(" | SABIT enerji %u @ %lu cm",
                  radar.stationaryTargetSignal(), radar.stationaryTargetDistance());
  }
  Serial.println();
}
