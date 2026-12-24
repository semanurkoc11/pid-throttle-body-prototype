/*
  ============================================================================
  Gaz Kelebegi Prototipi - 2. ASAMA: Motor Testi (acik cevrim, PID YOK)
  Surum 3 - frenli ve sinira yaklasinca yavaslayan
  ============================================================================
  Bu kodun amaci:
    1) L9110S surucusunun ve GA25 motorun calistigini gormek
    2) Motorun hangi yone dondugunu ogrenmek ("a" ile A1 BUYUMELI)
    3) Kelebegi kipirdatmaya yetecek en dusuk PWM degerini bulmak
    4) Yazilim sinirlarinin motoru guvenle durdurdugunu gormek

  Surum 3'te neler degisti:
    - Surum 2 testinde motor 915'te durdu ama kendi hiziyla ~22 derece daha
      donup 1001'e kadar gitti. Bu yuzden artik:
        * Motor durunca FREN yapar: once 30 ms ters yone kisa bir darbe,
          sonra 0,2 s iki girisi de HIGH (L9110S'te fren), sonra serbest.
        * Sinira 100 sayi kala hiz yavas yavas dusurulur.
        * PWM varsayilani 150, en fazlasi 200.
        * Sinirlar simdilik 620 - 880 (kayma payi). Fren bitince ekrana
          "KAYMA" satiri yazilir: motor durma emrinden sonra kac sayi kaydi.
          Kayma kucukse sinirlar sonra 595 - 915'e geri alinabilir.

  Surum 2'de neler degisti:
    - Arduino motor calisirken SIFIRLANIRSA (reset) acilista bunu yazar ve
      kilitlenir. Ekranda "ACILIS" yazisi gorursen Arduino yeniden baslamis
      demektir. Bu, motorun kontrolsuz donmesinin en olasi sebebidir.
    - A1 570 - 945 araliginin disina cikarsa motor HANGI YONDE OLURSA OLSUN
      hemen durur ve kilitlenir.
    - Motor donmuyor ve sadece vizildiyorsa 0,5 s sonra durur (surucu isinmasin).
    - Yumusak kalkis: PWM 0,2 s icinde yavasca hedefe cikar (ani akim azalir).
    - Bir hareket en fazla 1 saniye surer.
    - Yon ters uyarisi tek bir gurultulu okumayla degil, ust uste
      okumalarla verilir.

  BAGLANTI
    Arduino D5  -> L9110S B-IA     (D5'ten GND'ye 100k direnc onerilir)
    Arduino D6  -> L9110S B-IB     (D6'dan GND'ye 100k direnc onerilir)
    L9110S VCC  -> 6V 2A adaptor (+)
    L9110S GND  -> adaptor (-), oradan TEK bir kabloyla Arduino GND
    L9110S VCC-GND arasina, surucunun hemen yanina 100uF (+ ucu VCC'ye)
    A1 ile Arduino GND arasina 100nF (gurultuyu azaltir)
    L9110S Motor B cikisi -> GA25-370 6V 60 RPM motor
    A0 pedal pot, A1 kelebek pot, A2 Kp pot, D8 ariza LED'i (pot testiyle ayni)
    Potlarin GND ve 5V kablolari Arduino'ya gitsin, surucunun GND'sine DEGIL.

  KELEBEK POTU OLCULERI (pot testinden)
    Tam kapali  ~ 581     Tam acik (90 derece) ~ 933     ~3,9 sayi / derece
    Motor SADECE 620 ile 880 arasinda surulur. Potun kendi uclari 0 ve 1023;
    oraya kadar surulurse pot kirilabilir.
    NOT: Kaplin kaydiysa bu sayilar degisir. Pot testiyle tekrar olc ve
    asagidaki A1_KAPALI / A1_ACIK degerlerini guncelle.

  KULLANIM (adim adim)
    1) Adaptor TAKILI DEGILKEN kodu yukle. Seri Port Ekrani'ni ac, 115200 sec.
       Ekranda "ACILIS" yazisi ve sonra A1 degerleri gorunur.
    2) Elle kelebegi yaklasik 45 dereceye (A1 ~ 757) getir. Kilitliyse "r" gonder.
    3) Adaptoru tak. Elin adaptor fisinde olsun, gerekirse hemen cek.
    4) "a" gonder ve A1'e bak:
         - A1 BUYUYORSA yon dogru. Motor 880'de kendisi durur.
         - "YON TERS" yazarsa motor kablolarini klemenste yer degistir.
         - "MOTOR DONMUYOR" yazarsa "+" ile PWM'i artir, tekrar "a" gonder.
         - "ACILIS" yazisi tekrar cikarsa Arduino sifirlanmistir: adaptoru
           cek ve kablo duzeltmelerini yap.
    5) "k" gonder: kelebek kapanmali, 620'de kendisi durmali.

  SERI PORT KOMUTLARI (115200 baud)
    a  -> AC (A1 artar)          k  -> KAPAT (A1 azalir)        s  -> DUR
    +  -> PWM'i 10 artir         -  -> PWM'i 10 azalt
    r  -> Kilidi ac (A1 araliktaysa)                             ?  -> Yardim

  Not: Harici kutuphane olarak sadece Arduino ile gelen EEPROM kullanildi.
  delay() hicbir yerde kullanilmadi.
  ============================================================================
*/

#include <EEPROM.h>

// ------------------------- PINLER -------------------------
const uint8_t PIN_PEDAL   = A0;   // Pedal potansiyometresi (bu testte kullanilmaz)
const uint8_t PIN_KELEBEK = A1;   // Kelebek konum potansiyometresi (gercek aci)
const uint8_t PIN_KP      = A2;   // Kp ayar potansiyometresi (bu testte kullanilmaz)
const uint8_t PIN_LED     = 8;    // Ariza LED'i (220 ohm direncle GND'ye)
const uint8_t PIN_IA      = 5;    // L9110S B-IA (PWM pini)
const uint8_t PIN_IB      = 6;    // L9110S B-IB (PWM pini)

// ---------------------- MOTOR YONU ------------------------
// "a" gonderince A1 kuculuyorsa bunu true yap (ya da motor kablolarini degistir).
const bool YON_TERS = false;

// ------------------- KELEBEK OLCULERI ---------------------
const int A1_KAPALI    = 581;   // Tam kapali okuma
const int A1_ACIK      = 933;   // Tam acik (90 derece) okuma
const int SINIR_KAPALI = 620;   // "k" bu degere gelince durur (kayma payi birakildi)
const int SINIR_ACIK   = 880;   // "a" bu degere gelince durur (kayma payi birakildi)
const int ARALIK_ALT   = 570;   // Bunun alti: aralik disi -> dur ve kilitle
const int ARALIK_UST   = 945;   // Bunun ustu: aralik disi -> dur ve kilitle
const int SICRAMA      = 60;    // Iki okuma arasinda bundan buyuk fark: gurultu/kopukluk

// ------------------------- PWM ----------------------------
const int PWM_BASLANGIC = 150;  // Acilistaki PWM (255 uzerinden)
const int PWM_ADIM      = 10;
const int PWM_EN_FAZLA  = 200;  // Kablolar duzelince motor guclendi, 200 yeter
const int YAVASLAMA_BOLGE = 100; // Sinira bu kadar sayi kala yavaslamaya basla
const int YAVAS_YUZDE     = 60;  // Sinirda PWM, hedef PWM'in yuzde kaci olsun

// ----------------------- ZAMANLAMA ------------------------
const unsigned long TS_US          = 5000UL;  // Dongu periyodu: 5 ms (200 Hz)
const unsigned long YAZMA_MS       = 100UL;   // Ekrana saniyede 10 satir
const unsigned long ZAMAN_ASIMI_MS = 1000UL;  // Bir hareket en fazla 1 s
const unsigned long RAMPA_MS       = 200UL;   // Yumusak kalkis suresi
const unsigned long TAKILMA_MS     = 500UL;   // Bu surede kipirdamazsa dur
const int           TAKILMA_ESIK   = 5;       // "Kipirdadi" saymak icin en az degisim
const int           YON_ESIK       = 15;      // Ters yonde bu kadar degisim...
const uint8_t       YON_SAYI       = 4;       // ...ust uste bu kadar okumada = yon ters
const unsigned long TERS_DARBE_MS  = 30UL;    // Frenin ilk kismi: ters yone kisa darbe
const unsigned long FREN_MS        = 200UL;   // Toplam fren suresi (darbe + HIGH/HIGH)

// ------------------------ EEPROM --------------------------
// Motor calisirken 0xA5 yazilir, durunca 0. Acilista 0xA5 gorulurse
// Arduino motor calisirken sifirlanmis demektir.
const int     EE_ACILIS_SAYISI = 0;   // 2 bayt: kac kez acildi
const int     EE_MOTOR_BAYRAK  = 2;   // 1 bayt
const uint8_t BAYRAK_CALISIYOR = 0xA5;

// ------------------------ FILTRE --------------------------
const uint8_t FILTRE_N = 4;

// ----------------------- DURUM ----------------------------
enum Yon { DUR = 0, AC = 1, KAPA = -1 };
Yon yon = DUR;

int  pwm = PWM_BASLANGIC;         // Hedef PWM
int  uygulananPwm = 0;            // Su an motora giden PWM (rampa dahil)
bool kilit = false;               // true iken motor calismaz, "r" ile acilir

uint16_t tampon[FILTRE_N];
uint16_t toplam = 0;
uint8_t  indeks = 0;
int      a1 = 0;                  // Filtreli A1 (ekrana yazilir)
int      a1Ham = 0;               // Ham A1 (sinir kontrolu bununla, gecikmesiz)
int      a1Onceki = 0;

unsigned long sonrakiZaman  = 0;
unsigned long sonYazma      = 0;
unsigned long hareketBasla  = 0;
int           hareketBasA1  = 0;
uint8_t       tersSayac     = 0;

bool          frenAktif     = false;   // Fren sirasinda yeni hareket baslatilmaz
unsigned long frenBasla     = 0;
Yon           frenYon       = DUR;     // Frenden once hangi yone gidiyorduk
int           frenPwm       = 0;
int           frenBasA1     = 0;     // Durma emri anindaki A1

// ------------------- YARDIMCI FONKSIYONLAR -------------------

// Motor cikislarini yazar.
void motorSur(Yon y, int deger) {
  if (YON_TERS) y = (Yon)(-(int)y);
  if (y == AC) {
    digitalWrite(PIN_IB, LOW);
    analogWrite(PIN_IA, deger);
  } else if (y == KAPA) {
    digitalWrite(PIN_IA, LOW);
    analogWrite(PIN_IB, deger);
  } else {
    digitalWrite(PIN_IA, LOW);    // Ikisi de LOW: motor serbest durur
    digitalWrite(PIN_IB, LOW);
  }
}

// Iki giris de HIGH: L9110S motor uclarini kisa devre eder, motor hizla durur.
void motorFren() {
  digitalWrite(PIN_IA, HIGH);
  digitalWrite(PIN_IB, HIGH);
}

// Fren adimlarini her dongude yurutur.
void frenGuncelle() {
  if (!frenAktif) return;
  unsigned long gecen = millis() - frenBasla;
  if (gecen < TERS_DARBE_MS) {
    motorSur((Yon)(-(int)frenYon), frenPwm);   // Kisa ters darbe
  } else if (gecen < FREN_MS) {
    motorFren();
  } else {
    motorSur(DUR, 0);                          // Fren bitti, motor serbest
    frenAktif = false;
    EEPROM.update(EE_MOTOR_BAYRAK, 0);
    Serial.print(F(">> KAYMA: durma emri "));
    Serial.print(frenBasA1);
    Serial.print(F(", durdugu yer "));
    Serial.print(a1Ham);
    Serial.print(F(", fark "));
    Serial.println(a1Ham - frenBasA1);
  }
}

// Motoru durdurur. Neden yazilir. kilitle true ise LED yanar ve kilitlenir.
void dur(const __FlashStringHelper* neden, bool kilitle) {
  bool calisiyordu = (yon != DUR);
  if (calisiyordu) {
    // Serbest birakmak yerine fren yap
    frenAktif = true;
    frenBasla = millis();
    frenYon   = yon;
    frenBasA1 = a1Ham;
    frenPwm   = uygulananPwm > 0 ? uygulananPwm : pwm / 2;
    yon = DUR;
    frenGuncelle();               // Ters darbe HEMEN baslasin
  } else if (!frenAktif) {
    motorSur(DUR, 0);
    EEPROM.update(EE_MOTOR_BAYRAK, 0);
  }
  yon = DUR;
  uygulananPwm = 0;
  if (kilitle) {
    kilit = true;
    digitalWrite(PIN_LED, HIGH);
  }
  if (calisiyordu || kilitle) {
    Serial.print(kilitle ? F(">> ARIZA, KILITLENDI: ") : F(">> DURDU: "));
    Serial.println(neden);
    if (kilitle) Serial.println(F("   Sorunu gider, kelebegi elle 45 dereceye getir, 'r' gonder."));
  }
}

int aciHesapla(int deger) {
  return (int)((long)(deger - A1_KAPALI) * 90L / (A1_ACIK - A1_KAPALI));
}

bool aralikta(int deger) {
  return deger >= ARALIK_ALT && deger <= ARALIK_UST;
}

void a1Oku() {
  a1Onceki = a1Ham;
  uint16_t ham = analogRead(PIN_KELEBEK);
  a1Ham = ham;
  toplam = toplam - tampon[indeks] + ham;
  tampon[indeks] = ham;
  indeks = (indeks + 1) % FILTRE_N;
  a1 = (toplam + FILTRE_N / 2) / FILTRE_N;
}

void yardimYaz() {
  Serial.println(F("a ac, k kapat, s dur, + / - PWM, r kilidi ac, ? yardim"));
  Serial.print(F("Sinirlar: kapali "));
  Serial.print(SINIR_KAPALI);
  Serial.print(F(", acik "));
  Serial.print(SINIR_ACIK);
  Serial.print(F(", calisma araligi "));
  Serial.print(ARALIK_ALT);
  Serial.print(F(" - "));
  Serial.println(ARALIK_UST);
}

void hareketBaslat(Yon y) {
  if (frenAktif) return;          // Fren bitmeden yeni hareket yok
  if (kilit) {
    Serial.println(F(">> Kilitli. Kelebegi elle 45 dereceye getir, 'r' gonder."));
    return;
  }
  if (!aralikta(a1Ham)) {
    Serial.println(F(">> A1 calisma araliginin disinda. Elle 45 dereceye getir."));
    return;
  }
  if (y == AC && a1Ham >= SINIR_ACIK) {
    Serial.println(F(">> Zaten acik sinirda, acilmaz."));
    return;
  }
  if (y == KAPA && a1Ham <= SINIR_KAPALI) {
    Serial.println(F(">> Zaten kapali sinirda, kapanmaz."));
    return;
  }
  if (pwm == 0) {
    Serial.println(F(">> PWM 0. Once '+' gonder."));
    return;
  }
  EEPROM.update(EE_MOTOR_BAYRAK, BAYRAK_CALISIYOR);
  yon = y;
  hareketBasla = millis();
  hareketBasA1 = a1;
  tersSayac = 0;
  uygulananPwm = 0;              // Rampa loop icinde artirilir
  Serial.println(y == AC ? F(">> ACILIYOR") : F(">> KAPANIYOR"));
}

void komutOku() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    switch (c) {
      case 'a': hareketBaslat(AC);   break;
      case 'k': hareketBaslat(KAPA); break;
      case 's': dur(F("'s' komutu"), false); break;
      case '+':
        pwm += PWM_ADIM;
        if (pwm > PWM_EN_FAZLA) pwm = PWM_EN_FAZLA;
        Serial.print(F(">> PWM = ")); Serial.println(pwm);
        break;
      case '-':
        pwm -= PWM_ADIM;
        if (pwm < 0) pwm = 0;
        Serial.print(F(">> PWM = ")); Serial.println(pwm);
        break;
      case 'r':
        if (!aralikta(a1Ham)) {
          Serial.println(F(">> A1 hala aralik disinda, kilit acilmadi. Elle 45 dereceye getir."));
        } else {
          kilit = false;
          digitalWrite(PIN_LED, LOW);
          Serial.println(F(">> Kilit acildi."));
        }
        break;
      case '?': yardimYaz(); break;
      default: break;              // Enter ve diger karakterler yok sayilir
    }
  }
}

// Her dongude calisir: tum guvenlik kontrolleri burada.
void guvenlikKontrol() {
  // 1) Aralik disi: yon ne olursa olsun dur ve kilitle
  if (!aralikta(a1Ham)) {
    if (!kilit) dur(F("A1 570 - 945 disina cikti (ya da pot kablosu kopuk)"), true);
    return;
  }

  if (yon == DUR) return;          // Fren varsa frenGuncelle() yurutur

  // 2) Ani sicrama: okuma guvenilmez, dur
  int fark = a1Ham - a1Onceki;
  if (fark > SICRAMA || fark < -SICRAMA) {
    dur(F("A1 birden sicradi (gurultu ya da gevsek kablo)"), true);
    return;
  }

  // 3) Yazilim sinirlari (ham deger, gecikmesiz)
  if (yon == AC && a1Ham >= SINIR_ACIK)     { dur(F("acik sinira geldi"), false);   return; }
  if (yon == KAPA && a1Ham <= SINIR_KAPALI) { dur(F("kapali sinira geldi"), false); return; }

  unsigned long gecen = millis() - hareketBasla;
  int degisim = a1 - hareketBasA1;

  // 4) Yon kontrolu: ust uste YON_SAYI okuma ters yondeyse kilitle
  if ((yon == AC && degisim <= -YON_ESIK) || (yon == KAPA && degisim >= YON_ESIK)) {
    if (++tersSayac >= YON_SAYI) {
      dur(F("YON TERS! Motor kablolarini klemenste yer degistir"), true);
      return;
    }
  } else {
    tersSayac = 0;
  }

  // 5) Takilma: motor guc aliyor ama kelebek kipirdamiyor
  if (gecen >= TAKILMA_MS && degisim > -TAKILMA_ESIK && degisim < TAKILMA_ESIK) {
    dur(F("MOTOR DONMUYOR (adaptor? PWM dusuk? mil sikisik?)"), false);
    return;
  }

  // 6) Zaman asimi
  if (gecen >= ZAMAN_ASIMI_MS) { dur(F("1 s doldu (zaman asimi)"), false); return; }

  // 7) Yumusak kalkis: PWM'in yarisindan baslayip RAMPA_MS icinde hedefe cik
  if (gecen < RAMPA_MS) {
    uygulananPwm = pwm / 2 + (int)((long)(pwm - pwm / 2) * gecen / RAMPA_MS);
  } else {
    uygulananPwm = pwm;
  }

  // 8) Sinira yaklasinca yavasla: kalan mesafe azaldikca PWM dusur
  int kalan = (yon == AC) ? (SINIR_ACIK - a1Ham) : (a1Ham - SINIR_KAPALI);
  if (kalan < YAVASLAMA_BOLGE) {
    if (kalan < 0) kalan = 0;
    long enAz = (long)pwm * YAVAS_YUZDE / 100;
    int yavas = (int)(enAz + ((long)pwm - enAz) * kalan / YAVASLAMA_BOLGE);
    if (yavas < uygulananPwm) uygulananPwm = yavas;
  }
  motorSur(yon, uygulananPwm);
}

void durumYaz() {
  if (Serial.availableForWrite() < 50) return;   // Tampon doluysa bu satiri atla
  Serial.print(F("A1 "));      Serial.print(a1);
  Serial.print(F("  aci "));   Serial.print(aciHesapla(a1));
  Serial.print(F("  PWM "));   Serial.print(pwm);
  Serial.print(F("  yon "));
  if (yon == AC)        Serial.print(F("AC"));
  else if (yon == KAPA) Serial.print(F("KAPA"));
  else                  Serial.print(F("DUR"));
  if (kilit) Serial.print(F("  KILITLI"));
  Serial.println();
}

// ------------------------- SETUP --------------------------
void setup() {
  // ILK IS motoru kesin durdur
  digitalWrite(PIN_IA, LOW);
  digitalWrite(PIN_IB, LOW);
  pinMode(PIN_IA, OUTPUT);
  pinMode(PIN_IB, OUTPUT);

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  Serial.begin(115200);

  // Acilis sayaci ve "motor calisirken sifirlandi mi" kontrolu
  uint16_t acilis;
  EEPROM.get(EE_ACILIS_SAYISI, acilis);
  if (acilis == 0xFFFF) acilis = 0;     // Bos EEPROM
  acilis++;
  EEPROM.put(EE_ACILIS_SAYISI, acilis);
  bool sifirlandi = (EEPROM.read(EE_MOTOR_BAYRAK) == BAYRAK_CALISIYOR);
  EEPROM.update(EE_MOTOR_BAYRAK, 0);

  Serial.println();
  Serial.println(F("=========================================="));
  Serial.print(F("ACILIS - motor testi surum 3, acilis no "));
  Serial.println(acilis);
  Serial.println(F("=========================================="));

  uint16_t ilk = analogRead(PIN_KELEBEK);
  for (uint8_t i = 0; i < FILTRE_N; i++) tampon[i] = ilk;
  toplam = ilk * FILTRE_N;
  a1 = a1Ham = a1Onceki = ilk;

  if (sifirlandi) {
    kilit = true;
    digitalWrite(PIN_LED, HIGH);
    Serial.println(F("!! DIKKAT: Arduino MOTOR CALISIRKEN SIFIRLANDI !!"));
    Serial.println(F("!! Motor bu sirada kontrolsuz donmus olabilir."));
    Serial.println(F("!! Adaptoru cek, kablo duzeltmelerini yap, sonra 'r' gonder."));
  }
  if (!aralikta(ilk)) {
    kilit = true;
    digitalWrite(PIN_LED, HIGH);
    Serial.println(F(">> A1 aralik disinda. Kelebegi elle 45 dereceye getir, 'r' gonder."));
  }

  yardimYaz();
  sonrakiZaman = micros() + TS_US;
}

// -------------------------- LOOP --------------------------
void loop() {
  komutOku();

  if ((long)(micros() - sonrakiZaman) < 0) return;
  sonrakiZaman += TS_US;
  if ((long)(micros() - sonrakiZaman) >= 0) sonrakiZaman = micros() + TS_US;

  a1Oku();
  guvenlikKontrol();
  frenGuncelle();

  if (millis() - sonYazma >= YAZMA_MS) {
    sonYazma = millis();
    durumYaz();
  }
}
