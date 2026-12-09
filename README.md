# PDU — 28 V Akıllı Güç Dağıtım Modülü (v1)

28 V DC aviyonik bara (MIL-STD-704F) için akıllı güç dağıtım kartı. Tek kart üzerinde:

```
28 V ─▶ J1 ─▶ D1 TVS (SMCJ45CA, çift yönlü)
          ─▶ U1 eFuse TPS26631 (ters polarite, UVLO 11,05 V, OVP 55,5 V, ILIM 5 A, IMON)
          ─┬▶ L1 + sönümlü LC filtre ─▶ U2 TPS54560B buck 400 kHz ─▶ +5 V / 3 A (J4)
           └▶ U3 eFuse TPS26631 (UVLO 11,07 V, ILIM 3 A, IMON, FLT) ─▶ +28 V CH1 (J2)
J3 ─▶ NUCLEO-F401RE: EN/FLT/IMON/VBUS ─▶ I²t SSPC firmware + bara izleme + UART telemetri
```

- Kart **mikrodenetleyiciden bağımsız güvenlidir**: kısa devre, aşırı gerilim, ters polarite ve inrush donanımda çözülür.
- Firmware üstüne SSPC davranışı ekler: I²t aşırı yük koruması, retry/backoff/lockout, bara gerilimi sınıflandırma (704 NORMAL/LOW/HIGH, min/maks), telemetri.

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
| Giriş aralığı | 11,05–55,5 V çalışma (UVLO/OVP; 704 marş rejimi 12 V dahil), −60 V ters dayanım | TPS2663 datasheet §9.2.2.2, `docs/hesaplar.md` §1 |
| Bara ölçümü | 200k/10k bölücü → ADC, tam ölçek 69,3 V, `CAL` ile kalibrasyon | §5 |
| 5 V çıkış | 5,00 V, 3 A, 400 kHz, ΔI_L ≈ 0,57 A @ 28 V | §3 |
| CH1 | 28 V, ILIM 2,98 A, SSPC I_r 2 A, trip 1,0 s @ 3 A | §4, `firmware/README.md` |
| Giriş filtresi | f₀ ≈ 24 kHz, 400 kHz'de ≈ 49 dB, Middlebrook sönümü | §2 |
| PCB | 4 katman, 80×60 mm, 1,6 mm, In1 kesintisiz GND | §7 |
| Firmware | 74 birim testi (ASan/UBSan), 35 KB flash | CI |

## Durum

- [x] Şema: 5 sayfa, ERC 0 hata, tüm parçalarda MPN + LCSC kodu
- [x] PCB yerleşimi (courtyard çakışması 0), güç bakırı, GND fan-out
- [ ] Sinyal rotası + DRC 0 + üretim dosyaları (`hardware/pduv1/fab/`)
- [x] Firmware: I²t SSPC, durum makinesi, telemetri; birim testleri + ARM derlemesi CI'da
- [ ] Sipariş, montaj, bring-up, test kampanyası (`docs/test_plani.md`)

## Bilinen sınırlar (v2 adayları)

- **Asenkron buck:** 3 A'de D2'de ≈ 1,7 W kayıp. v2'de senkron buck.
- **Hold-up yok:** 50 ms güç kesintisinde 5 V düşer (T5'te ölçülecek).
- **Bara sınıfı yalnızca raporlanır:** Firmware LOW/HIGH'ta kanal kapatmaz; koruma U1/U3 UVLO/OVP'de.
- **CH1 OVP dahili 34,3 V:** 704 +50 V geçici rejiminde CH1 bilerek kesilir (yük koruması); U1 ve 5 V tarafı çalışmaya devam eder.
- **TVS sınırı:** SMCJ45CA'nın tam Ipp'deki VC'si (72,7 V), U1'in 67 V mutlak maksimumunu aşar. DO-160 spike seviyesi için yetersiz.
