# PID Kontrollü Gaz Kelebeği Prototipi

Masa üstünde çalışan bir elektronik gaz kelebeği (drive-by-wire). Pedal yerine bir potansiyometre var. Arduino Uno saniyede 200 kez
PID hesaplıyor, redüktörlü bir DC motor da 3D baskı kelebeği döndürüyor. Sistem önce Simulink'te modellendi, sonra kuruldu, ölçüldü ve modelle karşılaştırıldı.

*Bütün ayrıntılar için: [README.md](README.md) (İngilizce)*

<p align="center"><img src="docs/images/montaj_onizleme.png" alt="Parçaların sanal montajı ve kesiti" width="50%"></p>

Mikrodenetleyiciler dersi dönem sonu projesi, Aralık 2026. Kontrol yaklaşımı önceki projemden geliyor:
[dc-motor-position-control-mbd](https://github.com/semanurkoc11/dc-motor-position-control-mbd).

> **Kapsam.** Bu bir masa üstü prototipidir. Geri getirme yayı ve yedek sensörü yoktur, gerçek bir motorda kullanılmamalıdır.

## Sonuçlar

Gerçek düzenekte basamak testi: 20° → 60° → 20°, Kp 9,1, Ki 0, Kd 0,30.

![Basamak testi](results/01_pid_basamak_testi_kp9.png)

| Hedef | Simulink modeli | Gerçek düzenek |
|---|---|---|
| G1: 0,5 s'den kısa sürede oturma | Geçti | Oturma süresi **ölçülmedi** (%90'a varış 0,31 s) |
| G2: %5'ten az aşım | Geçti | **Sınırda**: 40°'lik adımda 1,9° (yaklaşık %4,8) |
| G3: 1°'den az kalıcı hata | Geçti | **Karşılanmadı**: 60°'de 1,1° |
| G4: dururken salınım olmaması | Geçti | **Karşılanmadı**: 20°'de 18,4° ile 21,9° arasında yavaş salınım |

> **Plakanın konumu.** Kod, veriler ve CAD çizimleri 0° = kapalı, 90° = açık kabul eder. Benim düzeneğimde plaka mile 90° farklı takılı:
> 0°'de yatay durur ve hava yolu açıktır, 90°'de dik durur ve hava yolu kapalıdır. Sunumdaki canlı demo gerçek düzenek gibi çizilmiştir.
> Ölçülen açılar ve kontrol sonuçları bundan etkilenmez.

**Fark nereden geliyor?** Motor yaklaşık PWM 60'ta kalkıyor, ama hız ölçümlerine göre dönmeyi sürdürmek için yaklaşık 30 yetiyor. Kod her zaman 60 eklediği için
kelebek hedefi biraz geçip geri dönüyor. Simulink modelinde iki durum için tek eşik vardı, bu yüzden salınım orada görülmedi.

## Çalıştırma

1. [`cad/stl`](cad/stl) içindeki beş parçayı bas. Baskı ayarları [parça föyünde](cad/gaz_kelebegi_parcalar.pdf).
2. Adaptör **takılı değilken** [`pot_testi`](firmware/pot_testi/pot_testi.ino) kodunu yükle ve üç potu kontrol et.
3. [`motor_testi`](firmware/motor_testi/motor_testi.ino) ile motorun yönünü ve kelebeği oynatan en düşük PWM'i bul.
4. Kendi A1 değerlerini [`pid_kontrol`](firmware/pid_kontrol/pid_kontrol.ino) içindeki `A1_KAPALI`, `A1_ACIK`, `ARALIK_ALT` ve `ARALIK_UST` satırlarına yaz.
5. `pid_kontrol` kodunu yükle, Seri Monitör'ü 115200 baud ile aç, pedalı kapat, adaptörü tak ve `r` gönder. `s` durdurur, `t` basamak testini başlatır.

Test sırasında bir elin adaptör fişinin yanında olsun. Bağlantı tablosu [README.md](README.md#hardware) içinde.

## Klasörler

| Klasör | İçerik |
|---|---|
| `firmware/` | Arduino kodları |
| `cad/` | Parçaların Python kaynağı, STL dosyaları, parça föyü, delik şablonu |
| `data/` | Ölçüm verileri ve [açıklamaları](data/README.md) |
| `results/` | Grafikler ve grafik kodları |
| `simulink/` | Simulink modeli (`.slx`), parametre dosyası, simülasyon grafikleri ve blok şemaları |
| `presentation/` | Canlı sunum. İndirip Chrome ya da Edge ile aç |

## Yapay zekâ kullanımı

Donanım montajı, devre kurulumu, testler ve ölçümler tarafımdan yapıldı. Arduino kodu, CAD kodu, grafikler, sunum ve dokümantasyon Claude (Anthropic) desteğiyle hazırlandı, kod ve parçalar gerçek düzenekte denenerek geliştirildi.

## Lisans

MIT, bkz. [LICENSE](LICENSE).
