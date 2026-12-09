# PDU v1 firmware (NUCLEO-F401RE)

Kart Nucleo'suz da güvenle çalışır: eFuse'ların donanım akım sınırı, OVP/UVLO ve ters polarite koruması
mikrodenetleyiciden bağımsızdır. Firmware bunun üstüne **SSPC davranışı** ekler: akım ölçümü, I²t
aşırı yük koruması, yeniden deneme/kilitlenme mantığı ve UART telemetri.

## Koruma katmanları

| Katman | Nerede | Tepki | Ne yakalar |
|---|---|---|---|
| 1. Akım sınırı + hata zamanlayıcı | TPS26631 (U1, U3), donanım | µs mertebesi sınırlama, ~25 ms sonra latch | Kısa devre, sert aşırı akım |
| 2. I²t (termal hafızalı) | `core/pdu_core.c` | Akıma bağlı, örn. CH1 3 A → 1,0 s; 2,5 A → 2,2 s | Donanım sınırının altındaki sürekli aşırı yük |
| 3. Retry / backoff / lockout | `core/pdu_core.c` | 1 s → 2 s → 4 s, 4. tripte LOCKOUT | Tekrarlayan arıza, kablo/yük hasarı |

I²t modeli: `acc += (I² − I_r²)·dt`, `acc ≥ K` olunca trip. `I < I_r` iken `acc` azalır (soğuma).
Trip süresi `t = K / (I² − I_r²)`. Varsayılanlar:

| Kanal | IMON kazancı | I_r | K | Donanım ILIM |
|---|---|---|---|---|
| IN (U1) | 0,3822 V/A (R4 = 13,7 kΩ) | 4,0 A | 9 A²s | ≈ 5,0 A |
| CH1 (U3) | 0,8398 V/A (R11 = 30,1 kΩ) | 2,0 A | 5 A²s | ≈ 3,0 A |

## Durum makinesi

```
        ON komutu                FLT (blank sonrası) / I²t ≥ K
 OFF ───────────────▶ ON ───────────────────────────────▶ TRIP_HW / TRIP_I2T
  ▲                   ▲  ◀──── gecikme 1·2ⁿ s dolunca ─────────┘   │
  │ OFF / RST         │                                            │ retry hakkı bitti
  └──────────── RST ◀─┴──────────────────────────────── LOCKOUT ◀──┘
```

- Açılışta: giriş (IN) açık, CH1 kapalı.
- ON'da 10 s sorunsuz çalışma retry sayacını sıfırlar.
- TRIP'ten ON'a geçişte SHDN düşük→yüksek olur, bu da eFuse latch'ini temizler.
- FLT, açılıştan sonra 50 ms boyunca yok sayılır (inrush/dV/dt rampası).

## UART protokolü (115200 8N1, ST-LINK sanal COM portu)

| Komut | Açıklama |
|---|---|
| `ON CH1` / `OFF CH1` / `RST CH1` | Kanal kontrolü (`IN` de geçerli). LOCKOUT'tan çıkış yalnızca `RST` ile. |
| `STAT` | Kanal başına durum satırı (`S,...`) |
| `TLM 100` | Telemetri periyodu, ms (0 = kapalı, 10–60000) |
| `SET CH1 IR 1.5` | Parametre: `IR` (A), `K` (A²s, 0 = I²t kapalı), `RETRY`, `BASE` (ms) |
| `HELP` | Yardım |

Telemetri satırı:
```
T,t_ms,in_mA,ch1_mA,in_st,ch1_st,in_i2t_pct,ch1_i2t_pct,in_flt,ch1_flt,in_trips,ch1_trips
T,12500,1502,1249,ON,ON,0,0,0,0,0,0
```
Kayıt için `tools/pdu_logger.py` kullanılır.

## Kablolama (J3 → NUCLEO-F401RE)

Pin eşlemesi UM1724 Tablo 16'dan alındı.

| J3 | Sinyal | Nucleo | STM32 |
|---|---|---|---|
| 1 | +3V3 | CN6-4 | — |
| 2 | MCU_IN_EN | D2 | PA10 |
| 3 | IN_FLT | D3 | PB3 |
| 4 | MCU_IN_IMON | A0 | PA0 / ADC1_IN0 |
| 5 | MCU_CH1_EN | D4 | PB5 |
| 6 | CH1_FLT | D5 | PB4 |
| 7 | MCU_CH1_IMON | A1 | PA1 / ADC1_IN1 |
| 8 | GND | CN6-6 | — |

## Derleme

```bash
make -C firmware/test                        # PC'de birim testleri (ASan+UBSan)
firmware/stm32/fetch_deps.sh                 # ST HAL v1.8.6 + CMSIS (sabit sürüm)
make -C firmware/stm32                       # build/pdu_fw.{elf,bin,hex}
make -C firmware/stm32 flash                 # st-flash ile yükle
```
CubeIDE kullanmak istersen `core/` ve `stm32/src/pdu_board.c` dosyalarını CubeMX projesine ekleyip
`main()` içindeki döngüyü kopyalaman yeterli.

## Doğrulama durumu

- [x] 51 birim testi geçiyor: ölçekleme, I²t trip süresi (±%2), termal hafıza, retry/backoff/lockout,
      FLT blanking, komut ayrıştırıcı, tick taşması.
- [x] `arm-none-eabi-gcc 13.2` ile derleniyor: 34 KB flash, 3,7 KB RAM.
- [ ] Gerçek kartta doğrulanmadı. IMON kazancı ±%6 toleranslı; bring-up'ta kalibre edilecek
      (bkz. `docs/test_plani.md` T9).
