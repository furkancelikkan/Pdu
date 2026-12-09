# PDU — 28 V Akıllı Güç Dağıtım Modülü (v1)

28 V DC aviyonik bara (MIL-STD-704F) için akıllı güç dağıtım kartı. Tek kart üzerinde:

```
28 V ─▶ J1 ─▶ D1 TVS (SMCJ45CA, çift yönlü)
          ─▶ U1 eFuse TPS26631 (ters polarite, OVP 55,6 V, UVLO 15,5 V, ILIM 5 A, IMON)
          ─┬▶ L1 + sönümlü LC filtre ─▶ U2 TPS54560B buck 400 kHz ─▶ +5 V / 3 A (J4)
           └▶ U3 eFuse TPS26631 (ILIM 3 A, IMON, FLT) ─▶ +28 V CH1 (J2)
J3 ─▶ NUCLEO-F401RE: EN/FLT/IMON ─▶ I²t SSPC firmware + UART telemetri
```

- Kart **mikrodenetleyiciden bağımsız güvenlidir**: kısa devre, aşırı gerilim, ters polarite ve inrush donanımda çözülür.
- Firmware üstüne SSPC davranışı ekler: I²t aşırı yük koruması, retry/backoff/lockout, telemetri.

## Depo yapısı

| Klasör | İçerik |
|---|---|
| `hardware/pduv1/` | KiCad 10 projesi: hiyerarşik şema (01_giris … 05_telemetri), 4 katman PCB, `scripts/` (yerleşim, güç bakırı, kurallar), `fab/` (üretim çıktıları) |
| `firmware/` | `core/` donanımdan bağımsız C99 çekirdek + birim testleri, `stm32/` NUCLEO-F401RE HAL projesi (Makefile), CI |
| `tools/` | `pdu_logger.py`: telemetriyi CSV'ye kaydeder |
| `docs/` | [Tasarım hesapları](docs/hesaplar.md), [Bring-up + test planı](docs/test_plani.md), [Üretim notları](docs/uretim.md), [MVP proje tanımı](docs/PDU_v1_MVP_Proje_Tanimi.md) |

## Temel sayılar (tasarım değerleri, ölçümle doğrulanacak)

| Parametre | Değer | Kaynak |
|---|---|---|
| Giriş aralığı | 15,5–55,6 V çalışma (UVLO/OVP), −60 V ters dayanım | TPS2663 datasheet, `docs/hesaplar.md` §1 |
| 5 V çıkış | 5,00 V, 3 A, 400 kHz, ΔI_L ≈ 0,57 A @ 28 V | §3 |
| CH1 | 28 V, ILIM 2,98 A, SSPC I_r 2 A, trip 1,0 s @ 3 A | §4, `firmware/README.md` |
| Giriş filtresi | f₀ ≈ 24 kHz, 400 kHz'de ≈ 49 dB, Middlebrook sönümü | §2 |
| PCB | 4 katman, 80×60 mm, 1,6 mm, In1 kesintisiz GND | §6 |
| Firmware | 51 birim testi (ASan/UBSan), 34 KB flash | CI |

## Durum

- [x] Şema: 5 sayfa, ERC 0 hata, tüm parçalarda MPN + LCSC kodu
- [x] PCB yerleşimi (courtyard çakışması 0), güç bakırı, GND fan-out
- [ ] Sinyal rotası + DRC 0 + üretim dosyaları (`hardware/pduv1/fab/`)
- [x] Firmware: I²t SSPC, durum makinesi, telemetri; birim testleri + ARM derlemesi CI'da
- [ ] Sipariş, montaj, bring-up, test kampanyası (`docs/test_plani.md`)

## Bilinen sınırlar (v2 adayları)

- **MIL-STD-704 marş rejimi (12 V) desteklenmiyor:** UVLO dahili 15,46 V. v2'de UVLO bölücüsü eklenecek.
- **Asenkron buck:** 3 A'de D2'de ≈ 1,7 W kayıp. v2'de senkron buck.
- **Hold-up yok:** 50 ms güç kesintisinde 5 V düşer (T5'te ölçülecek).
- **Bara gerilimi ölçülmüyor:** Telemetride yalnızca akım var. v2'de VIN bölücü → ADC.
- **TVS sınırı:** SMCJ45CA'nın tam Ipp'deki VC'si (72,7 V), U1'in 67 V mutlak maksimumunu aşar. DO-160 spike seviyesi için yetersiz.
