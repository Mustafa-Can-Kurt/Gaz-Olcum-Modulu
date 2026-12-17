# Gaz Ölçüm Modülü

ESP32 tabanlı, düşük maliyetli ve taşınabilir bir **gaz ölçüm cihazı**. Ortamdaki karbonmonoksit (CO), metan ve yanıcı gaz seviyesini üç ayrı MQ sensörüyle sürekli ölçer ve 16x2 LCD ekranda gösterir.

## Amaç ve önem

CO ve yanıcı gazlar renksiz ve kokusuzdur; kapalı ortamlarda fark edilmeden birikip zehirlenme, yangın ve patlama riski oluşturabilir. Bu proje, bu gazların varlığını anlık olarak görünür kılan basit, ucuz ve herkesin yapabileceği bir ölçüm modülü sunmayı amaçlar. Donanım tasarımı, yazılım mimarisi ve bağlantı şeması birlikte belgelendiği için hem eğitim hem de geliştirme amacıyla temel olarak kullanılabilir.

## Özellikler

- **MQ7** (CO), **MQ4** (metan) ve **MQ5** (yanıcı gaz) ile eş zamanlı ölçüm
- ESP32-WROOM üzerinde C++ / ESP-IDF ile yazılmış, iki task'lı (örnekleme + ekran) mimari
- I2C 16x2 LCD ekranda sensör sensör dönüşümlü gösterim
- 3B yazdırılabilir kasa (STL), bağlantı şeması ve yazılım diyagramları

## Klasör yapısı

| Klasör | İçerik |
|---|---|
| `Kod/Gaz_Sensor_cpp` | ESP-IDF firmware kaynak kodu |
| `Gaz Ölçüm Modülü Tasarım` | Kasa 3B modelleri (STL) |
| `Bağlantı Şeması` | Fritzing devre şeması |
| `Diyagramlar` | Yazılım mimarisi, sınıf, veri akışı ve donanım diyagramları |
| `Modül resimleri` | Cihazın fotoğrafları |
| `README.pdf` | Ayrıntılı proje dokümanı |

## Derleme

```powershell
cd Kod/Gaz_Sensor_cpp
idf.py set-target esp32
idf.py build
idf.py -p COMx flash monitor
```

> **Uyarı:** Ekrandaki değerler yalnızca fikir verir. Sensörler kalibre edilmeden ppm değerleri anlamlı değildir; cihaz can güvenliği veya alarm amacıyla kullanılmamalıdır.
