# IoT Tabanlı Akıllı Bebek Takip ve Uyku Analiz Sistemi

Eğitim amaçlı prototip; tıbbi cihaz değildir. Uyku/uyanıklık durumları **tahmindir**.
Radar bebeği başka insanlardan ayırt edemez; MLX90614 **yüzey** sıcaklığı ölçer, vücut iç sıcaklığını değil.

## Kurulu ortam

| Bileşen | Sürüm |
|---|---|
| Arduino IDE | 2.3.11 (`/Applications/Arduino IDE.app`) |
| arduino-cli | 1.6.0 |
| ESP32 kart paketi (Espressif) | esp32:esp32 4.0.0 — kart: **ESP32 Dev Module** |
| DHT sensor library (Adafruit) | 1.4.7 (+ Adafruit Unified Sensor 1.2.0) |
| Adafruit MLX90614 Library | 2.1.7 (+ Adafruit BusIO 1.17.4) |
| MyLD2410 (HLK-LD2410B) | 1.2.8 |

## Pin bağlantıları (değiştirilmeyecek)

| Sensör | Sensör pini | ESP32 |
|---|---|---|
| HLK-LD2410B | VCC / GND | VIN (5V) / GND |
| | TX → | GPIO16 (RX2) |
| | RX ← | GPIO17 (TX2) |
| MLX90614 | VIN / GND | 3V3 / GND |
| | SDA / SCL | GPIO21 / GPIO22 |
| DHT22 | 1 VCC / 2 DATA / 4 GND | 3V3 / GPIO4 / GND |

## Klasör yapısı

```
asp32/
├── README.md
├── .gitignore
└── firmware/
    ├── yukle.sh                  # derle + yükle + Serial Monitor
    ├── 01_esp32_test/            # Adım 3: LED + çip bilgisi
    ├── 02_dht22_test/            # Adım 4
    ├── 03_mlx90614_test/         # Adım 5 (I2C taraması dahil)
    ├── 04_ld2410_test/           # Adım 6
    ├── 05_combined_sensors/      # Adım 7-8: üç sensör birlikte
    │   ├── 05_combined_sensors.ino
    │   └── config.h              # pinler ve zamanlamalar
    ├── 97_radar_teshis/          # radar: hat seviyesi, baud ve ham çerçeve kontrolü
    ├── 98_uart2_loopback/        # GPIO16-17 jumper ile UART2 sağlık testi
    └── 99_i2c_teshis/            # MLX90614 / I2C hat ve adres teşhisi
```

## ⚠️ HLK-LD2410B pin sırası (kartta isim yazmaz, sadece "1" işareti var)

| Pin | Sinyal | ESP32 |
|---|---|---|
| 1 (kare ped, "1" yazan) | OUT | boş |
| 2 | TX | RX2 (GPIO16) |
| 3 | RX | TX2 (GPIO17) |
| 4 | GND | GND |
| 5 (kondansatör yanındaki) | VCC | VIN (5V) |

LD2410C'nin sırası farklıdır (VCC-GND-TX-RX-OUT). Ters bağlantı ESP32'yi ısıtır/duman çıkarır.

## Yükleme

**Terminal:** `cd firmware && ./yukle.sh 01_esp32_test`

**Arduino IDE:** File → Open → ilgili `.ino` → Tools → Board: *ESP32 Dev Module*, Port: `/dev/cu.usbserial-…`
→ Upload (→) → Tools → Serial Monitor, **115200 baud**.

"Connecting……" aşamasında takılırsa ESP32 üzerindeki **BOOT** butonunu yükleme başlayana kadar basılı tutun.

## Test sırası ve beklenen çıktı

| Sketch | Beklenen | Sorun varsa |
|---|---|---|
| 01_esp32_test | Çip: ESP32-D0WD…, mavi LED yanıp söner | Port yok → veri kablosu; yükleme hatası → BOOT butonu |
| 02_dht22_test | `Oda sicakligi: 23.4 C \| Nem: %45.0`, başarı ≥ %90 | Sürekli HATA → pin sırası; düşük başarı → 10 kΩ pull-up |
| 03_mlx90614_test | `Cihaz bulundu: 0x5A`, yüzey ≈ oda sıcaklığı, ele tutunca ~30–35 °C | Cihaz yok → SDA/SCL yer değişmiş olabilir |
| 04_ld2410_test | `Radar baglandi`, önünde hareket edince HAREKETLI enerji artar | Veri yok → TX/RX çapraz mı, VCC 5V mu |
| 05_combined_sensors | Üç satır da `OK` | İlgili ayrı testi tekrar çalıştırın |

## Canlı panel (USB üzerinden, Wi-Fi/Firebase gerekmez)

1. ESP32'ye `05_combined_sensors` yüklü olmalı (saniyede 2 JSON satırı gönderir).
2. Arduino IDE Serial Monitor **kapalı** olmalı (port aynı anda tek uygulamaya açılır).
3. `./canli-panel/baslat.sh` → Chrome'da `http://localhost:8765` açılır.
4. **ESP32'ye Bağlan** → listeden `CP2102 … (cu.usbserial-0001)` seç → **Bağlan**.

Safari Web Serial desteklemez; Chrome veya Edge kullanın.
