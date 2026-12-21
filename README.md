# EvilDuck S3 — ESP32-S3-N16R8

Cifertech EvilDuck S3'nin ESP32-S3-N16R8 kartı için SPIFFS tabanlı uyarlaması.

## Özellikler

- Wi-Fi erişim noktası ve tarayıcı tabanlı kontrol paneli
- Script yükleme, düzenleme, kaydetme, çalıştırma ve durdurma
- Dahili flash üzerinde SPIFFS depolama
- USB HID klavye
- OLED kullanılmaz
- microSD ve USB Mass Storage desteği bulunmaz
- RGB LED, kartın GPIO bağlantısı doğrulanana kadar devre dışıdır

Wi-Fi paneli script yönetimi içindir. HID işlevi için kartın hedef bilgisayara USB üzerinden bağlanması gerekir.

## Donanım ve derleme

- ESP32-S3-N16R8: 16 MB Flash, 8 MB OPI PSRAM
- PlatformIO
- Kart profili: ESP32-S3 DevKitC-1 uyumlu genel profil
- USB: Native USB / TinyUSB HID
- Flash: QIO, 16 MB
- PSRAM: OPI
- Bölüm tablosu: `partitions_n16r8.csv`

CachyOS üzerinde PlatformIO kurulduktan sonra proje dizininde:

```bash
pio run
```

Firmware'i yüklemek için:

```bash
pio run -t upload
```

Seri günlük:

```bash
pio device monitor
```

**Not:** Kartın USB-C portları ve GPIO eşlemesi üreticiye göre değişebilir. İlk yüklemede USB-UART portunu kullanın; HID için ESP32-S3'ün native USB veri portunu hedef bilgisayara bağlayın. RGB GPIO'su doğrulanmadan etkinleştirilmemelidir.

## Durum

Uyarlama branch'inde geliştirme sürüyor. Derleme ve gerçek kart testi tamamlanmadan kararlı sürüm olarak değerlendirilmemelidir.

## Kaynak ve lisans

- Orijinal proje: [Cifertech/EvilDuck](https://github.com/cifertech/EvilDuck)
- Lisans: MIT
