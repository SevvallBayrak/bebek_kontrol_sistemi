/*
  Adım 5 - MLX90614 (GY-906 / HW-691) ayrı test
  Bağlantı: VIN -> 3V3, GND -> GND, SDA -> GPIO21, SCL -> GPIO22
  Kütüphane: "Adafruit MLX90614 Library" (+ Adafruit BusIO)

  Önce I2C hattını tarar (MLX90614 varsayılan adresi 0x5A), sonra okur.
  ÖNEMLİ: Ölçülen değer temassız YÜZEY sıcaklığıdır, vücut iç sıcaklığı değildir.
*/
#include <Wire.h>
#include <Adafruit_MLX90614.h>

#define I2C_SDA 21
#define I2C_SCL 22

Adafruit_MLX90614 mlx;
bool mlxReady = false;

void scanI2C() {
  Serial.println("I2C taramasi...");
  int found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Cihaz bulundu: 0x%02X%s\n", addr, addr == 0x5A ? "  <- MLX90614" : "");
      found++;
    }
  }
  if (found == 0) {
    Serial.println("  Hic cihaz yok! SDA(21)/SCL(22) yer degistirmis olabilir, 3V3 ve GND'yi kontrol edin.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== MLX90614 TEST ===");

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);  // MLX90614 SMBus: en fazla 100 kHz
  scanI2C();

  mlxReady = mlx.begin(MLX90614_I2CADDR, &Wire);
  if (!mlxReady) {
    Serial.println("HATA: MLX90614 baslatilamadi.");
  } else {
    Serial.printf("MLX90614 hazir. Emisivite: %.2f (insan cildi icin ~0.98, varsayilan 1.00)\n",
                  mlx.readEmissivity());
  }
}

void loop() {
  if (!mlxReady) {
    delay(3000);
    mlxReady = mlx.begin(MLX90614_I2CADDR, &Wire);
    Serial.println(mlxReady ? "MLX90614 baglandi." : "MLX90614 hala yok, tekrar deneniyor...");
    return;
  }

  double obj = mlx.readObjectTempC();
  double amb = mlx.readAmbientTempC();

  if (isnan(obj) || isnan(amb)) {
    Serial.println("HATA: Okuma basarisiz (NaN).");
  } else {
    Serial.printf("Yuzey (hedef): %.2f C | Sensor ortam: %.2f C\n", obj, amb);
  }
  delay(1000);
}
