# EvilDuck S3 — ESP32-S3-N16R8

Cifertech EvilDuck S3 projesinin ESP32-S3-N16R8 geliştirme kartına uyarlanması.

Bu fork'un hedefi, microSD kart gerektirmeyen; dahili flash belleği ve Wi-Fi web arayüzünü kullanan, bağımsız bir ESP32-S3 sürümü hazırlamaktır.

## Hedef donanım

- **Kart:** ESP32-S3-N16R8
- **Flash:** 16 MB
- **PSRAM:** 8 MB
- **Kontrol:** Wi-Fi erişim noktası ve web arayüzü
- **Depolama:** Dahili flash / SPIFFS
- **USB:** Yerel USB HID
- **Ekran:** OLED kullanılmayacak

## Hedeflenen özellikler

- Tarayıcı üzerinden web kontrol paneline erişim
- Script yükleme, düzenleme ve dahili belleğe kaydetme
- Script çalıştırma ve durdurma
- Çalışma durumu ve günlük kayıtlarını görüntüleme
- USB üzerinden HID klavye işlevi
- Kart üzerindeki RGB LED'in desteklenmesi (GPIO eşlemesi doğrulandıktan sonra)

## Uyarlama kapsamı

- microSD ve SD kart bağımlılıklarının kaldırılması
- USB Mass Storage işlevinin kaldırılması
- SPIFFS tabanlı depolamanın korunması
- ESP32-S3-N16R8 için derleme ve bellek ayarlarının yapılması
- GPIO ve USB yapılandırmasının geliştirme kartına göre doğrulanması

## Kullanım notu

Wi-Fi web arayüzü kontrol ve script yönetimi içindir. USB HID işlevinin çalışması için ESP32-S3 kartının hedef bilgisayara USB üzerinden bağlanması gerekir.

## Durum

<em>Uyarlama çalışması devam ediyor. Bu dal henüz tamamlanmış veya donanım üzerinde test edilmiş bir firmware sürümü değildir.</em>

## Kaynak

- Orijinal proje: [Cifertech/EvilDuck](https://github.com/cifertech/EvilDuck)
- Lisans: MIT — ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.
