# PDU v1 — Bring-up ve test planı

**Amaç:** Her tasarım iddiasını ölçümle kapatmak. Ölçülmemiş sayı CV'ye girmez.

**Kayıt kuralı:** Her test için şunlar saklanır:
- `olcum/Txx_<ad>.csv` dosyası (`tools/pdu_logger.py` ile)
- Osiloskop ekran görüntüsü
- Aşağıdaki tablodaki "Sonuç" sütunu

## Ekipman

| Cihaz | Durum |
|---|---|
| Prolink P-6010PE ayarlı DC kaynak | Ön panel 10 A. **60 V üst sınırı doğrulanmadı**, OVP testi buna bağlı. |
| OWON 12 bit osiloskop | Model ve bant genişliği teyit edilecek |
| Multimetre (akım ölçümlü) | |
| Yük | Elektronik yük ya da güç direnci seti: 28 V için 10 Ω/100 W ≈ 2,8 A; 5 V için 2,5 Ω/25 W ≈ 2 A |
| Şönt | 0,1 Ω / 3 W (inrush ve akım dalga şekli için) |
| NUCLEO-F401RE + USB | |

**Güvenlik:**
- 28 V'ta akım sınırı her zaman ayarlı olmalı.
- İlk enerjide 100 mA limit kullanılır.
- Kısa devre testlerinde kart kapalı kutuda değil, açık masada test edilir.
- Laboratuvarın yazılı onayı alınır.

---

## A. Bring-up (sırayla, bir adım geçmeden sonrakine geçilmez)

| # | Adım | Beklenen | Sonuç |
|---|---|---|---|
| B1 | Görsel kontrol: U1/U2/U3 yönü (pin 1 noktası), D1 (çift yönlü, yönsüz), D2/D3 katot çizgisi, C7 elektrolitik + ucu | Hata yok | |
| B2 | Enerjisiz direnç ölçümü: +28V_RAW–GND, +28V_PROT–GND, +5V–GND, SW–GND, +28V_CH1–GND | Hepsi > 1 kΩ (kısa devre yok) | |
| B3 | 9 V, 100 mA limit (UVLO altı) | U1 kapalı; +28V_PROT ≈ 0 V; akım < 5 mA | |
| B4 | 18 V, 200 mA limit | +28V_PROT ≈ 18 V; +5V = 5,00 V ± %2; D4 yanar | |
| B5 | 28 V, 500 mA limit | Boşta akım kaydı (beklenen < 30 mA, **doğrulanmadı**) | |
| B6 | Nucleo bağla, firmware yükle, `STAT`, `BUS` | `S,IN,ON`, `S,CH1,OFF`; `B,NORMAL,V≈28000mV` | |
| B7 | `ON CH1`, yüksüz | +28V_CH1 ≈ 28 V, D5 yanar, `CH1_FLT=0` | |

## B. Fonksiyonel ve MIL-STD-704 tipi testler

| # | Test | Yöntem | Geçme kriteri |
|---|---|---|---|
| T1 | Ters polarite | −28 V, 100 mA limit, 10 s | Akım < 1 mA, kart hasarsız, sonra B4 tekrar geçer |
| T2 | UVLO eşikleri | 9→14 V ve 14→9 V rampa, 0,05 V adım; U1 için +28V_PROT, U3 için (`ON CH1`) +28V_CH1 izlenir | U1: açılış 11,05 V, kapanış 10,33 V. U3: 11,07 / 10,35 V. Tolerans ±%3 (eşik ±%2 + direnç ±%1) |
| T3 | OVP eşikleri | 28→58 V rampa, yüksüz (kaynak 60 V verebiliyorsa) | CH1 34,3 V'ta keser (U3 dahili OVP). U1 ≈ 55,5 V'ta keser, ≈ 51,9 V'ta döner; +5V kesmede düşer, dönüşte toparlanır |
| T4 | 704 geçici aşırı gerilim (yaklaşık) | 28 V → 50 V basamak, 100 ms, 5 V'ta 1 A yük, CH1 açık | +5V sapması < %5; U1 açık kalır; CH1 OVP ile keser ve basamak bitince geri gelir (FLT'nin OVP'de aktif olup olmadığı **doğrulanmadı**, logda gözlenecek); `BUS` → `N_HIGH=1`, MAX ≈ 50 V; TVS ısınmaz |
| T5 | 704 güç kesintisi | 28 V'u MOSFET/röle ile 50 ms kes (Nucleo USB'den beslenir) | Davranışı kaydet. Hold-up kondansatörü yok, +5V'un düşmesi bekleniyor. Toparlanma süresini ölç (v2 gereksinimi). `BUS` MIN ≈ 0 V, `N_LOW` = 1 |
| T6 | Inrush | Çıkışa 470 µF, CH1 ON; şönt üzerinden akım | Tepe akım ≈ 0,5 A, dV/dt rampası düzgün, FLT tetiklenmez |
| T7 | Buck: regülasyon, dalgalanma, verim, kararlılık | 0 / 0,5 / 1 / 2 / 3 A yük; uç-namlu prob ile dalgalanma (20 MHz BW); 0,5→2 A yük basamağı | V_out %±2; dalgalanma < 30 mV p-p; verim tablosu; basamakta salınım ≤ 2 tepe (faz payı yeterli) |
| T8 | CH1 akım sınırı + latch | 28 V, CH1 çıkışını 1 Ω/50 W ile yükle (I²t kapalı: `SET CH1 K 0`) | Akım ≈ 2,98 A'de sınırlanır (±%7); ~25 ms sonra latch; `TRIP_HW`; 1 s sonra retry |
| T9 | IMON doğruluğu ve kalibrasyon | 0,25 → 3,0 A, 6 nokta, DMM ile karşılaştır | Hata < %±6 (datasheet). Kazanç/ofset düzeltmesi hesapla ve firmware'e yaz |
| T10 | I²t trip süresi | `SET CH1 K 5`, 2,5 A ve 3,0 A yük; `pdu_logger.py` ile kayıt | 2,5 A → 2,2 s ±%10; 3,0 A → 1,0 s ±%10 (IMON hatası dahil) |
| T11 | Retry / lockout | Sürekli 3,5 A aşırı yük | Trip→1 s→trip→2 s→trip→4 s→trip→LOCKOUT; `RST CH1` ile çıkış |
| T12 | Termal | CH1 2 A + 5 V 2 A, 30 dakika; termokupl/IR ile U1, U3, D2, L2 | Tüm parçalar < 85 °C (ortam 25 °C); en sıcak noktayı raporla |
| T13 | Kısa devre (sert) | CH1 çıkışını kalın kabloyla kısa devre et | Kart hasarsız, FLT ve latch, RST sonrası normal |
| T14 | VBUS ölçüm doğruluğu + kalibrasyon | 12 / 18 / 22 / 28 / 29 / 50 V; DMM ile karşılaştır; 28 V'ta `CAL <DMM değeri>` | CAL öncesi hata < %±3, CAL sonrası < %±0,5 (tüm noktalarda) |
| T15 | 704 geçici düşük gerilim | 28 → 18 V basamak, 100 ms (kaynak programlanabiliyorsa), CH1 1 A, 5 V 1 A | Kanallar açık kalır, +5V %±2 içinde; `BUS` → `N_LOW=1`, MIN ≈ 18 V |
| T16 | 704 marş (12 V) | 0 → 12 V açılış ve 12 V'ta 60 s; 5 V'ta 1 A yük; sonra `ON CH1` (dirençsel 0,5 A) | U1 açılır, +5V = 5,00 V %±2; CH1 açılır; FLT yok. Giriş akımını kaydet (§6 bütçesiyle karşılaştır) |

**Kabul:** B1–B7 ve T1, T2, T6, T7, T8, T9, T10, T11, T14, T16 zorunlu. T3/T4 kaynak 60 V verebiliyorsa yapılır. T5, T12, T13 ve T15 v2 için veri toplar.

## C. Rapor ve CV şablonu (yalnızca ölçülen sayılarla doldur)

- 28 V aviyonik bara için 4 katmanlı akıllı güç dağıtım kartı tasarladım ve ürettim: eFuse giriş koruması (ters polarite, OVP __ V, UVLO __ V; 704 12 V marş rejimi dahil), bara gerilimi izleme, 400 kHz buck 28→5 V (%__ verim @ __ A) ve I²t korumalı SSPC kanalı.
- STM32 üzerinde termal hafızalı I²t koruma + retry/lockout durum makinesi yazdım. Trip süresi ölçümle hesaplanandan %__ sapıyor (2,5 A'de __ s).
- MIL-STD-704F esinli test planı yürüttüm: __ test, __ geçti. Bulunan sorunlar ve v2 düzeltmeleri: __.
