#!/bin/zsh
# Kullanım:  ./yukle.sh 01_esp32_test
# Sketch'i derler, ESP32'ye yükler ve Serial Monitor'u açar (çıkış: Ctrl+C).
set -e
cd "$(dirname "$0")"

SKETCH="${1:?Kullanim: ./yukle.sh <sketch_klasoru>  (ornek: ./yukle.sh 02_dht22_test)}"
FQBN="esp32:esp32:esp32"

PORT=$(ls /dev/cu.usbserial-* /dev/cu.SLAB_USBtoUART* /dev/cu.wchusbserial* 2>/dev/null | head -1 || true)
if [[ -z "$PORT" ]]; then
  echo "HATA: ESP32 portu bulunamadi. Kabloyu (veri destekli olmali) kontrol edin."
  echo "Mevcut portlar:"; ls /dev/cu.*
  exit 1
fi
echo ">> Port: $PORT"

arduino-cli compile -b "$FQBN" "$SKETCH"
echo ">> Yukleniyor... 'Connecting....' takilirsa ESP32 uzerindeki BOOT butonuna basili tutun."
arduino-cli upload -b "$FQBN" -p "$PORT" "$SKETCH"
echo ">> Serial Monitor (115200). Cikmak icin Ctrl+C"
arduino-cli monitor -p "$PORT" -c baudrate=115200
