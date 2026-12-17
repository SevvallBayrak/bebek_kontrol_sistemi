/*
  Adım 3 - ESP32 temel test
  - Kart üzerindeki mavi LED'i (GPIO2) yakıp söndürür.
  - Çip bilgilerini Serial Monitor'a yazar (115200 baud).
  Sensör pinlerine dokunmaz; sensörler takılıyken yüklenebilir.
*/

const int LED_PIN = 2;  // DevKit V1 dahili mavi LED

void setup() {
  Serial.begin(115200);
  delay(1000);
  pinMode(LED_PIN, OUTPUT);

  Serial.println();
  Serial.println("=== ESP32 TEMEL TEST ===");
  Serial.printf("Cip modeli     : %s (rev %d)\n", ESP.getChipModel(), ESP.getChipRevision());
  Serial.printf("Cekirdek sayisi: %d\n", ESP.getChipCores());
  Serial.printf("CPU frekansi   : %lu MHz\n", (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash boyutu   : %lu MB\n", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf("Bos RAM (heap) : %lu bayt\n", (unsigned long)ESP.getFreeHeap());
  uint64_t mac = ESP.getEfuseMac();
  Serial.printf("Cip ID (MAC)   : %04X%08lX\n", (uint16_t)(mac >> 32), (unsigned long)mac);
  Serial.println("LED her saniye yanip sonecek. Test BASARILI.");
}

void loop() {
  static unsigned long counter = 0;
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
  Serial.printf("Calisiyor... %lu sn\n", ++counter);
}
