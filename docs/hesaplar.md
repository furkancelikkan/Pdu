# PDU v1 — Tasarım hesapları

Her sayının kaynağı satırında yazılı. "Doğrulanmadı" yazanlar ölçümle kapatılacak (bkz. `test_plani.md`).

## 0. Gereksinim çerçevesi (MIL-STD-704F, 28 V DC)

| Rejim | Gerilim | Tasarım cevabı |
|---|---|---|
| Normal | 22–29 V | Tüm bloklar tam performans |
| Anormal / geçici aşırı gerilim | 50 V'a kadar | TVS iletmez (VBR ≥ 50 V), U1 OVP 55,6 V'ta keser, buck 60 V+ dayanır |
| Geçici düşük gerilim | 18 V'a kadar | U1 UVLO 15,46 V'un üstünde, kanal açık kalır |
| Acil / marş | 16–29 V / 12–29 V | 16 V'ta çalışır. **12 V marş desteklenmez** (UVLO dahili 15,46 V), bilinen sapma |
| Ters polarite | −28 V | TPS2663 ters akım blokajı + çift yönlü TVS |

## 1. Giriş koruması — D1, U1 (TPS26631)

**TVS: SMCJ45CA (çift yönlü).** Littelfuse datasheet: VR = 45 V, VBR = 50,0–55,3 V, VC = 72,7 V @ 20,6 A.

- Tek yönlü TVS ters polaritede kaynağı kısa devre eder. Çift yönlü olunca −28 V'ta iletmez, ters blokajı U1 yapar.
- VR = 45 V > 29 V normal, VBR(min) = 50 V ≥ 704 geçici üst sınır. Yani 50 V geçici rejimde TVS ısınmaz.
- **Risk:** VC = 72,7 V (tam Ipp'de), U1'in mutlak maksimumu 67 V'u aşar (TI datasheet, 60 V/6 A, abs max 67 V).
  704'ün kendi geçici rejimleri (≤ 50 V) için sorun yok. DO-160 Bölüm 17 tipi yüksek enerjili spike'lar için
  v2'de daha düşük VC'li TVS gerekir (örn. 5 kW sınıfı ya da TVS + seri direnç). Bu sınır bilinçli olarak kabul edildi.

**U1 eFuse ayarları** (TPS2663 datasheet; RON = 31 mΩ, ILIM doğruluğu ±%7, IMON 27,9 µA/A ±%6):

| İşlev | Eleman | Değer | Sonuç |
|---|---|---|---|
| OVP | R1 / R2 | 453 kΩ / 10 kΩ | Kesme 55,6 V, geri dönüş 51,9 V |
| UVLO | UVLO → GND (dahili) | — | 15,46 V açılış / 14,47 V kapanış |
| Akım sınırı | R3 | 3,57 kΩ | I_LIM = 18 / R[kΩ] = **5,04 A** |
| Akım ölçümü | R4 | 13,7 kΩ | V_IMON = 27,9 µA/A × 13,7 kΩ = **0,382 V/A**, 3,3 V ≈ 8,6 A |
| Yumuşak başlatma | C1 (dVdT) | 47 nF | ~0,5 A inrush @ 470 µF (önceki oturum hesabı, T6'da ölçülecek) |
| Hata modu | MODE açık | — | Latch, firmware SHDN ile resetler |

Kayıp: tam yükte giriş akımı ≈ 3,6 A (aşağıda). P = I²·RON = 3,6² × 0,031 ≈ **0,40 W**. HTSSOP-20 EP + termal vialar + iç GND düzlemi yeterli.

## 2. LC giriş filtresi — L1, C5, C6, R5, C7

Filtre yalnızca buck'ın önünde. CH1 yükü filtreden geçmez, böylece L1'e 3 A yük akımı binmez.

$$f_0 = \frac{1}{2\pi\sqrt{L C}} = \frac{1}{2\pi\sqrt{4{,}7\,\mu H \cdot 9{,}4\,\mu F}} \approx 23{,}9\ \text{kHz}$$

400 kHz'de ikinci derece zayıflama yaklaşık 40·log(400/23,9) ≈ **49 dB**.

**Sönüm (Middlebrook):** Buck'ın giriş empedansı negatif dirençtir (sabit güç yükü). Sönümsüz LC tepesi
buck'ı kararsız yapabilir.

- Karakteristik empedans Z₀ = √(L/C) = √(4,7 µ/9,4 µ) ≈ 0,71 Ω.
- R5 = 0,68 Ω ≈ Z₀ seçildi.
- C7 = 47 µF ≈ 5 × C, R5'i DC'den ayırır, kayıp yalnızca AC'de oluşur.

**L1 (Bourns SRP7028A-4R7M):** Isat 10 A, Irms 5,5 A, DCR ≤ 40 mΩ. Buck giriş akımı en fazla ≈ 1,2 A @ 14,5 V (UVLO sınırı), marj geniş.

## 3. Buck 28 V → 5 V — U2 (TPS54560B), L2, D2

- **Frekans:** R8 = 243 kΩ → f_sw ≈ 400 kHz.
- **Çıkış:** V_out = 0,8 V × (1 + 53,6/10,2) = **5,004 V**.
- **Görev oranı:** D = 5/28 ≈ 0,18 (28 V), 5/55,6 ≈ 0,09 (OVP sınırı).

Bobin dalgalanması:

$$\Delta I_L = \frac{(V_{in}-V_{out})\,D}{L f_{sw}}$$

- 28 V: (23 × 0,179) / (18 µH × 400 kHz) = **0,57 A**
- 55,6 V: **0,63 A**

3 A yükte bu %19–21 eder. Tepe akım ≈ 3,3 A, L2 (SRP1245A-180M) Isat = 11 A, Irms = 7,5 A.

**Çıkış dalgalanması:** 3 × 47 µF / 10 V X7R. 5 V DC-bias'ta etkin kapasite ≈ 90 µF varsayıldı (**doğrulanmadı**).

$$\Delta V \approx \frac{\Delta I_L}{8 f_{sw} C} = \frac{0{,}63}{8 \cdot 400k \cdot 90\mu} \approx 2{,}2\ \text{mV}$$

Buna ESR/ESL eklenir. T7'de ölçülecek.

**D2 (SS510C, 100 V / 5 A):**

- Gerilim marjı: U1 OVP 55,6 V'ta kestiği için D2 ve U2'nin gördüğü en yüksek gerilim ≈ 56 V. 100 V diyotla marj %44.
  (B560C 60 V'ta marj %7 idi, bu yüzden değiştirildi.)
- Kayıp: I_D,ort = I_o(1 − D) = 3 × 0,82 ≈ 2,5 A. V_F ≈ 0,7 V alınırsa (datasheet 5 A'de 0,85 V) **≈ 1,7 W**.
- Asenkron buck'ın asıl zayıflığı budur. 3 A'de verim ≈ %85 bekleniyor. v2: senkron buck.

**Kompanzasyon:** R9 16,9 kΩ, C13 8,2 nF, C14 47 pF (TPS54560 datasheet tasarım prosedürü). Faz payı **doğrulanmadı**, T7 yük basamağı testi ile kontrol edilecek.

**Yerleşim (hot loop):** C5/C6 GND ucu D2 anodundan 3 mm uzakta. Döngü F.Cu üzerinde, altında In1 kesintisiz GND var. SW bakırı küçük tutuldu, FB ağı SW'den uzakta.

## 4. CH1 28 V akıllı kanal — U3 (TPS26631), D3

| İşlev | Eleman | Değer | Sonuç |
|---|---|---|---|
| Akım sınırı | R10 | 6,04 kΩ | 18/6,04 = **2,98 A** (±%7) |
| Akım ölçümü | R11 | 30,1 kΩ | **0,840 V/A**, 3,3 V ≈ 3,93 A |
| Yumuşak başlatma | C17 | 47 nF | Giriş ile aynı |
| Serbest geçiş | D3 SS110 | 100 V / 1 A | Endüktif yük kapanışında OUT'un negatife inmesini kelepçeler |

Kayıp: 3 A × 3 A × 31 mΩ = **0,28 W**.

**SSPC trip eğrisi** (firmware, `firmware/README.md`): I_r = 2,0 A, K = 5 A²s.

| Akım | Trip süresi |
|---|---|
| 2,0 A | Trip yok |
| 2,5 A | 2,2 s |
| 3,0 A | 1,0 s |
| > 3,0 A | Donanım ILIM devreye girer, ~25 ms hata zamanlayıcısı sonrası latch |

## 5. Akım bütçesi

| Yük | Akım @ 28 V |
|---|---|
| CH1 (tam) | 3,0 A |
| 5 V × 3 A / %85 verim | 0,63 A |
| **Toplam** | **3,6 A** < U1 ILIM 5,04 A ✓ |

## 6. PCB

**Stackup:** 4 katman, 1,6 mm (JLC04161H-7628 sınıfı).

| Katman | Kullanım |
|---|---|
| F.Cu | Güç zonları + bileşenler |
| In1 | Kesintisiz GND |
| In2 | Sinyal + GND dolgusu |
| B.Cu | Sinyal + GND dolgusu |

Dış katmanlar 1 oz, iç katmanlar 0,5 oz.

**Akım taşıma (IPC-2221, dış katman, 1 oz):**

- 5 A, ΔT = 20 °C için gereken genişlik ≈ 1,8 mm.
- Güç zonlarının en dar yeri ≥ 2,5 mm (RAW/PROT/CH1), dolayısıyla marj var.
- Ince hesap (genişlik w, kesit A [mil²]):

$$A = \left(\frac{I}{0{,}048\,\Delta T^{0{,}44}}\right)^{1/0{,}725}$$

**Açıklık:**

- Varsayılan 0,2 mm (JLC 4 katman min. 0,09 mm). IC pad aralıkları 0,2 mm olduğu için güç netlerinde de 0,2 mm.
- ≤ 60 V için lehim maskeli dış katmanda IPC-2221 B4 sütunu (0,13 mm) karşılanıyor.

**Vialar:**

- Sinyal: 0,6/0,3 mm.
- GND fan-out: her SMD GND pedi için.
- Buck sıcak döngüsü: 6 adet dikiş viası.

Betikler: `hardware/pduv1/scripts/` (yerleşim, güç bakırı, kurallar). Aynı sonucu tekrar üretirler.
