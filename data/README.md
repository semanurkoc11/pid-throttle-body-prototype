# Gaz kelebeği prototipi: gerçek ölçümler

Bu klasörde düzenekten alınan gerçek test sonuçları var.

Tarih: 16–17 Aralık 2026. Düzenek: Arduino Uno, L9110S (B kanalı), GA25-370 6 V 60 rpm motor, 6 V 2 A adaptör, mildeki B10K pot (A1).

## Dosyalar

| Dosya | İçerik |
|---|---|
| `pid_basamak_testi_kp9.csv` | PID kapalı çevrim basamak testi, 20° → 60° → 20°, 442 satır, ~10 ms aralık |
| `acik_cevrim_motor_testleri.csv` | PID olmadan sabit PWM ile 7 motor testi (PWM 60, 80, 100, 150; açma ve kapama), 100 ms aralık |
| `sabitler.m` | Ölçülen sabitler ve PID ayarları. MATLAB'da çalıştırınca iki CSV'yi de tablo olarak yükler |
| `screenshots/` | Seri Monitör ve Plotter ekran görüntüleri (ham kanıt, yalnızca ilgili pencereye kırpıldı) |
| `../results/` | Bu verilerden çizilen grafikler ve Python kodları |

## Kalibrasyon

| Değer | Ölçülen |
|---|---|
| A1 tam kapalı (0°) | 582 (581–583) |
| A1 tam açık (90°) | 932 (931–933) |
| Çevirme | açı = (A1 − 582) × 90 / 350, yaklaşık 3,9 sayı/derece |
| Güvenli A1 aralığı | 570–945 (dışı arıza) |
| Pedal (A0) | 0–1023 tam aralık, kodda 20–1000 → 0°–90° |

> **Plakanın konumu:** Bu dosyada ve verilerde "kapalı" 0°, "açık" 90° demektir; "açma" açının büyüdüğü yöndür. Gerçek düzenekte plaka mile 90° farklı takılı:
> 0°'de yatay (hava yolu açık), 90°'de dik (hava yolu kapalı) durur. Ölçülen açılar, hızlar ve kontrol sonuçları bundan etkilenmez.

## Açık çevrim motor testleri (16 Aralık)

Kod: `motor_testi.ino` sürüm 3. Motor 1 s boyunca ya da yazılım sınırına gelene kadar sabit PWM ile sürüldü.

| Test | Başlangıç → bitiş (A1) | En yüksek hız | Bitiş sebebi |
|---|---|---|---|
| Açma PWM 150 | 759 → 882, sonra 932 | 147 °/s | açık sınır (880), sonra fren |
| Kapama PWM 150 | 932 → 627, sonra 583 | 159 °/s | kapalı sınır (620), sonra fren |
| Açma PWM 100 | 759 → 886, sonra 918 | 93 °/s | açık sınır, sonra fren |
| Açma PWM 80 | 759 → 907, sonra 918 | 67 °/s | açık sınır, sonra fren |
| Kapama PWM 80 | 916 → 722, sonra 700 | 72 °/s | 1 s doldu |
| Açma PWM 60 | 759 → 843 | 41 °/s | 1 s doldu |
| Kapama PWM 60 | 859 → 768, sonra 754 | 41 °/s | 1 s doldu |

Çıkan sonuçlar:
- **Kalkış eşiği:** İki yönde de yaklaşık PWM 60. Bunun altında kelebek kıpırdamıyor (statik sürtünme).
- **Hız neredeyse doğrusal:** Kapama yönünde hız ≈ 1,3 × (PWM − 30) °/s. Açma yönü biraz daha yavaş.
- **Hız tavanı bilinmiyor:** PID testinde PWM 186–192 ile hız en az 150–180 °/s ölçüldü. Bu testte kararlı hıza ulaşılmadığı için PWM 150 üstünde bir tavan olup olmadığı söylenemez.
- **Fren sonrası kayma:** PWM 150'de 44–50 sayı (≈12°), PWM 100'de ≈32 sayı (≈8°), PWM 80'de ≈11 sayı (≈3°).
- **Motorun etiket hızı** 60 rpm = 360 °/s (yüksüz, tam 6 V).

Bu veriyi kullanırken dikkat:
- Satırlar 100 ms arayla yazıldı. Motorun başladığı an ile ilk satır arasında 0–100 ms belirsizlik var.
- İlk 200 ms'de PWM yarıdan başlayıp hedefe çıkıyor (yumuşak kalkış).
- Sınıra 100 sayı kala PWM, hedefin %60'ına kadar düşürülüyor (açmada 780'in üstü, kapamada 720'nin altı). Bu yüzden açma testlerinin son kısmı tam sabit PWM değil. En temiz veri kapama PWM 60 ve PWM 80 testleri.
- A1 değerleri 4 örnekli ortalama (20 ms) ile filtrelenmiş.

## PID basamak testi (17 Aralık)

Kod: `pid_kontrol.ino` sürüm 1.4, `t` komutu. Kp 9,1, Ki 0, Kd 0,30, PWM_MIN 60.

Hedef: 0–1 s arası 20°, 1–3 s arası 60°, 3–5 s arası 20°. Hedef yazılımda en fazla 180 °/s ile değiştiği için basamak değil, 0,22 s'lik rampa.

| | 20° → 60° | 60° → 20° |
|---|---|---|
| Hedefin %90'ına varış | 0,31 s | 0,31 s |
| %10–%90 yükselme süresi | 0,21 s | 0,20 s |
| Aşım | 1,9° | 1,8° |
| Kalıcı hata | 1,1° (58,9°'de sabit) | ±1,5° içinde gidip gelme |
| En büyük PWM | 186 | −192 |

Gözlemler:
- Kelebek hedef rampasını yaklaşık 0,1 s geriden izliyor.
- 60°'de kelebek ölü bölge içinde sabit duruyor.
- 20°'de 18,4° ile 21,9° arasında yavaş bir salınım var (yaklaşık 0,5–1 s periyot). Sebep sürtünme: motor PWM 60'ın altında kalkmıyor, kalkınca ±1,5° ölü bölgenin öbür ucuna kadar kayıyor. Bu, sürtünmeli sistemlerde bilinen "limit cycle" davranışı.

CSV sütunları: `t_ms` (test başından ms), `hedef` (°), `aci` (8 örnekli ortalama ile filtrelenmiş açı, °), `pwm` (−200…200, + açar, − kapatır, 0 = fren).

## PID kodunun ayarları (sürüm 1.4)

| Ayar | Değer |
|---|---|
| Döngü süresi | 5 ms |
| A1 filtresi | 8 örnek hareketli ortalama (40 ms) |
| Kp | A2 potundan 0–15, testte 9,1 PWM/derece |
| Ki | 0 |
| Kd | 0,30 PWM/(derece/s), türev ölçümden alınır |
| Sürtünme payı | çıkış = yön × (60 + \|u\|) |
| Kalkış yardımı | kıpırdamazsa her 50 ms +5 PWM, en fazla +40 |
| Ölü bölge | \|hata\| < 0,8° olunca fren, > 1,5° olunca tekrar sür |
| PWM sınırı | 200, uçlara 10°'den yakınsa 90 |
| PWM artış hızı | her 5 ms'de en fazla +8 |
| Hedef hız sınırı | 180 °/s, hedef aralığı 2°–88° |

## Ekran görüntüleri

- `acik_cevrim_01` … `07`: yukarıdaki açık çevrim tablosunun ham Seri Monitör görüntüleri.
- `pid_01` … `03`: pedalla 2°'den 88°'e takip (yazı modu, Kp 11,1).
- `pid_04` … `08`: Serial Plotter görüntüleri (pedal hareketleri sırasında Hedef, Gerçek, PWM).

## Ölçülmeyenler

- Motorun durma (stall) akımı ve sargı direnci ölçülmedi.
- Motor ve kelebeğin ataleti ölçülmedi. Modelde bu değerler basamak testi ve açık çevrim verisine uydurularak bulunmalı.
