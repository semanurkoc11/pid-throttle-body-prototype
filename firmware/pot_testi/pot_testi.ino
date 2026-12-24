/*
  ============================================================================
  Gaz Kelebegi Prototipi - 1. ASAMA: Potansiyometre Okuma Testi
  ============================================================================
  Bu kodun amaci:
    1) Uc potun (A0 pedal, A1 kelebek, A2 Kp) dogru baglandigini gormek
    2) Her potun 0-1023 arasinda duzgun, ziplamadan degistigini kontrol etmek
    3) Gurultuyu olcmek ve 4 ornekli filtrenin etkisini gormek
    4) Asil kodda kullanilacak 5 ms'lik micros() dongusunu denemek
    5) D8'deki ariza LED'inin baglantisini test etmek
    6) Montajda kelebek potunu ortalamak (kelebek 45 derecede iken A1 ~ 512)

  Gerekenler: Arduino Uno, USB kablosu, 3 pot, LED + 220 ohm.
  Adaptor, L9110 ve motor GEREKMEZ. Arduino sadece USB'den beslenir.

  Kullanim:
    - Kodu yukle, Araclar > Seri Cizici (Serial Plotter) ac, hizi 115200 yap.
    - Ozet tablo icin Seri Port Ekrani'ni (Serial Monitor) ac ve "t" gonder.
    - Tablodaki "Gurultu" sutunu son 1 saniyedeki en buyuk - en kucuk farkidir.
      Sadece pota DOKUNMADAN bakildiginda anlamlidir (ham / filtreli).

  Seri port komutlari (115200 baud):
    g  -> Grafik modu (Serial Plotter icin, acilista bu mod secili)
    t  -> Tablo modu (Serial Monitor icin, saniyede bir ozet)
    s  -> En kucuk / en buyuk degerleri sifirla
    l  -> LED'i yak / sondur

  Not: Harici kutuphane kullanilmadi. delay() hicbir yerde kullanilmadi.
  ============================================================================
*/

// ------------------------- PINLER -------------------------
const uint8_t PIN_PEDAL   = A0;   // Pedal potansiyometresi (hedef aci)
const uint8_t PIN_KELEBEK = A1;   // Kelebek konum potansiyometresi (gercek aci)
const uint8_t PIN_KP      = A2;   // Kp ayar potansiyometresi (sunum icin)
const uint8_t PIN_LED     = 8;    // Ariza LED'i (220 ohm direncle GND'ye)

// ----------------------- ZAMANLAMA ------------------------
const unsigned long TS_US       = 5000UL;  // Ornekleme periyodu: 5 ms (200 Hz)
const uint8_t       GRAFIK_BOLEN = 4;      // Grafik her 4 dongude bir yazilir (20 ms)
const uint16_t      PENCERE      = 200;    // Ozet penceresi: 200 dongu = 1 saniye
const unsigned long LED_ADIM_MS  = 200UL;  // Acilistaki LED yanip sonme adimi

// ------------------------ FILTRE --------------------------
const uint8_t FILTRE_N = 4;               // Hareketli ortalama ornek sayisi
const uint8_t KANAL_SAYISI = 3;

// Bir pot kanalinin butun bilgileri tek yerde tutulur.
struct Kanal {
  uint8_t     pin;
  const char* ad;                  // Tabloda gorunen ad
  uint16_t    tampon[FILTRE_N];    // Son FILTRE_N ham okuma (halka tampon)
  uint16_t    toplam;              // Tampondaki degerlerin toplami
  uint8_t     indeks;              // Tamponda siradaki yazma yeri
  uint16_t    ham;                 // Son ham okuma (0-1023)
  uint16_t    filtreli;            // Hareketli ortalama sonucu
  uint16_t    enKucuk, enBuyuk;    // Acilistan (ya da 's' komutundan) beri ham min/max
  uint16_t    pMinH, pMaxH;        // 1 s'lik pencerede ham min/max
  uint16_t    pMinF, pMaxF;        // 1 s'lik pencerede filtreli min/max
  uint16_t    gurultuHam;          // Son pencerenin ham tepe-tepe degisimi
  uint16_t    gurultuFiltreli;     // Son pencerenin filtreli tepe-tepe degisimi
};

Kanal kanallar[KANAL_SAYISI] = {
  { PIN_PEDAL,   "A0 Pedal  " },
  { PIN_KELEBEK, "A1 Kelebek" },
  { PIN_KP,      "A2 Kp     " },
};

// ----------------------- DURUM ----------------------------
enum CiktiModu { MOD_GRAFIK, MOD_TABLO };
CiktiModu ciktiModu = MOD_GRAFIK;

unsigned long sonrakiZaman   = 0;   // Bir sonraki dongunun baslama zamani (us)
uint8_t       grafikSayac    = 0;
uint16_t      pencereSayac   = 0;
unsigned long enUzunSure     = 0;   // Pencere icindeki en uzun dongu suresi (us)
unsigned long sonEnUzunSure  = 0;   // Son tamamlanan pencerenin en uzun suresi
unsigned long asimSayisi     = 0;   // 5 ms'ye sigmayan dongu sayisi (toplam)
int8_t        tabloSatir     = -1;  // Yazilacak tablo satiri (-1: yazilacak satir yok)
uint8_t       yardimSatir    = 0;   // Yazilacak komut listesi satiri (0: yok)

bool          ledDurum       = false;
uint8_t       ledAcilisAdim  = 6;   // Acilista 3 kez yanip soner (6 durum degisimi)
unsigned long ledSonDegisim  = 0;

// ------------------- YARDIMCI FONKSIYONLAR -------------------

// Sayiyi saga yasli, sabit genislikte yazar (tablo sutunlari hizali dursun diye).
void sayiYaz(unsigned long deger, uint8_t genislik) {
  uint8_t basamak = 1;
  unsigned long t = deger;
  while (t >= 10) { t /= 10; basamak++; }
  for (uint8_t i = basamak; i < genislik; i++) Serial.print(' ');
  Serial.print(deger);
}

// Kanalin filtre tamponunu ve istatistiklerini ilk okumayla doldurur.
// Boylece filtre 0'dan baslayip yavasca yukselmez.
void kanalBaslat(Kanal &k) {
  uint16_t ilk = analogRead(k.pin);
  for (uint8_t i = 0; i < FILTRE_N; i++) k.tampon[i] = ilk;
  k.toplam = ilk * FILTRE_N;          // En fazla 1023 * 4 = 4092, uint16_t'ye sigar
  k.indeks = 0;
  k.ham = k.filtreli = ilk;
  k.enKucuk = k.enBuyuk = ilk;
  k.pMinH = k.pMaxH = k.pMinF = k.pMaxF = ilk;
  k.gurultuHam = k.gurultuFiltreli = 0;
}

// Kanali bir kez okur, filtreler ve istatistikleri gunceller.
// Her dongude her kanal SADECE BIR KEZ okunur (bir analogRead ~0,11 ms surer).
void kanalOku(Kanal &k) {
  k.ham = analogRead(k.pin);

  // 4 ornekli hareketli ortalama: en eski degeri cikar, yenisini ekle.
  k.toplam = k.toplam - k.tampon[k.indeks] + k.ham;
  k.tampon[k.indeks] = k.ham;
  k.indeks = (k.indeks + 1) % FILTRE_N;
  k.filtreli = (k.toplam + FILTRE_N / 2) / FILTRE_N;   // Yuvarlayarak bol

  if (k.ham < k.enKucuk) k.enKucuk = k.ham;
  if (k.ham > k.enBuyuk) k.enBuyuk = k.ham;
  if (k.ham < k.pMinH) k.pMinH = k.ham;
  if (k.ham > k.pMaxH) k.pMaxH = k.ham;
  if (k.filtreli < k.pMinF) k.pMinF = k.filtreli;
  if (k.filtreli > k.pMaxF) k.pMaxF = k.filtreli;
}

// 1 saniyelik pencere bitince gurultuyu hesaplar ve pencereyi sifirlar.
void pencereKapat(Kanal &k) {
  k.gurultuHam      = k.pMaxH - k.pMinH;
  k.gurultuFiltreli = k.pMaxF - k.pMinF;
  k.pMinH = k.pMaxH = k.ham;
  k.pMinF = k.pMaxF = k.filtreli;
}

// Serial Plotter icin tek satir: etiket:deger,etiket:deger
// Alt ve Ust sabit cizgileri grafigin olcegini 0-1023'te sabit tutar.
// Satir en fazla 48 karakter; 64 baytlik gonderme tamponuna sigar, donguyu bekletmez.
void grafikYaz() {
  if (Serial.availableForWrite() < 50) return;   // Tampon doluysa bu kareyi atla
  Serial.print(F("Pedal:"));   Serial.print(kanallar[0].filtreli);
  Serial.print(F(",Kelebek:")); Serial.print(kanallar[1].filtreli);
  Serial.print(F(",Kp:"));      Serial.print(kanallar[2].filtreli);
  Serial.println(F(",Alt:0,Ust:1023"));
}

// Komut listesini her dongude bir satir olarak yazar (tablo moduna gecince).
void yardimSatiriYaz() {
  if (Serial.availableForWrite() < 50) return;
  if (yardimSatir == 3)      Serial.println(F("Gaz kelebegi - pot okuma testi"));
  else if (yardimSatir == 2) Serial.println(F("Komutlar  g grafik, t tablo"));
  else                       Serial.println(F("          s min max sifirla, l LED"));
  yardimSatir--;
}

// Tablo, her dongude en fazla BIR satir yazilarak gonderilir.
// Boylece uzun bir metin 5 ms'lik donguyu bekletmez.
void tabloSatiriYaz() {
  if (tabloSatir < 0) return;
  if (Serial.availableForWrite() < 50) return;   // Tampon bosalana kadar bekle

  if (tabloSatir == 0) {
    Serial.println();
    Serial.println(F("Kanal        Ham Filt  Min  Max  Gurultu"));
  } else if (tabloSatir <= KANAL_SAYISI) {
    Kanal &k = kanallar[tabloSatir - 1];
    Serial.print(k.ad);
    sayiYaz(k.ham, 5);
    sayiYaz(k.filtreli, 5);
    sayiYaz(k.enKucuk, 5);
    sayiYaz(k.enBuyuk, 5);
    sayiYaz(k.gurultuHam, 5);
    Serial.print(F(" /"));
    sayiYaz(k.gurultuFiltreli, 2);
    Serial.println();
  } else {
    Serial.print(F("Dongu en uzun "));
    Serial.print(sonEnUzunSure);
    Serial.print(F(" us, asim "));
    Serial.println(asimSayisi);
    tabloSatir = -1;           // Tablo bitti
    return;
  }
  tabloSatir++;
}

// Seri porttan gelen tek harfli komutlari isler.
void komutOku() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';   // Buyuk harfi kucuge cevir
    switch (c) {
      case 'g':
        ciktiModu = MOD_GRAFIK;
        tabloSatir = -1;
        yardimSatir = 0;
        break;
      case 't':
        if (ciktiModu != MOD_TABLO) yardimSatir = 3;   // Once komut listesini yaz
        ciktiModu = MOD_TABLO;
        break;
      case 's':
        for (uint8_t i = 0; i < KANAL_SAYISI; i++) {
          kanallar[i].enKucuk = kanallar[i].enBuyuk = kanallar[i].ham;
        }
        break;
      case 'l':
        ledAcilisAdim = 0;        // Acilis yanip sonmesini durdur
        ledDurum = !ledDurum;
        digitalWrite(PIN_LED, ledDurum ? HIGH : LOW);
        break;
      default:
        break;                     // Satir sonu ve diger karakterler yok sayilir
    }
  }
}

// Acilista LED'i 3 kez yakip sondurur (bekletmeden, millis() ile).
void ledGuncelle() {
  if (ledAcilisAdim == 0) return;
  if (millis() - ledSonDegisim >= LED_ADIM_MS) {
    ledSonDegisim = millis();
    ledDurum = !ledDurum;
    digitalWrite(PIN_LED, ledDurum ? HIGH : LOW);
    ledAcilisAdim--;
  }
}

// ------------------------- SETUP --------------------------
void setup() {
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Serial.begin(115200);
  // Acilista yazi YAZILMAZ: Seri Cizici sayi olmayan satirlari cizgi sanabilir.
  // Komut listesi "t" gonderilince Seri Port Ekrani'na yazilir.

  for (uint8_t i = 0; i < KANAL_SAYISI; i++) kanalBaslat(kanallar[i]);

  ledSonDegisim = millis();
  sonrakiZaman = micros() + TS_US;
}

// -------------------------- LOOP --------------------------
void loop() {
  komutOku();

  // 5 ms dolmadiysa hicbir sey yapma (delay yok, dongu serbest kalir)
  if ((long)(micros() - sonrakiZaman) < 0) return;
  unsigned long basla = micros();
  sonrakiZaman += TS_US;

  // 1) Okuma ve filtre
  for (uint8_t i = 0; i < KANAL_SAYISI; i++) kanalOku(kanallar[i]);

  // 2) LED
  ledGuncelle();

  // 3) 1 saniyelik pencere
  if (++pencereSayac >= PENCERE) {
    pencereSayac = 0;
    for (uint8_t i = 0; i < KANAL_SAYISI; i++) pencereKapat(kanallar[i]);
    sonEnUzunSure = enUzunSure;
    enUzunSure = 0;
    if (ciktiModu == MOD_TABLO) tabloSatir = 0;   // Yeni tabloyu yazmaya basla
  }

  // 4) Cikti
  if (ciktiModu == MOD_GRAFIK) {
    if (++grafikSayac >= GRAFIK_BOLEN) {
      grafikSayac = 0;
      grafikYaz();
    }
  } else if (yardimSatir > 0) {
    yardimSatiriYaz();
  } else {
    tabloSatiriYaz();
  }

  // 5) Dongu suresi ve asim kontrolu
  unsigned long sure = micros() - basla;
  if (sure > enUzunSure) enUzunSure = sure;
  if ((long)(micros() - sonrakiZaman) >= 0) {
    // Bir sonraki dongunun zamani gecmis: dongu 5 ms'ye sigmadi.
    asimSayisi++;
    sonrakiZaman = micros() + TS_US;   // Yeniden hizala, birikmis gecikmeyi kovalama
  }
}
