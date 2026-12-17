/*
  ESP32 UART2 (GPIO16/17) sağlık testi - radar bağlantısı öncesi
  Hazırlık: TÜM sensörleri çıkarın. Tek bir jumper ile RX2 (GPIO16) <-> TX2 (GPIO17) bağlayın.
  1) GPIO16 ve GPIO17'nin dahili pull-up/pull-down ile doğru seviye okuduğunu kontrol eder
     (pin hasarlıysa veya kısa devredeyse hep aynı seviyeyi okur).
  2) TX2'den gönderilen baytların RX2'den geri okunup okunmadığını kontrol eder (256000 baud).
*/
void pinCheck(int pin) {
  pinMode(pin, INPUT_PULLUP);   delay(5); int pu = digitalRead(pin);
  pinMode(pin, INPUT_PULLDOWN); delay(5); int pd = digitalRead(pin);
  Serial.printf("GPIO%d pullup:%d pulldown:%d\n", pin, pu, pd);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== UART2 LOOPBACK TEST ===");
  // Jumper takılıyken iki pin birbirine bağlı: birini sürüp diğerini okuruz
  pinMode(17, OUTPUT);
  digitalWrite(17, HIGH); pinMode(16, INPUT_PULLDOWN); delay(5); int h = digitalRead(16);
  digitalWrite(17, LOW);  pinMode(16, INPUT_PULLUP);   delay(5); int l = digitalRead(16);
  Serial.printf("GPIO17->GPIO16 seviye testi: HIGH->%d LOW->%d  %s\n", h, l,
                (h == 1 && l == 0) ? "OK" : "HATA (jumper yok ya da pin hasarli)");
  pinMode(17, INPUT);
  pinCheck(16);
  pinCheck(17);

  Serial2.begin(256000, SERIAL_8N1, 16, 17);
  delay(50);
  while (Serial2.available()) Serial2.read();
  const char *msg = "LOOPBACK-1234567890";
  Serial2.print(msg);
  Serial2.flush();
  delay(50);
  String got;
  while (Serial2.available()) got += (char)Serial2.read();
  Serial.printf("Gonderilen: %s\nAlinan   : %s\nSONUC: %s\n", msg, got.c_str(),
                got == msg ? "UART2 SAGLAM" : "UART2 HATALI");
}

void loop() {}
