# 28 V Akıllı Güç Dağıtım Modülü — v1 MVP Proje Tanımı

*Ön araştırma + mevcut plan + datasheet kontrolleri. Hazırlanma: 14 Kasım 2026.*

---

## 0. Sonuç (önce bunu oku)

**Karar:** Projeyi değiştirme, daralt. Alternatif projelere (A/B/C) geçme. v1 MVP şu:

> **Giriş eFuse'u (ters polarite + UVLO + inrush + giriş akımı ölçümü) → sönümlü LC filtre → 28→5 V buck (TPS54560 sınıfı) → 1 adet 28 V akıllı kanal (entegre eFuse, akım sınırı + IMON + FLT). Kart Nucleo olmadan tek başına çalışır. Nucleo sadece telemetri okur (UART CSV).**

- **Kesilenler:** 5 V anahtarlı kanal, ESC/BLDC testi, PyVISA otomasyonu, UART "protokolü", 4 ayrık akım yükselteci.
- **Stretch (footprint var, vakit kalırsa dizilir):** CH2 = **ayrık SSPC** (şönt + INA240 + komparatör + MOSFET). Aynı kartta entegre eFuse ile ayrık SSPC'yi yan yana ölçmek, mülakatta tek başına bir hikâye olur.
- **Sipariş:** Kasım sonu değil, **16 Aralık hedef**. Kartlar final dönemine denk gelecek; bring-up ve testler **sömestr tatili + Şubat**.
- **Toplam efor tahmini:** ~65–70 saat (kendi tahminim, aşağıda kırılımı var). Haftada 6–10 saatle sığıyor.
- **Tedarik:** Çin'den bireysel PCBA siparişini **birincil yol yapma** (gümrük kuralı değişti, aşağıda). Önce Türkiye'deki aracı firmalardan PCBA teklifi al, sonra karar ver.

Ön araştırmanın en büyük iki katkısı: gümrük riski ve "kart Nucleo'suz çalışsın" fikri. En büyük iki hatası: **28 V hatta INA180 önermesi** (26 V'ta yanar) ve **MIL-STD-704 hattına SMBJ33A TVS koyması** (normal bir geçici rejimde ölür). Ayrıntılar §2'de.

---

## 1. Doğruladığım kaynaklar

| Konu | Bulgu | Kaynak |
|---|---|---|
| Gümrük | 30 € muafiyeti 6 Şubat 2026'da kalktı; posta/hızlı kargoda basitleştirilmiş beyan sona erdi. Kişisel, ticari mahiyette olmayan 0–1500 € eşyada hızlı kargo firması senin adına detaylı beyan verebiliyor (vergi ödenir). | afacangumruk.com.tr, ticaret.gov.tr SSS (05.03.2026) |
| INA180 | Ortak mod aralığı **−0,2 … +26 V** | ti.com/product/INA180 |
| INA240 | Ortak mod **−4 … 80 V**, besleme 2,7–5,5 V, kazanç 20/50/100/200 V/V, SOIC-8 / TSSOP-8 | ti.com/product/INA240 |
| TPS54560 | VIN 4,5–60 V, **abs max 65 V**, 5 A, HSOIC-8 PowerPAD, 100 kHz–2,5 MHz, **harici catch (Schottky) diyot gerekli → asenkron**. Örnek tasarımda B560C-13-F. 24 V→5 V verim eğrisi ~%88 @2 A, ~%87,5 @3 A (Fig. 44, grafikten okuma). EN direnç bölücüyle UVLO ayarlanabiliyor. | TPS54560 datasheet Rev. C, §8.2.2.5 |
| TPS2663x | 4,5–60 V, 31 mΩ, 0,6–6 A ayarlı akım sınırı. **IN abs max −60 … 67 V** (10 ms geçici: −60 … 75 V). IMON 27,9 µA/A (±%6), FLT açık-drain, UVLO pini, OVP pini (yalnız TPS26630/31), dVdT, MODE ile latch/auto-retry, hot-short tepkisi ~1 µs. HTSSOP-20 (PowerPAD) veya VQFN-24. | TPS2663 datasheet Rev. G, ti.com/product/TPS2663 |
| MIL-STD-704F 28 V | Normal sürekli 22–29 V; normal geçici +50 V / −18 V zarfı (Şekil 13; tablo 0 s'de 50 V → 0,1 s'de 29 V); acil durum 16–29 V; elektrikli marş 12–29 V. | MIL-STD-704F (ieee.li kopyası), abbott-tech.com özet |

**Doğrulanmadı:** Özdisan stok durumu, aracı firmaların PCBA yapıp yapmadığı ve fiyatı, SMBJ serisinin tam darbe değerleri, TPS26630 OVP ayar aralığı, 704A'daki 80 V anormal değer.

---

## 2. Ön araştırmanın önerileri: aldım / reddettim

| Ön araştırma önerisi | Karar | Neden |
|---|---|---|
| Gümrük riski, Çin'den bireysel PCBA'dan kaçın | **Alındı, yumuşatıldı** | Kural değişikliği doğru. Ama "kesin 15–20 bin TL" abartı: hızlı kargo detaylı beyanla kişisel eşyayı çekebiliyor. Asıl risk, 5 adet aynı kartın "ticari mahiyet" sayılması. Çözüm: önce aracı firmadan yazılı teklif al. |
| Kanal sayısını 3'ten 1'e indir | **Alındı, değiştirildi** | Tek kanal yeterli. Ama ikinci kanal footprint'ini **ayrık SSPC** olarak koy, dizmesi opsiyonel. Kopyalamak değer katmaz, karşılaştırma katar. |
| 5 V anahtarlı kanalı çıkar | **Alındı** | 28 V kanalla aynı şeyi öğretir, test eforunu artırır. |
| PyVISA otomasyonunu çıkar | **Alındı** | Mülakatta dalga şeklini yorumlamak sorulur, betik değil. Osiloskoptan USB'ye PNG + CSV yeterli. |
| Kart Nucleo'suz çalışsın, EN jumper, FLT LED, IMON header'a | **Alındı, en değerli öneri** | Yazılım hatası donanım testini bloklamaz. |
| 4 katman yerine 2 katman | **Şartlı** | Katman sayısı değil, kesintisiz toprak düzlemi önemli. Aracı firma JLCPCB üzerinden getiriyorsa 4 katmanın fark maliyeti küçük, yerleşim riski daha az → **4 katman kal**. Yerli üretici pahalıysa 2 katman ve alt katman tamamen GND. |
| Elle lehimlenebilir kılıflar (SOIC/HTSSOP/0805) | **Alındı** | PCBA olmazsa zorunlu. TPS54560 (HSOIC-8) ve TPS2663 (HTSSOP-20) PowerPAD'li. Sıcak hava veya alttan via ile lehim gerekir, sadece havya yetmez. |
| TPS54560 "senkron" buck | **Düzeltildi** | TPS54560 **asenkron** (harici Schottky). v1 için sorun değil, hatta "neden asenkron seçtim, diyot kaybı ne kadar" iyi bir mülakat cevabı (§5.2). |
| TPS54560 abs max 60 V | **Yanlış** | Datasheet: 60 V çalışma, **65 V abs max**. |
| Akım ölçümü için INA240 **veya INA180** | **INA180 reddedildi** | INA180 ortak modu en fazla 26 V. 28 V yüksek taraf hattında spesifikasyon dışı. Yalnızca INA240 (80 V) gibi yüksek ortak modlu parçalar. |
| SMBJ33A / SMCJ33A TVS, "VWM ≥ 33 V, kırpma < 55 V" | **Reddedildi** | 704F'in **normal** geçici rejimi 50 V. VWM = 33 V'luk TVS bu darbede iletime girer ve milisaniyeler boyunca bara akımını yutmaya çalışır. TVS µs'lik sivri darbeler içindir, ms'lik surge için değil (§5.1). |
| "Anormal 80 V / 100 ms" | **Doğrulanmadı** | Bu değer 704A'ya ait görünüyor. 704F'in anormal zarfı farklı. Tasarım hedefini 704F'e göre koy. |
| Komparatör körleme "5–20 µs veya 5 ms" | **Tutarsız** | 5 µs ile 5 ms arasında 1000 kat fark var. Ayrık SSPC'ye geçersen LTspice'ta inrush'a göre seçersin. |
| Efor rakamları (22 sa, 48 sa, 153 sa) | **Dayanaksız** | Kaynak yok. Benim tahminim §6'da, o da tahmin. |
| Alternatif A/B/C'ye geç | **Reddedildi (şimdilik)** | PDU zaten üç ilanın kesişimi. A'nın özü CH2 stretch'inde var. **C (yarım köprü + çift darbe testi) motor/itki takımı için çok güçlü. Şubat'tan sonra ikinci proje olarak not et** (§8). |
| RVM, risk/tedarik tablosu, sim–ölçüm korelasyonu, errata | **Alındı** | Proje yönetimi ilanına doğrudan karşılık. Az efor, yüksek getiri. |
| P-FET kapı zeneri | **Gereksiz hale geldi** | Ters polariteyi giriş eFuse'u yapıyor (TPS2663 IN −60 V'a dayanıyor). Ayrık P-FET yok, zener derdi yok. |

---

## 3. v1 MVP kapsamı

### 3.1 Blok şeması

```
28 V GİRİŞ ──► [TVS + giriş eFuse U1]  ──► [Sönümlü LC filtre] ──┬──► [Buck 28→5 V, U2] ──► 5 V ÇIKIŞ (+ yük adımı MOSFET'i)
 (18–32 V)     ters polarite, UVLO,                               │
               inrush, IMON_IN, FLT                               ├──► [CH1: 28 V eFuse U3] ──► 28 V YÜK 1   (MUST)
                                                                  │     ILIM, dVdT, IMON, FLT, EN
                                                                  └──► [CH2: ayrık SSPC]    ──► 28 V YÜK 2   (STRETCH, DNP olabilir)
                                                                        şönt + INA240 + komparatör + MOSFET

Telemetri header'ı: VIN_DIV, V5_DIV, IMON_IN, IMON_CH1, (IMON_CH2), FLT'ler, EN'ler → Nucleo (opsiyonel)
Kart üstü: EN jumper/DIP, FLT LED'leri, Kelvin test noktaları, SW node ve çıkış için osiloskop yay ucu (spring tip) noktaları
```

U1 ve U3 aynı aile (TPS2663x). Bir parçayı öğrenip iki yerde kullanırsın, BOM sade kalır. Varyantı (OVP pini var/yok, latch/auto-retry) 1. haftada datasheet'teki karşılaştırma tablosundan seçeceksin.

### 3.2 Kapsam tablosu

| Blok | v1 | Not |
|---|---|---|
| Giriş: TVS + eFuse (ters polarite, UVLO, inrush, IMON) | **MUST** | |
| Sönümlü LC giriş filtresi | **MUST** | Middlebrook kriteri §5.3 |
| 28→5 V buck, ≥3 A | **MUST** | TPS54560 sınıfı, asenkron |
| CH1 28 V akıllı kanal (entegre eFuse) | **MUST** | |
| VIN, V5 gerilim bölücüler + IMON'lar header'a | **MUST** | |
| 5 V çıkışta yük adımı MOSFET'i (harici direnç konnektörlü) | **MUST** | Ucuz, yük adımı testini mümkün kılıyor |
| Nucleo firmware: ADC → UART CSV, 10 Hz | **SHOULD** | 5–6 saat. Protokol yok, `printf` CSV. |
| CH2 ayrık SSPC | **STRETCH** | Footprint var, dizilmesi opsiyonel |
| Yazılımsal akım kesme, kanal sıralama (sequencing) | **v2** | |
| 5 V anahtarlı kanal, ESC/BLDC, PyVISA | **YOK** | |
| Harici MOSFET'li senkron kontrolcü | **v2** | Zaten planındaydı |
| Surge stopper (80–100 V FET'li) | **v2** | §5.1 |

---

## 4. Gereksinimler ve kabul kriterleri (RVM taslağı)

Hedef sayılar benim önerim. **Kesinleştirmek senin işin**, özellikle lab cihazların belli olunca. Doğrulama yöntemi: A = analiz, S = simülasyon, T = test.

| ID | Gereksinim | Kabul kriteri | Yöntem |
|---|---|---|---|
| REQ-01 | Giriş çalışma aralığı | 18–32 V sürekli çalışmada tüm çıkışlar spesifikasyon içinde | T |
| REQ-02 | Elektrikli marş çökmesi (704F: 12 V) | VIN = 12 V'ta 5 V çıkış regülasyonda (±%3), 1 A yükte | T |
| REQ-03 | Ters polarite | −32 V (akım sınırlı kaynak) 10 s uygulandığında hasar yok, çıkış yok | T |
| REQ-04 | 704F normal geçici +50 V | 50 V'ta kart hasar görmez. Kaynak ≥ 50 V veriyorsa test, vermiyorsa S + A | T veya S+A |
| REQ-05 | UVLO | Açılma/kapanma eşikleri ölçülür, histerezis ≥ 1 V, eşik 16 V'un altında | T |
| REQ-06 | 5 V statik regülasyon | 0–3 A yük ve 12–32 V hat aralığında ±%3 | T |
| REQ-07 | 5 V dalgalanma | ≤ 50 mVpp (20 MHz BW, yay uçlu prob) @ 28 V, 3 A | T |
| REQ-08 | Verim | ≥ %85 @ 28 V, 2 A | T + A (§5.2) |
| REQ-09 | Yük adımı | 0,3 → 2,5 A adımda düşüş ≤ %5, toparlanma ≤ 200 µs | T |
| REQ-10 | CH1 akım sınırı | 3 A ±%10. Kısa devrede çıkış kesilir, kart hasar görmez. Kesme süresi ölçülüp raporlanır (datasheet hot-short ~1 µs ile kıyas) | T |
| REQ-11 | CH1 kapasitif yük | 470 µF yük, inrush ≤ 0,6 A, yanlış tetikleme yok | T + A (§5.4) |
| REQ-12 | Telemetri | VIN, V5, I_IN, I_CH1 ≥ 10 Hz UART CSV. Akım hatası, multimetreye göre ≤ ±%6 FS | T |
| REQ-13 | Isıl | 28 V, tam yükte 30 dk: en sıcak parçada ΔT ≤ 40 °C | T |
| REQ-14 | Bağımsız çalışma | Nucleo takılı değilken REQ-01 … REQ-11 geçer | T |
| REQ-15 | Kesinti (stretch) | 50 ms giriş kesintisinde davranış ölçülür ve raporlanır (5 V düşüyor mu, CH1 yeniden açılıyor mu) | T |

---

## 5. Kritik hesaplar

### 5.1 TVS neden 33 V olamaz (ön araştırmadaki hata)

**Sonuç:** 704F'in normal +50 V geçici rejiminde VWM = 33 V'luk bir TVS, kaynak empedansı ne olursa olsun yüzlerce wattı milisaniyeler boyunca yutmak zorunda kalır. SMB sınıfı bir TVS µs'lik darbe için derecelendirilir. **VWM ≥ 50 V sınıfı TVS seç**, sivri darbeleri o kırpsın. 50 V geçici rejimi ise **TVS değil, 60 V+ dayanımlı silikon** karşılasın (TPS2663 67 V, TPS54560 65 V).

Tepe akım (Ön araştırmadaki formül doğru, uygulaması yanlış):

$$
I_{pk} = \frac{V_{oc} - V_{BR(min)}}{R_{source} + R_{circuit}}
$$

Örnek varsayım: $V_{oc}=50\,\text{V}$, $V_{BR(min)}\approx 36{,}7\,\text{V}$ (33 V'luk TVS için tipik, **doğrulanmadı**), $R_{source}+R_{circuit}=1\,\Omega$ (iyimser):

$$
I_{pk}=\frac{50-36{,}7}{1}\approx 13\,\text{A},\qquad
P\approx V_{C}\cdot I_{pk}\approx 40\,\text{V}\cdot 13\,\text{A}\approx 530\,\text{W}
$$

$$
E \approx 530\,\text{W}\times 12{,}5\,\text{ms}\approx 6{,}6\,\text{J}
$$

600 W'lık (10/1000 µs) bir SMB TVS'nin taşıyabildiği enerji bunun çok altında, mertebe olarak yaklaşık 1 J (**SMBJ datasheet'inden doğrula**). Gerçek bara empedansı 1 Ω'dan çok daha düşük, yani tablo daha da kötü.

**Dürüst sınır:** VWM ≥ 50 V'luk bir TVS'nin nominal $I_{pp}$'deki kırpma gerilimi büyük olasılıkla 67 V'u (TPS2663 abs max) aşar. Yani v1, yüksek enerjili sivri darbelere karşı tam korumalı **değil**. Bunu errata/limitasyon olarak yaz, v2'de 80–100 V FET'li surge stopper öner. Bu cümleyi mülakatta kendin söylersen, TVS'yi ezbere seçen adaydan ayrışırsın.

### 5.2 Buck diyot kaybı ve verim

**Sonuç:** 3 A'de diyot tek başına ~1,5 W yakıyor. Verim ~%87, REQ-08 (≥%85 @ 2 A) gerçekçi. Senkron v2'nin gerekçesi de bu sayı.

$$
D \approx \frac{V_{out}}{V_{in}} = \frac{5}{28}\approx 0{,}18
$$

$$
P_{diyot} \approx V_F \cdot I_{out}\cdot(1-D) \approx 0{,}6\,\text{V}\cdot 3\,\text{A}\cdot 0{,}82 \approx 1{,}5\,\text{W}
$$

($V_F$: datasheet örneğinde B560C için 5 A'de 0,70 V. 3 A'de ~0,6 V varsaydım, **diyot datasheet'inden doğrula**.)

$$
\frac{P_{diyot}}{P_{out}} = \frac{1{,}5}{15}\approx \%10
$$

Bu, datasheet'teki 24 V→5 V eğrisiyle (~%87,5 @ 3 A) tutarlı. Diyot: ≥ 60 V ters gerilim (datasheet önerisi), SMC kılıf, tepe akımı > tepe bobin akımı.

### 5.3 Giriş filtresi kararlılığı (Middlebrook)

**Sonuç:** En kötü durum 12 V girişte, buck'ın negatif giriş empedansı ~8 Ω. Filtrenin çıkış empedansı tepe noktasında bunun en az birkaç kat altında olmalı. Sönümsüz LC bu şartı sağlamaz.

$$
Z_{in,buck} \approx -\frac{V_{in}^2}{P_{in}},\qquad P_{in}=\frac{15\,\text{W}}{0{,}85}\approx 17{,}6\,\text{W}
$$

$$
|Z_{in}|_{18\,V}\approx\frac{18^2}{17{,}6}\approx 18\,\Omega,\qquad
|Z_{in}|_{12\,V}\approx\frac{12^2}{17{,}6}\approx 8{,}2\,\Omega
$$

Örnek başlangıç noktası (LTspice'ta sen doğrulayacaksın): $L_f=4{,}7\,\mu\text{H}$, $C_f=10\,\mu\text{F}$ seramik.

$$
Z_0=\sqrt{\frac{L_f}{C_f}}\approx 0{,}69\,\Omega,\qquad
f_0=\frac{1}{2\pi\sqrt{L_fC_f}}\approx 23\,\text{kHz}
$$

Paralel sönüm kolu: $R_d\approx Z_0\approx 0{,}68\,\Omega$, $C_d\ge 4C_f\approx 47\,\mu\text{F}$ (elektrolitik, kendi ESR'si sönümün bir kısmını sağlayabilir). Hedef: 12 V'ta $|Z_{out,filtre}|_{max} \ll 8\,\Omega$ (≥ 6 dB pay). $f_0$, anahtarlama frekansının (~400–500 kHz) çok altında kalıyor.

### 5.4 CH1 inrush (dVdT) ve başlangıç gücü

**Sonuç:** 470 µF yükü 0,5 A ile şarj etmek için $C_{dVdT}\approx 47\,\text{nF}$, başlangıç ~26 ms. FET bu sürede ortalama ~7 W yakar. **TPS2663'ün termal/SOA sınırıyla kontrol etmek zorunlu**, mülakat sorusu da tam olarak bu.

$$
I_{inrush}=C_{load}\frac{dV}{dt}\;\Rightarrow\;\frac{dV}{dt}=\frac{0{,}5}{470\times10^{-6}}\approx 1064\,\text{V/s}
$$

$$
\frac{dV_{out}}{dt}=\frac{I_{dVdT}\cdot \text{GAIN}_{dVdT}}{C_{dVdT}}
\;\Rightarrow\;
C_{dVdT}=\frac{2\,\mu\text{A}\cdot 25}{1064}\approx 47\,\text{nF}
$$

(2 µA ve 25 V/V: TPS2663 datasheet'inde tipik değerler.)

$$
t_{start}=\frac{28}{1064}\approx 26\,\text{ms},\qquad
\bar P_{FET}\approx \tfrac12 V_{in} I_{inrush}=\tfrac12\cdot 28\cdot 0{,}5 = 7\,\text{W}
$$

### 5.5 IMON direnci

**Sonuç:** ~29 kΩ, 4 A'i 3,3 V ADC tam skalasına oturtur.

$$
V_{IMON}=27{,}9\,\mu\text{A/A}\cdot I_{out}\cdot R_{IMON}
\;\Rightarrow\;
R_{IMON}=\frac{3{,}3}{27{,}9\times10^{-6}\cdot 4}\approx 29{,}6\,\text{k}\Omega
$$

**Doğrulanmadı:** IMON pininin izin verdiği en yüksek gerilim ve ILIM ile IMON arasındaki etkileşim. Datasheet'in "Pin Functions" ve "IMON" bölümüne bak.

---

## 6. Haftalık takvim (haftada 6–10 saat)

Bugün 14 Kasım 2026, Cumartesi. Final haftalarının tarihlerini sen biliyorsun, o haftaları kaydır.

| Hafta | Tarih | İş | Çıktı | ~Saat |
|---|---|---|---|---|
| H1 | 16–22 Kas | Lab güç kaynağı ve osiloskop modellerini öğren (REQ-04'ü belirliyor). **Tedarik kararı:** 2–3 aracı firmadan yazılı teklif (PCBA mı, boş PCB mi?). REQ tablosunu kesinleştir. TPS2663 varyantını seç. | RVM v1.0, tedarik kararı | 6 |
| H2 | 23–29 Kas | §5 hesapları + LTspice: giriş filtresi, buck (datasheet tasarım prosedürü), eFuse ILIM/dVdT. TVS seçimi. | Hesap defteri + sim grafikleri | 8 |
| H3 | 30 Kas–6 Ara | Şema, ERC. Hocaya (Murat Demir) 15 dk şema/giriş koruma incelemesi. | Şema rev A | 8 |
| H4 | 7–13 Ara | Yerleşim (güç katı senin). DRC, stack-up, test noktaları. | PCB rev A | 10 |
| H5 | 14–20 Ara | BOM stok kontrolü, **sipariş (hedef 16 Ara)**. Bu arada: Nucleo firmware'i (ADC→CSV, dev kartında sahte sinyalle), test prosedürü yazımı. | Sipariş + firmware v0.1 + test prosedürü | 8 |
| H6–H8 | 21 Ara–10 Oca | Kargo + final dönemi. Sadece tampon. Yük direnci, kablo ve klemensleri hazırla. | Test düzeneği | 2–3 |
| H9 | finallerden sonraki ilk hafta | Bring-up: akım sınırlı kaynakla blok blok (önce U1, sonra buck, sonra CH1). Her sorun errata'ya. | Bring-up kaydı | 8 |
| H10 | +1 hafta | REQ-01…08 testleri | Ölçüm verisi | 8 |
| H11 | +2 hafta | REQ-09…14 testleri. Vakit varsa CH2 / REQ-15. | Ölçüm verisi | 8 |
| H12 | Şubat sonu | Rapor (sim–ölçüm korelasyonu, errata, v2 planı), GitHub, 1 sayfalık özet | Portfolyo | 6 |

**Toplam ≈ 65–70 saat** (benim tahminim). Kritik yol: H1 tedarik kararı → H4 yerleşim → H5 sipariş. **H1'de tedarik kararı çıkmazsa her şey kayar.**

Başvuru tarihi Şubat'tan önceyse CV'ye "tasarlandı, simüle edildi, üretimde" + RVM + sim grafikleri yaz. Bu da kanıttır. (Baykar 2027 staj başvuru tarihleri: **doğrulanmadı**, kontrol et.)

---

## 7. Tedarik karar kuralı (H1)

1. 2–3 Türkiye merkezli aracıdan (JLCPCB'yi faturalı getiren firmalar) **PCBA dahil** yazılı teklif ve teslim süresi iste.
2. PCBA teklifi bütçene uyuyorsa: **PCBA**. QFN serbest, ama yine de elle tamir edilebilir kılıfları tercih et.
3. PCBA yoksa: aracıdan boş PCB + **stencil**, parçalar yerli distribütörden, montaj okul labında (sıcak hava/hot plate). Bu durumda QFN/0402 yasak.
4. Doğrudan JLCPCB → hızlı kargo: sadece son çare, "ticari mahiyet" riskini bilerek.

Bütçe üst sınırını sen koy. Ben bilmiyorum.

---

## 8. Dobra notlar ve fırsatlar

- **Mülakatta kazandıran şey kartın çalışması değil, ölçümleri yorumlaman.** Errata'yı gizleme. "v1'de X oldu, kök neden Y, v2'de Z" Baykar'ın sorduğu formatın ta kendisi.
- **AI kullanımı:** Datasheet tablosu okumak, RVM şablonu, firmware iskeleti, rapor taslağı için kullan. Güç katı yerleşimi, TVS/SOA kararı ve ölçüm yorumu senin. Mülakatta sorulan da tam olarak bunlar.
- **Fırsat (Mart–Mayıs):** Ön araştırmadaki Alternatif C, yani 28 V yarım köprü + gate driver + **çift darbe testi**, Elektrik Motor ve Sürücü takımı için çok güçlü ve küçük (2 katman, ~20 parça). PDU bittikten sonra ikinci, 3–4 haftalık bir proje olarak değerlendir. Güç elektroniği + gömülü yönüne de birebir uyuyor.
- **Gömülü yazılım:** Bu projede bilerek minimumda tuttum. Ama güç elektroniği + gömülü kesişimi senin için stratejik. v2'de yazılımsal kanal sıralama, arıza kaydı ve CAN telemetri iyi bir sonraki adım olur.

---

**Aşama: 0 → 1'e geçiş (kapsam daraltıldı). Sıradaki adım: lab güç kaynağı + osiloskop modellerini öğren ve 2–3 aracı firmadan PCBA teklifi iste (H1).**
