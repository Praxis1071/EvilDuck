# EvilDuck S3 — ESP32-S3-N16R8

Cifertech EvilDuck S3'nin ESP32-S3-N16R8 kartına uyarlanmış sürümü.

## Özellikler

- Wi-Fi erişim noktası ve tarayıcı tabanlı kontrol paneli
- Script yükleme, düzenleme, kaydetme, silme ve çalıştırma
- Dahili 16 MB flash üzerinde SPIFFS depolama
- USB HID klavye
- OLED kullanılmaz
- microSD ve USB Mass Storage desteği yoktur
- RGB LED, kartın GPIO eşlemesi doğrulanana kadar tamamen devre dışıdır

Wi-Fi paneli script yönetimi içindir. HID kullanımı için ESP32-S3, hedef bilgisayara USB üzerinden bağlanmalıdır.

## Donanım profili

- ESP32-S3-N16R8
- 16 MB QIO Flash
- 8 MB OPI PSRAM
- USB-OTG / TinyUSB HID
- Özel bölüm tablosu: `partitions_n16r8.csv`

## Derleme

CachyOS üzerinde PlatformIO kurulduktan sonra proje dizininde:

```bash
pio run
```

Script kaynaklarını SPIFFS veri klasörüne eşitleyip imajı oluşturmak için:

```bash
bash EvilDuckS3/scripts/sync_to_data.sh
pio run -t buildfs
```

Firmware'i karta yüklemek için:

```bash
pio run -t upload
```

İlk kurulumda depodaki örnek scriptleri SPIFFS'e yüklemek istersen:

```bash
pio run -t uploadfs
```

Seri port:

```bash
pio device monitor
```

**Not:** SPIFFS dosya yolları en fazla 30 karakter olmalıdır. `uploadfs`, mevcut SPIFFS içeriğini `data/` içeriğiyle değiştirir; kullanıcı scriptlerini korumak için gereksiz yere tekrar çalıştırma.

## Durum

Firmware derlemesi ve SPIFFS imajı GitHub Actions üzerinde başarıyla doğrulandı. Gerçek kart üzerinde USB HID, Wi-Fi ve script çalışma testi henüz yapılmadı.

## Kaynak ve lisans

- Orijinal proje: [Cifertech/EvilDuck](https://github.com/cifertech/EvilDuck)
- Lisans: MIT
