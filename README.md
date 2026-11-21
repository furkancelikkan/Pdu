# PDU — 28 V Akıllı Güç Dağıtım Modülü

28 V aviyonik bara için akıllı güç dağıtım modülü (v1 MVP):
giriş eFuse'u (ters polarite, UVLO, inrush, akım ölçümü) → sönümlü LC filtre → 28→5 V buck → 1 adet 28 V akıllı kanal.
Kart mikrodenetleyiciden bağımsız çalışır; NUCLEO-F401RE yalnızca telemetri okur.

| Klasör | İçerik |
|---|---|
| `hardware/` | KiCad projesi (şema, PCB, proje kütüphaneleri) |
| `docs/` | Proje tanımı, gereksinimler (RVM), hesaplar, görseller |

- Proje tanımı ve kabul kriterleri: [docs/PDU_v1_MVP_Proje_Tanimi.md](docs/PDU_v1_MVP_Proje_Tanimi.md)
- Şema çizim yol haritası: [docs/KiCad_yol_haritasi.png](docs/KiCad_yol_haritasi.png)
- Kart konsepti (temsili): [docs/PDU_v1_kart_konsept.png](docs/PDU_v1_kart_konsept.png)

## Durum
- [ ] Adım 0: KiCad proje iskeleti
- [ ] Adım 1: Giriş koruması
- [ ] Adım 2: LC filtre
- [ ] Adım 3: Buck 28→5 V
- [ ] Adım 4: CH1 28 V kanal
- [ ] Adım 5: Telemetri + test noktaları
- [ ] Adım 6: CH2 ayrık SSPC (opsiyonel)
- [ ] Adım 7: ERC + inceleme
