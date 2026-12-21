EvilDuck S3 script kütüphanesi
==============================

Dizinler
  demos/      Örnek özellik scriptleri
  windows/    Windows scriptleri
  linux/      Linux scriptleri
  macos/      macOS scriptleri
  advanced/   Değişkenler, koşullar, döngüler ve SPIFFS işlemleri

Depolama
--------
Scriptler ESP32-S3 dahili flash belleğinde SPIFFS ile saklanır.
Web panelinden .txt/.duck dosyaları yüklenebilir, düzenlenebilir,
kaydedilebilir, listelenebilir, silinebilir ve çalıştırılabilir.

Depo kök dizininden script kaynaklarını SPIFFS klasörüne eşitlemek ve
dosya sistemi imajını oluşturmak için:
  bash EvilDuckS3/scripts/sync_to_data.sh
  pio run -e esp32-s3-n16r8 -t buildfs
  pio run -e esp32-s3-n16r8 -t uploadfs

Firmware, ilk açılışta temel örnek scriptleri otomatik yükler.

SPIFFS dosya yolu klasör ve uzantı dahil en fazla 30 karakter olmalıdır.

Scriptleri yalnızca sahibi olduğun veya test iznin bulunan sistemlerde çalıştır.
