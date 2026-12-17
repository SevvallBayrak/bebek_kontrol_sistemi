#!/bin/zsh
# Canlı paneli yerel olarak başlatır ve Chrome'da açar.
# Web Serial yalnızca güvenli adreslerde (localhost) çalışır; bu yüzden küçük bir yerel sunucu kullanılır.
# Durdurmak için: Ctrl+C
cd "$(dirname "$0")"
PORT=8765
echo ">> Panel: http://localhost:$PORT  (durdurmak icin Ctrl+C)"
echo ">> Not: Arduino IDE Serial Monitor aciksa kapatin; port ayni anda tek uygulamaya acilir."
( sleep 1; open -a "Google Chrome" "http://localhost:$PORT" ) &
python3 -m http.server $PORT --bind 127.0.0.1
