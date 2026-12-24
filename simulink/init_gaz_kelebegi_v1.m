% init_gaz_kelebegi_v1.m - gaz_kelebegi_v1.slx parametreleri
% Birimler: aci [deg], hiz [deg/s], kontrol [PWM, -255..255], zaman [s]
% Kaynak: varsayimlar.md (6 Aralik 2026). "VARSAYIM" isaretli degerler olculmedi.
%
% DIKKAT: Bu betik modelin InitFcn'i ile her simulasyon/guncellemede calisir ve
% base workspace'e su degiskenleri YAZAR: tesis, sensor, ctrl, simcfg, ref_prof.
% (Ad "sim" degil "simcfg": base workspace'te sim fonksiyonunu golgelememek icin.)
%
% Turetilen degerler (alfa, Kb) burada SAKLANMAZ; blok parametrelerinde ifade
% olarak yazilidir, boylece setVariable ile ctrl degisince eski kalmazlar:
%   alfa = ctrl.N*ctrl.Ts/(1+ctrl.N*ctrl.Ts)     (N=50, Ts=0.005 -> 0.2)
%   Kb   = ctrl.Ki/ctrl.Kp                        [1/s]
%   FIR  = ones(1,sensor.ort_n)/sensor.ort_n
%
% Arduino dongu sirasi (her ctrl.Ts = 5 ms; Simulink kontrolcusu birebir ayni):
%   1) y_k  = son sensor.ort_n A1 okumasinin ortalamasi [deg]   (CSV'deki aci_deg)
%   2) r    = hedef, [hedef_min, hedef_max] araligina kirpilir; e = r - y_k
%   3) aktif: |e| > e_ac (1.2 deg) -> 1 ; |e| < e_kapat (0.8 deg) -> 0 ; arada eski deger
%   4) Turev (olcumden, filtreli):
%        D_ham = -(y_k - y_{k-1})/Ts
%        D_f   = D_f + alfa*(D_ham - D_f),   alfa = N*Ts/(1+N*Ts)
%        u_D   = Kd*D_f
%   5) u_pid  = Kp*e + I + u_D            (I'nin ESKI degeri kullanilir)
%   6) u_komp = PWM_MIN_komp*tanh(e/E0)
%   7) u_kirp = kirp(u_pid + u_komp, -PWM_MAX, +PWM_MAX)
%   8) u_iz   = u_kirp - u_komp           (anti-windup son kirpmayi gorur)
%   9) aktif ise I = I + Ts*(Ki*e + Kb*(u_iz - u_pid)); degilse I donar
%      (u eski I ile hesaplanir -> kirpilir -> I guncellenir = Forward Euler karsiligi)
%  10) pwm = aktif ? round(u_kirp) : 0   (Arduino'da round(); sifirdan uzaga yuvarlar)
%
% Not: Kb = Ki/Kp oldugu icin Ki = 0 iken anti-windup da devre disidir (I zaten yok).
%      Kp = 0 yapilacaksa Kb ifadesi tanimsiz olur.

%% Tesis: surucu + motor + reduktor (varsayimlar.md 3)
tesis.K       = 1.7;    % (deg/s)/PWM, hiz kazanci = 330/(255-60)        VARSAYIM
tesis.tau     = 0.03;   % s, mekanik zaman sabiti                         VARSAYIM
tesis.PWM_MIN = 60;     % PWM, donmeye baslama esigi (olu bolge)          VARSAYIM
tesis.bosluk  = 1.5;    % deg, reduktor boslugu (backlash genisligi)      VARSAYIM
tesis.Vbes    = 6.2;    % V, bilgi amacli; etkisi K'nin icinde            VARSAYIM
tesis.theta0  = 10;     % deg, baslangic acisi (S10_80 testi)

%% Sensor: WH148 pot + 10 bit ADC (varsayimlar.md 3, 3a)
sensor.q            = 0.29;  % deg/adim, ADC nicemleme adimi              VARSAYIM
sensor.gurultu_adim = 1;     % +/- adim, duzgun dagilimli gurultu          VARSAYIM
sensor.seed         = 2026;  % sabit tohum: tekrarlanabilirlik
sensor.ort_n        = 4;     % hareketli ortalama eleman sayisi            VARSAYIM (3a)

%% Kontrolcu (Arduino birimleri)
ctrl.Ts           = 0.005;  % s, sabit dongu suresi
% Baslangic kazanclari: yalnizca modelin calistigini sinamak icin, ayar degildir.
% Tarama araliklarinin ortasindan (varsayimlar.md 4); PID taramasi D3'te.
ctrl.Kp           = 5;      % PWM/deg
ctrl.Ki           = 0.5;    % PWM/(deg*s)
ctrl.Kd           = 0.05;   % PWM*s/deg
ctrl.E0           = 1;      % deg, kompanzasyon tanh olcegi
ctrl.N            = 50;     % rad/s, turev filtresi (alfa = 0.2)          VARSAYIM (3a)
ctrl.PWM_MIN_komp = 60;     % PWM, kontrolcunun PWM_MIN tahmini           VARSAYIM
ctrl.PWM_MAX      = 255;    % PWM, son kirpma (doyum testi icin 180)
ctrl.hedef_min    = 2;      % deg
ctrl.hedef_max    = 88;     % deg
ctrl.e_kapat      = 0.8;    % deg, |e| bunun altina inince motor durur, I donar
ctrl.e_ac         = 1.2;    % deg, |e| bunu asinca yeniden surulur

%% Simulasyon ayarlari
simcfg.dt       = 0.001;  % s, sabit adim (ode4); ctrl.Ts bunun 5 kati
simcfg.t_son    = 2;      % s
simcfg.mod      = 0;      % 0: kapali cevrim (kontrolcu PWM'i), 1: acik cevrim sabit PWM
simcfg.pwm_acik = 150;    % PWM, mod = 1 iken motora verilen sabit deger (Mod 2 "P150")

%% Referans: [zaman_s  hedef_deg]; ayni zaman iki kez yazilirsa basamak olur
ref_prof = [0 10; 0.5 10; 0.5 80; simcfg.t_son 80];   % S10_80
