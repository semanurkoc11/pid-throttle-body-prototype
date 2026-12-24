# Simulink

Model `gaz_kelebegi_v1`: hedef → kontrolcü (PID, 5 ms) → tesis (motor, redüktör, kelebek) → sensör (pot ve ADC).

**Çalıştırma:** `gaz_kelebegi_v1.slx` dosyasını MATLAB/Simulink R2026a ya da daha yeni bir sürümle aç ve Run'a bas.
Model, parametreleri `init_gaz_kelebegi_v1.m` dosyasından kendisi yükler. Bu yüzden iki dosya aynı klasörde kalmalı.
Bir değeri değiştirmek için init dosyasını düzenle, çünkü dosya her simülasyonda yeniden çalışır.

Init dosyasındaki değerler ölçümden önceki tahminlerdir. Başlangıç kazançları da (Kp 5) yalnızca modeli denemek içindir, son ayar değildir.
Dosyadaki açıklamalarda geçen `varsayimlar.md` bu repoda yok.

**Arduino kodundan farkları:** Modelde açı filtresi 4 örnek, yeniden sürme eşiği 1,2° ve PWM sınırı 255. Arduino kodunda (sürüm 1.4) bunlar 8 örnek, 1,5° ve 200.
Hedef hız sınırı, PWM artış sınırı ve kalkış yardımı da modelde yok.
Gerçek düzenekte Kp 9,1, Ki 0, Kd 0,30 kullanıldı.

| Dosya | İçerik |
|---|---|
| `gaz_kelebegi_v1.slx` | Simulink modeli |
| `init_gaz_kelebegi_v1.m` | Modelin parametreleri |
| `model_view/` | Modelin blok şemaları. `.slx` içindeki blok ve bağlantılardan yeniden çizildi, Simulink ekran görüntüsü değildir. `2_kontrolcu.png` okunması kolay olsun diye yeniden yerleştirildi ve renkli gruplara ayrıldı |
| `d2_dogrulama.png` | Modelin doğrulama testleri |
| `d3_tarama.png` | Altı PID ayarının karşılaştırması |
| `d4a_tarama.png` | İki aday ayarın farklı kalkış eşikleriyle denenmesi |
| `d5_karsilastirma.png` | Ölçülen K = 1,3 ile modelin gerçek ölçümle karşılaştırılması |
| `A6_P60_S10_80_grafik.png` | 10° → 80° basamak yanıtı |

Ölçümden önceki varsayım K = 1,7 (°/s)/PWM idi: 330 / (255 − 60). Ölçümde yaklaşık 1,3 çıktı.
