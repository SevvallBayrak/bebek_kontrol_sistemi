/*
  HLK-LD2410B radar teşhis aracı
  1) GPIO16 ve GPIO17 hatlarının seviyesi ve hareketliliği (radar TX boşta HIGH olur, veri gelirken kenar üretir)
  2) Farklı baud hızlarında ve normal/ters pin düzeninde ham bayt dinleme
     LD2410 veri çerçevesi F4 F3 F2 F1 ile, komut cevabı FD FC FB FA ile başlar.
*/
int edges(int pin, int ms) {
  pinMode(pin, INPUT);
  int last = digitalRead(pin), n = 0;
  unsigned long end = millis() + ms;
  while (millis() < end) { int v = digitalRead(pin); if (v != last) { n++; last = v; } }
  return n;
}
void level(int pin) {
  pinMode(pin, INPUT_PULLDOWN); delay(5); int pd = digitalRead(pin);
  pinMode(pin, INPUT_PULLUP);   delay(5); int pu = digitalRead(pin);
  Serial.printf("GPIO%d pulldown:%d pullup:%d  500ms kenar:%d\n", pin, pd, pu, edges(pin, 500));
}
void listen(long baud, int rx, int tx) {
  Serial2.end();
  Serial2.begin(baud, SERIAL_8N1, rx, tx);
  delay(30);
  while (Serial2.available()) Serial2.read();
  unsigned long end = millis() + 400;
  uint8_t buf[48]; int n = 0, total = 0; bool hdr = false; uint8_t prev[3] = {0,0,0};
  while (millis() < end) {
    while (Serial2.available()) {
      uint8_t b = Serial2.read(); total++;
      if (n < 48) buf[n++] = b;
      if (prev[0] == 0xF4 && prev[1] == 0xF3 && prev[2] == 0xF2 && b == 0xF1) hdr = true;
      prev[0] = prev[1]; prev[1] = prev[2]; prev[2] = b;
    }
  }
  Serial.printf("baud %6ld RX=GPIO%d: %4d bayt %s |", baud, rx, total, hdr ? "<< LD2410 CERCEVESI BULUNDU" : "");
  for (int i = 0; i < n && i < 20; i++) Serial.printf(" %02X", buf[i]);
  Serial.println();
}
void setup() {
  Serial.begin(115200); delay(1000);
  Serial.println("\n=== RADAR TESHIS ===");
  level(16); level(17);
  long bauds[] = {256000, 115200, 57600, 460800, 38400, 9600};
  for (long b : bauds) listen(b, 16, 17);
  Serial.println("-- ters pin duzeni --");
  listen(256000, 17, 16);
  listen(115200, 17, 16);
  Serial.println("TESHIS BITTI");
}
void loop() {}
