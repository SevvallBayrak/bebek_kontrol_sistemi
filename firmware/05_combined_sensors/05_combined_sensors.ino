/*
  Adım 7-8 - Üç sensörün birleşik okunması ve Serial Monitor doğrulaması
  - HLK-LD2410B: varlık, hareketli/sabit hedef, enerji, mesafe (sürekli okunur)
  - MLX90614   : temassız yüzey sıcaklığı (1 sn'de bir)
  - DHT22      : oda sıcaklığı ve nem (2.5 sn'de bir)
  delay() kullanılmaz; radar verisi kaçırılmaz. Her sensörün bağlantı durumu ayrı izlenir.
  Serial Monitor: 115200 baud.

  Uyarı: Bu veriler tıbbi ölçüm değildir. Yüzey sıcaklığı vücut iç sıcaklığı değildir;
  radar bebeği başka bir insandan ayırt edemez.
*/
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_MLX90614.h>
#include <MyLD2410.h>
#include "config.h"

// ---------- Sensör nesneleri ----------
HardwareSerial &radarSerial = Serial2;
MyLD2410 radar(radarSerial);
Adafruit_MLX90614 mlx;
DHT dht(DHT_PIN, DHT_TYPE);

// ---------- Son okunan değerler ----------
struct RadarData {
  bool online = false;
  bool presence = false;
  bool moving = false;
  bool stationary = false;
  uint8_t movingEnergy = 0;       // 0-100
  uint8_t stationaryEnergy = 0;   // 0-100
  unsigned long movingDistCm = 0;
  unsigned long stationaryDistCm = 0;
  unsigned long distanceCm = 0;
  unsigned long lastFrameMs = 0;
} radarData;

struct MlxData {
  bool online = false;
  float objectC = NAN;    // yüzey sıcaklığı
  float ambientC = NAN;   // sensörün kendi ortam sıcaklığı
  uint8_t failStreak = 0;
  unsigned long lastReadMs = 0;
  unsigned long lastRetryMs = 0;
} mlxData;

struct DhtData {
  bool online = false;
  float tempC = NAN;
  float humidity = NAN;
  uint8_t failStreak = 0;
  unsigned long okCount = 0;
  unsigned long totalCount = 0;
  unsigned long lastReadMs = 0;
} dhtData;

// ---------- Radar ----------
void setupRadar() {
  radarSerial.begin(RADAR_BAUD, SERIAL_8N1, RADAR_RX_PIN, RADAR_TX_PIN);
  delay(300);
  radarData.online = radar.begin();
  radarData.lastFrameMs = millis();
  Serial.printf("[KURULUM] Radar     : %s\n", radarData.online ? "OK" : "YANIT YOK");
}

void updateRadar() {
  if (radar.check() == MyLD2410::Response::DATA) {
    radarData.lastFrameMs = millis();
    radarData.online = true;
    radarData.presence = radar.presenceDetected();
    radarData.moving = radar.movingTargetDetected();
    radarData.stationary = radar.stationaryTargetDetected();
    radarData.movingEnergy = radarData.moving ? radar.movingTargetSignal() : 0;
    radarData.stationaryEnergy = radarData.stationary ? radar.stationaryTargetSignal() : 0;
    radarData.movingDistCm = radar.movingTargetDistance();
    radarData.stationaryDistCm = radar.stationaryTargetDistance();
    radarData.distanceCm = radarData.presence ? radar.detectedDistance() : 0;
  }
  if (millis() - radarData.lastFrameMs > RADAR_TIMEOUT_MS) {
    radarData.online = false;
    radarData.presence = radarData.moving = radarData.stationary = false;
  }
}

// ---------- MLX90614 ----------
void setupMlx() {
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Wire.setClock(100000);
  mlxData.online = mlx.begin(MLX90614_I2CADDR, &Wire);
  Serial.printf("[KURULUM] MLX90614  : %s\n", mlxData.online ? "OK" : "BULUNAMADI");
}

void updateMlx() {
  unsigned long now = millis();
  if (!mlxData.online) {
    if (now - mlxData.lastRetryMs >= MLX_RETRY_MS) {
      mlxData.lastRetryMs = now;
      if (mlx.begin(MLX90614_I2CADDR, &Wire)) {
        mlxData.online = true;
        mlxData.failStreak = 0;
      }
    }
    return;
  }
  if (now - mlxData.lastReadMs < MLX_INTERVAL_MS) return;
  mlxData.lastReadMs = now;

  float obj = mlx.readObjectTempC();
  float amb = mlx.readAmbientTempC();
  if (isnan(obj) || isnan(amb)) {
    if (++mlxData.failStreak >= SENSOR_FAIL_LIMIT) {
      mlxData.online = false;
      mlxData.objectC = mlxData.ambientC = NAN;
    }
  } else {
    mlxData.failStreak = 0;
    mlxData.objectC = obj;
    mlxData.ambientC = amb;
  }
}

// ---------- DHT22 ----------
void setupDht() {
  dht.begin();  // kütüphane DATA pinini INPUT_PULLUP yapar
  dhtData.lastReadMs = millis();  // ilk okuma için 2.5 sn bekle (ısınma)
  Serial.println("[KURULUM] DHT22     : baslatildi (ilk okuma ~2.5 sn sonra)");
}

void updateDht() {
  unsigned long now = millis();
  if (now - dhtData.lastReadMs < DHT_INTERVAL_MS) return;
  dhtData.lastReadMs = now;

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  dhtData.totalCount++;
  if (isnan(h) || isnan(t)) {
    if (++dhtData.failStreak >= SENSOR_FAIL_LIMIT) {
      dhtData.online = false;
      dhtData.tempC = dhtData.humidity = NAN;
    }
  } else {
    dhtData.okCount++;
    dhtData.failStreak = 0;
    dhtData.online = true;
    dhtData.tempC = t;
    dhtData.humidity = h;
  }
}

// ---------- Serial Monitor raporu ----------
void printReport() {
  Serial.printf("\n===== t=%lu sn =====\n", millis() / 1000);

  // Radar
  if (!radarData.online) {
    Serial.println("[RADAR] KOPUK  | veri gelmiyor");
  } else {
    Serial.printf("[RADAR] OK     | Varlik: %-4s", radarData.presence ? "VAR" : "YOK");
    if (radarData.presence) Serial.printf(" | Mesafe: %lu cm", radarData.distanceCm);
    Serial.printf(" | Hareketli: %3u", radarData.movingEnergy);
    if (radarData.moving) Serial.printf(" @ %lu cm", radarData.movingDistCm);
    Serial.printf(" | Sabit: %3u", radarData.stationaryEnergy);
    if (radarData.stationary) Serial.printf(" @ %lu cm", radarData.stationaryDistCm);
    Serial.println();
  }

  // MLX90614
  if (!mlxData.online) {
    Serial.println("[MLX]   KOPUK  | yuzey sicakligi okunamiyor");
  } else if (isnan(mlxData.objectC)) {
    Serial.println("[MLX]   OK     | ilk okuma bekleniyor");
  } else {
    Serial.printf("[MLX]   OK     | Yuzey: %.2f C | Sensor ortam: %.2f C\n",
                  mlxData.objectC, mlxData.ambientC);
  }

  // DHT22
  unsigned long rate = dhtData.totalCount ? dhtData.okCount * 100 / dhtData.totalCount : 0;
  if (dhtData.totalCount == 0) {
    Serial.println("[DHT22] ...    | ilk okuma bekleniyor");
  } else if (!dhtData.online) {
    Serial.printf("[DHT22] KOPUK  | okunamiyor (basari %%%lu)\n", rate);
  } else {
    Serial.printf("[DHT22] OK     | Oda: %.1f C | Nem: %%%.1f | basari %%%lu\n",
                  dhtData.tempC, dhtData.humidity, rate);
  }
}

// ---------- Canlı panel için JSON çıktısı ----------
// Tek satır, '{' ile başlar. Okunamayan değerler null yazılır.
void jsonNum(const char *key, float v, int decimals, bool last) {
  Serial.printf("\"%s\":", key);
  if (isnan(v)) Serial.print("null");
  else Serial.print(v, decimals);
  if (!last) Serial.print(',');
}

void printJson() {
  Serial.printf("{\"t\":%lu,", millis());
  Serial.printf("\"radar\":{\"ok\":%d,\"presence\":%d,\"moving\":%d,\"stationary\":%d,"
                "\"mE\":%u,\"sE\":%u,\"mD\":%lu,\"sD\":%lu,\"d\":%lu},",
                radarData.online, radarData.presence, radarData.moving, radarData.stationary,
                radarData.movingEnergy, radarData.stationaryEnergy,
                radarData.movingDistCm, radarData.stationaryDistCm, radarData.distanceCm);
  unsigned long rate = dhtData.totalCount ? dhtData.okCount * 100 / dhtData.totalCount : 0;
  Serial.printf("\"dht\":{\"ok\":%d,", dhtData.online);
  jsonNum("temp", dhtData.tempC, 1, false);
  jsonNum("hum", dhtData.humidity, 1, false);
  Serial.printf("\"rate\":%lu},", rate);
  Serial.printf("\"mlx\":{\"ok\":%d,", mlxData.online);
  jsonNum("obj", mlxData.objectC, 2, false);
  jsonNum("amb", mlxData.ambientC, 2, true);
  Serial.println("}}");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println();
  Serial.println("=== AKILLI BEBEK TAKIP - BIRLESIK SENSOR TESTI ===");
  setupRadar();
  setupMlx();
  setupDht();
}

void loop() {
  updateRadar();  // her döngüde: radar sürekli veri gönderir
  updateMlx();
  updateDht();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= PRINT_INTERVAL_MS) {
    lastPrint = millis();
    printReport();
  }

  static unsigned long lastJson = 0;
  if (millis() - lastJson >= JSON_INTERVAL_MS) {
    lastJson = millis();
    printJson();
  }
}
