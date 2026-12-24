%% Gaz kelebegi prototipi - olculen gercek degerler (17 Aralik 2026)
% Bu dosya MATLAB/Simulink calismasi icin hazirlandi.
% Calistirmak icin: bu klasorde "sabitler" yazin. Degiskenler calisma alanina gelir,
% iki olcum dosyasi da tablo olarak yuklenir.

%% Donanim
% Motor: GA25-370, 6 V, 60 rpm (yuksuz, etiket). Adaptor 6 V 2 A.
% Surucu: L9110S, B kanali (D5 = B-IA, D6 = B-IB). Fren = iki giris HIGH.
% Arduino Uno, PWM 8 bit (0-255), D5/D6 PWM frekansi ~980 Hz.
V_besleme      = 6.0;        % V
motor_rpm_etik = 60;         % rpm, yuksuz (etiket degeri)
PWM_TAM        = 255;

%% Kelebek potu (A1) kalibrasyonu
A1_KAPALI = 582;             % 0 derece
A1_ACIK   = 932;             % 90 derece
sayi_per_derece = (A1_ACIK - A1_KAPALI) / 90;   % ~3,89 sayi/derece
A1_GUVENLI = [570 945];      % disina cikarsa ariza

%% Surtunme ve hiz (acik cevrim testleri, 16 Aralik)
PWM_KALKIS = 60;             % iki yonde de kelebegi oynatan en dusuk PWM
% En yuksek hiz (derece/s), 100 ms araliktaki en buyuk degisimden:
hiz_acma   = [60 41.1; 80 66.9; 100 92.6; 150 146.6];   % [PWM  derece/s]
hiz_kapama = [60 41.1; 80 72.0; 150 159.4];
% PID basamak testinden (PWM 186-192): hiz en az ~150-180 derece/s. Kararli hiza ulasilmadi, tavan bilinmiyor.
% Fren sonrasi kayma (durma komutundan sonra, sayi): PWM 150 -> 44-50, PWM 100 -> ~32, PWM 80 -> ~11

%% PID kodu (pid_kontrol.ino surum 1.4) ayarlari
Ts          = 0.005;         % s, kontrol dongusu 5 ms
FILTRE_N    = 8;             % A1 hareketli ortalama (40 ms)
Kp          = 9.1;           % PWM/derece (basamak testinde A2 potundan)
Ki          = 0;
Kd          = 0.30;          % PWM/(derece/s), turev olcumden, 20 ms pencere + EMA 0,2
PWM_MIN     = 60;            % surtunme payi: cikis = isaret*(PWM_MIN + |u|)
PWM_MAX     = 200;
PWM_EGIM    = 8;             % PWM her 5 ms'de en fazla bu kadar artar
KALKIS_EK   = [5 40];        % kipirdamazsa her 50 ms +5, en fazla +40
OLU_IC      = 0.8;           % derece: hata bundan kucukse fren
OLU_DIS     = 1.5;           % derece: hata bundan buyukse tekrar sur
HEDEF_HIZ   = 180;           % derece/s, hedef hiz siniri
HEDEF_ARALIK = [2 88];       % derece
UC_YAVAS    = [10 90];       % uca 10 dereceden yakinsa PWM tavani 90'a iner

%% Olcum dosyalari
basamak = readtable('pid_basamak_testi_kp9.csv');      % t_ms, hedef, aci, pwm (~10 ms aralik)
acik    = readtable('acik_cevrim_motor_testleri.csv'); % test, yon, pwm_ayar, t_ms, a1, aci_derece, motor

basamak.t = basamak.t_ms / 1000;   % saniye

fprintf('Yuklendi: basamak testi %d satir, acik cevrim %d satir.\n', height(basamak), height(acik));
