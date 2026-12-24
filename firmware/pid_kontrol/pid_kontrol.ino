/*
  ============================================================================
  Gaz Kelebegi Prototipi - 3. ASAMA: PID KONTROL (surum 1.4)
  ============================================================================
  Pedal potu (A0) hedef aciyi verir, kelebek potu (A1) gercek aciyi olcer.
  PID aradaki farka bakip L9110S uzerinden motoru surer.
  Kp potu (A2) ile Kp sunumda canli ayarlanir.

  Bu kod motor_testi surum 3'un guvenlik katmanlari uzerine kuruldu:
    - Acilista motor HER ZAMAN kilitli baslar. 'r' gonderince calisir.
    - Arduino motor calisirken sifirlanirsa acilista uyari verir (EEPROM).
    - A1 570-945 disina cikarsa ya da birden sicrarsa: fren + kilit + LED.
    - Sikisma (motor guc aliyor, kelebek kipirdamiyor): fren + kilit + LED.
    - Ters yon (motor surulurken kelebek ters gidiyor): fren + kilit + LED.
    - Watchdog: kod takilirsa Arduino 120 ms icinde kendini sifirlar.

  16 Aralik olcumleri (bu degerler asagidaki sabitlere yazildi):
    A1 tam kapali ~582, tam acik ~932  (350 sayi = 90 derece)
    Pedal A0: 0 - 1023 tam aralik (kodda 20 - 1000 kullanilir)
    Kelebegi oynatan en dusuk PWM: acmada ve kapamada ~60
    PWM 80'de fren sonrasi kayma ~11 sayi (~3 derece)

  ----------------------------------------------------------------------------
  KULLANIM (seri monitor 115200 baud, "New Line" olabilir)
  ----------------------------------------------------------------------------
    r  -> kilidi ac / PID'i baslat (pedal kapaliya yakin olmali)
    s  -> dur (motor frenler, kilitlenir, LED yanmaz)
    g  -> grafik modu (Serial Plotter) <-> yazi modu
    p  -> parametreleri yaz
    t  -> basamak testi: 20 -> 60 -> 20 derece, CSV yazar (sunum icin)
    I / i -> Ki  arttir / azalt  (0,5 adim)
    D / d -> Kd  arttir / azalt  (0,05 adim)
    M / m -> PWM_MIN arttir / azalt (5 adim)
    ?  -> yardim
  ============================================================================
*/

#include <EEPROM.h>
#include <avr/wdt.h>

// ------------------------- PINLER -------------------------
const uint8_t PIN_PEDAL   = A0;   // Pedal potu (hedef aci)
const uint8_t PIN_KELEBEK = A1;   // Kelebek potu (gercek aci)
const uint8_t PIN_KP      = A2;   // Kp ayar potu
const uint8_t PIN_LED     = 8;    // Ariza LED'i (220 ohm ile GND)
const uint8_t PIN_IA      = 5;    // L9110S B-IA
const uint8_t PIN_IB      = 6;    // L9110S B-IB

// "Acma" yonu A1'i buyutur. Motor kablolari degisirse bunu true yap.
const bool YON_TERS = false;

// ------------------- KALIBRASYON (OLCULEN) -------------------
const int A1_KAPALI   = 582;    // 0 derece
const int A1_ACIK     = 932;    // 90 derece
const int ARALIK_ALT  = 570;    // Bunun alti: ariza (kopuk kablo da ~0 okur)
const int ARALIK_UST  = 945;    // Bunun ustu: ariza
const int SICRAMA     = 60;     // Iki okuma arasi bundan buyuk fark: ariza

const int PEDAL_ALT   = 20;     // Pedal bu degerin altinda: 0 derece
const int PEDAL_UST   = 1000;   // Pedal bu degerin ustunde: 90 derece
const int PEDAL_BASLA = 100;    // 'r' icin pedal bunun altinda (kapaliya yakin) olmali

// ---------------------- HEDEF SINIRLARI ----------------------
const float HEDEF_MIN    = 2.0;   // derece. Kelebek uclara hic hedeflenmez
const float HEDEF_MAX    = 88.0;  // derece
const float HEDEF_HIZ    = 180.0; // derece/saniye: hedef en fazla bu hizla degisir
const float UC_YAVAS_BOLGE = 10.0; // 0 ya da 90'a bu kadar kala PWM tavani duser
const int   UC_YAVAS_PWM   = 90;   // Uca en yakin yerde izin verilen en yuksek PWM

// --------------------------- PID ---------------------------
const float KP_MAX   = 15.0;   // A2 sonuna kadar acikken Kp (PWM / derece)
float ki             = 0.0;    // PWM / (derece * saniye)  - once 0 ile basla
float kd             = 0.30;   // PWM / (derece / saniye)
const float I_SINIR  = 60.0;   // Integral teriminin katkisi en fazla bu kadar PWM

int   pwmMin         = 60;     // Surtunme kompanzasyonu (olculen kalkis esigi ~60)
const int KALKIS_EK_MAX = 40;  // Kelebek kipirdamazsa PWM'e yavasca eklenen en fazla deger
const int KALKIS_EK_ADIM = 5;  // Her 50 ms kipirdamazsa bu kadar ekle
const int PWM_MAX    = 200;
const int PWM_EGIM   = 8;      // PWM her 5 ms'de en fazla bu kadar artar (0->200 ~0,1 s).
                               // Ani akim darbesini ve Arduino'nun sifirlanmasini onler.    // Cikis tavani (durma akimi olculmedi, 255 kullanma)

const float OLU_IC   = 0.8;    // derece: hata bundan kucukse dur ve frenle
const float OLU_DIS  = 1.5;    // derece: tekrar surmeye bu hatada basla (8'li filtreyle gurultu ~+-0,2 derece)
const float BOSTA_ACI = 5.0;   // Pedal birakik ve kelebek bunun altindaysa motor hic surulmez (rolanti)

// ----------------------- ZAMANLAMA ------------------------
const unsigned long TS_US        = 5000UL;  // 5 ms (200 Hz)
const float         DT           = 0.005;   // saniye
const unsigned long GRAFIK_MS    = 80UL;    // Plotter satiri her 80 ms. IDE 2 plotter'i son 50 noktayi
                                            // gosterir: 50 x 80 ms = ekranda 4 saniye
const unsigned long YAZI_MS      = 200UL;   // Yazi modu satiri her 200 ms
const unsigned long FREN_MS      = 200UL;   // Ariza/durdurma freni
const unsigned long TAKILMA_MS   = 500UL;   // Sikisma suresi
const int           TAKILMA_PWM  = 90;      // Bu PWM ve ustunde...
const float         TAKILMA_HATA = 5.0;     // ...hata bundan buyukken...
const int           TAKILMA_ESIK = 5;       // ...A1 bu kadar degismezse: sikisma
const unsigned long YON_PENCERE  = 100UL;   // Ters yon kontrol penceresi
const int           YON_ESIK     = 12;      // Pencerede ters yonde bu kadar hareket...
const uint8_t       YON_SAYI     = 3;       // ...ust uste bu kadar pencere: ters yon

// ------------------------ EEPROM --------------------------
const int     EE_ACILIS_SAYISI = 0;   // motor_testi ile ayni adresler
const int     EE_MOTOR_BAYRAK  = 2;
const uint8_t BAYRAK_CALISIYOR = 0xA5;

// ------------------------ FILTRE --------------------------
const uint8_t FILTRE_N = 8;   // 8 ornek = 40 ms ortalama

// ----------------------- DURUM ----------------------------
bool  calisiyor = false;    // PID aktif mi (kilit acik mi)
bool  ariza     = false;    // LED yanik ariza
bool  grafikModu = true;

uint16_t tampon[FILTRE_N];
uint16_t toplam = 0;
uint8_t  indeks = 0;
int   a1 = 0, a1Ham = 0, a1Onceki = 0;
int   a0 = 0, a2 = 0;

float hedef = 0;            // Hiz sinirli hedef (derece)
float aci = 0;              // Olculen aci (derece)
float aciGecmis[4];         // Turev icin 20 ms onceki aci
uint8_t gecmisIndeks = 0;
float turev = 0;            // derece/saniye (filtreli)
float kp = 0;
float integral = 0;         // derece * saniye
bool  suruyor = false;      // Olu bolge disinda mi (histerezis durumu)
int   cikis = 0;            // Motora giden PWM, isaretli (+ acar, - kapar)
float hata = 0;

unsigned long sonrakiZaman = 0;
unsigned long sonYazma = 0;
unsigned long frenBitis = 0;
bool          frenAktif = false;

// Sikisma ve ters yon izleme
unsigned long takilmaBasla = 0;
int           takilmaA1 = 0;
unsigned long yonPencereBasla = 0;
int           yonPencereA1 = 0;
int8_t        yonPencereIsaret = 0;
uint8_t       tersSayac = 0;

// Basamak testi
bool          testAktif = false;
unsigned long testBasla = 0;

// Kalkis yardimi (surtunme)
int           kalkisEk = 0;
unsigned long kalkisKontrol = 0;
int           kalkisA1 = 0;

// ------------------- MOTOR FONKSIYONLARI -------------------

// deger > 0 acar, < 0 kapar, 0 serbest birakir.
void motorYaz(int deger) {
  if (YON_TERS) deger = -deger;
  if (deger > 0) {
    digitalWrite(PIN_IB, LOW);
    analogWrite(PIN_IA, deger);
  } else if (deger < 0) {
    digitalWrite(PIN_IA, LOW);
    analogWrite(PIN_IB, -deger);
  } else {
    digitalWrite(PIN_IA, LOW);
    digitalWrite(PIN_IB, LOW);
  }
}

// Iki giris HIGH: L9110S motor uclarini kisa devre eder, motor hizla durur.
void motorFren() {
  digitalWrite(PIN_IA, HIGH);
  digitalWrite(PIN_IB, HIGH);
}

void pidSifirla() {
  integral = 0;
  suruyor = false;
  kalkisEk = 0;
  cikis = 0;
  tersSayac = 0;
  yonPencereIsaret = 0;
  takilmaBasla = 0;
}

// Motoru durdurur: FREN_MS boyunca fren, sonra serbest.
void durdur(const __FlashStringHelper* neden, bool arizaMi) {
  bool oncedenCalisiyordu = calisiyor;
  calisiyor = false;
  testAktif = false;
  pidSifirla();
  motorFren();
  frenAktif = true;
  frenBitis = millis() + FREN_MS;
  if (arizaMi) {
    ariza = true;
    digitalWrite(PIN_LED, HIGH);
  }
  if (oncedenCalisiyordu || arizaMi) {
    Serial.print(arizaMi ? F(">> ARIZA, KILITLENDI: ") : F(">> DURDU: "));
    Serial.println(neden);
    Serial.println(F("   Sorunu gider, pedali kapaliya al, 'r' gonder."));
  }
}

void frenGuncelle() {
  if (frenAktif && (long)(millis() - frenBitis) >= 0) {
    frenAktif = false;
    motorYaz(0);
    EEPROM.update(EE_MOTOR_BAYRAK, 0);
  }
}

// ------------------- OLCUM FONKSIYONLARI -------------------

float sayiyiAciyaCevir(float deger) {
  return (deger - A1_KAPALI) * 90.0 / (A1_ACIK - A1_KAPALI);
}

bool aralikta(int deger) {
  return deger >= ARALIK_ALT && deger <= ARALIK_UST;
}

void girisleriOku() {
  a0 = analogRead(PIN_PEDAL);
  a2 = analogRead(PIN_KP);

  a1Onceki = a1Ham;
  uint16_t ham = analogRead(PIN_KELEBEK);
  a1Ham = ham;
  toplam = toplam - tampon[indeks] + ham;
  tampon[indeks] = ham;
  indeks = (indeks + 1) % FILTRE_N;
  a1 = (toplam + FILTRE_N / 2) / FILTRE_N;

  aci = sayiyiAciyaCevir((float)toplam / FILTRE_N);

  // Turev: 20 ms onceki aciyla fark (tek sayilik gurultuyu azaltir), sonra filtre
  float eski = aciGecmis[gecmisIndeks];
  aciGecmis[gecmisIndeks] = aci;
  gecmisIndeks = (gecmisIndeks + 1) % 4;
  float hamTurev = (aci - eski) / (4 * DT);
  turev += 0.2 * (hamTurev - turev);

  // Kp: A2'den, yavasca degissin
  float kpYeni = (float)a2 * KP_MAX / 1023.0;
  kp += 0.05 * (kpYeni - kp);
}

float pedalHedefi() {
  if (a0 <= PEDAL_ALT) return 0.0;
  if (a0 >= PEDAL_UST) return 90.0;
  return (float)(a0 - PEDAL_ALT) * 90.0 / (PEDAL_UST - PEDAL_ALT);
}

// Basamak testi: 0-1 s 20 derece, 1-3 s 60 derece, 3-5 s 20 derece.
float testHedefi() {
  unsigned long t = millis() - testBasla;
  if (t < 1000UL) return 20.0;
  if (t < 3000UL) return 60.0;
  if (t < 5000UL) return 20.0;
  testAktif = false;
  Serial.println(F(">> TEST BITTI. Pedal kontrolu geri geldi."));
  return 20.0;
}

// ------------------------ GUVENLIK -------------------------
// true donerse ariza olmustur, PID bu dongude calismaz.
bool guvenlikKontrol() {
  if (!aralikta(a1Ham)) {
    if (!ariza) durdur(F("A1 570-945 disinda (kelebek sinir disi ya da pot kablosu kopuk)"), true);
    return true;
  }
  if (!calisiyor) return true;

  int fark = a1Ham - a1Onceki;
  if (fark > SICRAMA || fark < -SICRAMA) {
    durdur(F("A1 birden sicradi (gevsek kablo ya da gurultu)"), true);
    return true;
  }

  unsigned long simdi = millis();

  // Sikisma: guclu suruyoruz, hata buyuk, kelebek kipirdamiyor
  if (abs(cikis) >= TAKILMA_PWM && fabs(hata) > TAKILMA_HATA) {
    if (takilmaBasla == 0) { takilmaBasla = simdi; takilmaA1 = a1; }
    else if (simdi - takilmaBasla >= TAKILMA_MS) {
      if (abs(a1 - takilmaA1) < TAKILMA_ESIK) {
        durdur(F("SIKISMA: motor guc aliyor ama kelebek donmuyor"), true);
        return true;
      }
      takilmaBasla = simdi; takilmaA1 = a1;
    }
  } else {
    takilmaBasla = 0;
  }

  // Ters yon: ayni yone surulen her 100 ms'lik pencerede kelebek ters gidiyorsa
  int8_t isaret = (cikis > 0) ? 1 : (cikis < 0 ? -1 : 0);
  if (isaret == 0 || isaret != yonPencereIsaret) {
    yonPencereIsaret = isaret;
    yonPencereBasla = simdi;
    yonPencereA1 = a1;
    tersSayac = 0;
  } else if (simdi - yonPencereBasla >= YON_PENCERE) {
    int hareket = (a1 - yonPencereA1) * isaret;   // + ise dogru yonde
    if (hareket <= -YON_ESIK) {
      if (++tersSayac >= YON_SAYI) {
        durdur(F("YON TERS: motor kablolarini degistir ya da YON_TERS ayarini cevir"), true);
        return true;
      }
    } else {
      tersSayac = 0;
    }
    yonPencereBasla = simdi;
    yonPencereA1 = a1;
  }
  return false;
}

// --------------------------- PID ---------------------------
void pidAdimi() {
  // 1) Hedef: pedal ya da test, sinirla, hizini sinirla
  float istenen = testAktif ? testHedefi() : pedalHedefi();
  if (istenen < HEDEF_MIN) istenen = HEDEF_MIN;
  if (istenen > HEDEF_MAX) istenen = HEDEF_MAX;
  float adim = HEDEF_HIZ * DT;
  if (istenen > hedef + adim)      hedef += adim;
  else if (istenen < hedef - adim) hedef -= adim;
  else                             hedef = istenen;

  hata = hedef - aci;

  // 2) Olu bolge + histerezis: hedefe cok yakinsa frenle ve bekle
  if (suruyor && fabs(hata) < OLU_IC)        suruyor = false;
  else if (!suruyor && fabs(hata) > OLU_DIS) suruyor = true;

  // Rolanti: pedal birakik ve kelebek neredeyse kapaliysa motoru hic surme.
  // (Kapali uca yakin kucuk duzeltmeler motoru vizildatiyordu.)
  if (istenen <= HEDEF_MIN && hedef <= HEDEF_MIN + 0.01 && aci < BOSTA_ACI) suruyor = false;

  if (!suruyor) {
    cikis = 0;
    kalkisEk = 0;
    kalkisA1 = a1;
    kalkisKontrol = millis();
    motorFren();
    return;                       // Integral olu bolgede birikmez
  }

  // Kalkis yardimi: suruyoruz ama kelebek 50 ms'dir kipirdamiyorsa PWM'i biraz arttir
  unsigned long simdi = millis();
  if (simdi - kalkisKontrol >= 50UL) {
    if (abs(a1 - kalkisA1) < 2) {
      if (kalkisEk < KALKIS_EK_MAX) kalkisEk += KALKIS_EK_ADIM;
    } else {
      kalkisEk = 0;
    }
    kalkisA1 = a1;
    kalkisKontrol = simdi;
  }

  // 3) PID (turev olcumden: pedal aniden oynayinca sicrama olmaz)
  float u = kp * hata + ki * integral - kd * turev;

  // 4) Surtunme kompanzasyonu + tavan
  // u hatanin tersine donmusse (D terimi frenliyor) motoru ters yone itme, sadece frenle.
  // Yoksa surtunme payi (60) yuzunden kelebek hedefe giderken ters darbe yiyordu.
  if ((u >= 0) != (hata >= 0)) {
    cikis = 0;
    motorFren();
    return;
  }
  int isaret = (u >= 0) ? 1 : -1;
  float buyukluk = pwmMin + kalkisEk + fabs(u);

  int tavan = PWM_MAX;
  // Uca yaklasirken o yondeki tavani dusur
  float uzaklik = (isaret > 0) ? (90.0 - aci) : aci;
  if (uzaklik < UC_YAVAS_BOLGE) {
    if (uzaklik < 0) uzaklik = 0;
    tavan = UC_YAVAS_PWM + (int)((PWM_MAX - UC_YAVAS_PWM) * uzaklik / UC_YAVAS_BOLGE);
  }
  bool doymus = false;
  if (buyukluk > tavan) { buyukluk = tavan; doymus = true; }

  // 5) Anti-windup: cikis tavandayken integral buyumez
  if (ki > 0 && !doymus) {
    integral += hata * DT;
    float iMax = I_SINIR / ki;
    if (integral > iMax)  integral = iMax;
    if (integral < -iMax) integral = -iMax;
  }

  // 6) Yumusak sinir: kelebek 0/90'a dayanmissa o yone itme
  if ((isaret > 0 && a1Ham >= A1_ACIK - 5) || (isaret < 0 && a1Ham <= A1_KAPALI + 5)) {
    cikis = 0;
    motorFren();
    return;
  }

  int yeni = (int)buyukluk;
  // Yumusak artis: yon degistiyse ya da duruyorsa surtunme payindan baslar
  int onceki = (cikis * isaret > 0) ? abs(cikis) : pwmMin;
  if (yeni > onceki + PWM_EGIM) yeni = onceki + PWM_EGIM;
  cikis = isaret * yeni;
  motorYaz(cikis);
}

// ------------------------- SERI PORT -------------------------
void parametreYaz() {
  Serial.print(F("Kp ")); Serial.print(kp, 2);
  Serial.print(F(" (A2)  Ki ")); Serial.print(ki, 2);
  Serial.print(F("  Kd ")); Serial.print(kd, 2);
  Serial.print(F("  PWM_MIN ")); Serial.print(pwmMin);
  Serial.print(F("  PWM_MAX ")); Serial.println(PWM_MAX);
}

void yardimYaz() {
  Serial.println(F("r baslat | s dur | g grafik/yazi | p parametre | t basamak testi"));
  Serial.println(F("I/i Ki +/-  D/d Kd +/-  M/m PWM_MIN +/-  ? yardim"));
}

void baslat() {
  if (!aralikta(a1Ham)) {
    Serial.println(F(">> A1 aralik disinda. Adaptoru cek, kelebegi elle 45 dereceye getir."));
    return;
  }
  if (a0 > PEDAL_BASLA) {
    Serial.println(F(">> Once pedal potunu kapaliya (en basa) cevir, sonra 'r' gonder."));
    return;
  }
  ariza = false;
  digitalWrite(PIN_LED, LOW);
  pidSifirla();
  hedef = aci;                    // Kelebek oldugu yerden yavasca hedefe gider
  for (uint8_t i = 0; i < 4; i++) aciGecmis[i] = aci;
  turev = 0;
  frenAktif = false;
  EEPROM.update(EE_MOTOR_BAYRAK, BAYRAK_CALISIYOR);
  calisiyor = true;
  Serial.println(F(">> PID CALISIYOR"));
  parametreYaz();
}

void komutOku() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    switch (c) {
      case 'r': case 'R': baslat(); break;
      case 's': case 'S': durdur(F("'s' komutu"), false); break;
      case 'g': case 'G':
        grafikModu = !grafikModu;
        Serial.println(grafikModu ? F(">> Grafik modu") : F(">> Yazi modu"));
        break;
      case 'p': case 'P': parametreYaz(); break;
      case 't': case 'T':
        if (!calisiyor) { Serial.println(F(">> Once 'r' ile baslat.")); break; }
        testAktif = true;
        testBasla = millis();
        Serial.println(F("t_ms,hedef,aci,pwm"));
        break;
      case 'I': ki += 0.5;  parametreYaz(); break;
      case 'i': ki -= 0.5;  if (ki < 0) ki = 0; integral = 0; parametreYaz(); break;
      case 'D': kd += 0.05; parametreYaz(); break;
      case 'd': kd -= 0.05; if (kd < 0) kd = 0; parametreYaz(); break;
      case 'M': pwmMin += 5; if (pwmMin > 100) pwmMin = 100; parametreYaz(); break;
      case 'm': pwmMin -= 5; if (pwmMin < 0) pwmMin = 0; parametreYaz(); break;
      case '?': yardimYaz(); break;
      default: break;
    }
  }
}

void ciktiYaz() {
  unsigned long simdi = millis();

  if (testAktif) {                         // Test: her 10 ms CSV
    if (simdi - sonYazma < 10UL) return;
    sonYazma = simdi;
    if (Serial.availableForWrite() < 30) return;
    Serial.print(simdi - testBasla); Serial.print(',');
    Serial.print(hedef, 1);          Serial.print(',');
    Serial.print(aci, 1);            Serial.print(',');
    Serial.println(cikis);
    return;
  }

  if (grafikModu) {                        // Serial Plotter
    if (simdi - sonYazma < GRAFIK_MS) return;
    sonYazma = simdi;
    if (Serial.availableForWrite() < 60) return;   // Tampon doluysa atla, dongu beklemesin
    Serial.print(F("Hedef:"));   Serial.print((int)hedef);
    Serial.print(F(",Gercek:")); Serial.print((int)aci);
    Serial.print(F(",PWMyarim:"));  Serial.print(cikis / 2);
    Serial.print(F(",Kpx5:"));   Serial.print((int)(kp * 5));
    Serial.println(F(",Alt:-100,Ust:100"));
  } else {                                 // Yazi modu
    if (simdi - sonYazma < YAZI_MS) return;
    sonYazma = simdi;
    if (Serial.availableForWrite() < 60) return;
    Serial.print(F("hedef "));  Serial.print(hedef, 1);
    Serial.print(F("  aci "));  Serial.print(aci, 1);
    Serial.print(F("  A1 "));   Serial.print(a1);
    Serial.print(F("  PWM "));  Serial.print(cikis);
    Serial.print(F("  Kp "));   Serial.print(kp, 1);
    if (!calisiyor) Serial.print(ariza ? F("  ARIZA") : F("  BEKLIYOR"));
    Serial.println();
  }
}

// ------------------------- SETUP --------------------------
void setup() {
  // ILK IS: motoru kesin durdur
  digitalWrite(PIN_IA, LOW);
  digitalWrite(PIN_IB, LOW);
  pinMode(PIN_IA, OUTPUT);
  pinMode(PIN_IB, OUTPUT);

  MCUSR = 0;
  wdt_disable();

  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  Serial.begin(115200);

  uint16_t acilis;
  EEPROM.get(EE_ACILIS_SAYISI, acilis);
  if (acilis == 0xFFFF) acilis = 0;
  acilis++;
  EEPROM.put(EE_ACILIS_SAYISI, acilis);
  bool sifirlandi = (EEPROM.read(EE_MOTOR_BAYRAK) == BAYRAK_CALISIYOR);
  EEPROM.update(EE_MOTOR_BAYRAK, 0);

  Serial.println();
  Serial.println(F("=========================================="));
  Serial.print(F("ACILIS - PID kontrol surum 1.4, acilis no "));
  Serial.println(acilis);
  Serial.println(F("=========================================="));

  // Acilista besleme oturana kadar bekle, ilk okumayi at, 16 okumanin ortalamasini al.
  // (Sifirlanmadan hemen sonraki tek okuma 1023 gibi yanlis cikabiliyordu.)
  delay(50);
  analogRead(PIN_KELEBEK);
  uint32_t ilkToplam = 0;
  for (uint8_t i = 0; i < 16; i++) ilkToplam += analogRead(PIN_KELEBEK);
  uint16_t ilk = ilkToplam / 16;
  for (uint8_t i = 0; i < FILTRE_N; i++) tampon[i] = ilk;
  toplam = ilk * FILTRE_N;
  a1 = a1Ham = a1Onceki = ilk;
  aci = sayiyiAciyaCevir(ilk);
  for (uint8_t i = 0; i < 4; i++) aciGecmis[i] = aci;
  hedef = aci;
  kp = (float)analogRead(PIN_KP) * KP_MAX / 1023.0;
  a0 = analogRead(PIN_PEDAL);

  if (sifirlandi) {
    ariza = true;
    digitalWrite(PIN_LED, HIGH);
    Serial.println(F("!! DIKKAT: Arduino MOTOR CALISIRKEN SIFIRLANDI !!"));
    Serial.println(F("!! Adaptoru cek, kablolari kontrol et, sonra 'r' gonder."));
  }
  Serial.println(F("Motor KILITLI. Pedali kapaliya al ve 'r' gonder."));
  yardimYaz();

  wdt_enable(WDTO_120MS);
  sonrakiZaman = micros() + TS_US;
}

// -------------------------- LOOP --------------------------
void loop() {
  wdt_reset();
  komutOku();

  if ((long)(micros() - sonrakiZaman) < 0) return;
  sonrakiZaman += TS_US;
  if ((long)(micros() - sonrakiZaman) >= 0) sonrakiZaman = micros() + TS_US;

  girisleriOku();
  frenGuncelle();
  bool dur = guvenlikKontrol();
  if (!dur && calisiyor) pidAdimi();
  ciktiYaz();
}
