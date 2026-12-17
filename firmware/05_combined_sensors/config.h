#pragma once
// ===== Pin bağlantıları (donanımda yapılan bağlantılarla birebir) =====
// HLK-LD2410B radar (UART2)
#define RADAR_RX_PIN 16      // ESP32 RX2 <- radar TX
#define RADAR_TX_PIN 17      // ESP32 TX2 -> radar RX
#define RADAR_BAUD   256000

// MLX90614 (I2C)
#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22

// DHT22
#define DHT_PIN  4
#define DHT_TYPE DHT22

// ===== Zamanlamalar (ms) =====
#define MLX_INTERVAL_MS        1000   // yüzey sıcaklığı okuma aralığı
#define DHT_INTERVAL_MS        2500   // DHT22 en az 2 sn aralık ister
#define PRINT_INTERVAL_MS      2000   // Serial Monitor okunabilir rapor aralığı
#define JSON_INTERVAL_MS       500    // canlı panel için JSON satırı aralığı ({...} ile başlar)
#define RADAR_TIMEOUT_MS       3000   // bu süre veri gelmezse radar "kopuk"
#define SENSOR_FAIL_LIMIT      3      // art arda bu kadar hata -> sensör "kopuk"
#define MLX_RETRY_MS           5000   // MLX kopuksa yeniden başlatma aralığı
