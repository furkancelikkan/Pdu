# PDU v1 â€” Ãœretim NotlarÄ±

> **Durum (2026-12-10): Ã¶n Ã¼retim taslaÄŸÄ±.** GÃ¼Ã§ bakÄ±rÄ±, GND dolgularÄ± ve yerleÅŸim tamam; DRC 0 hata (6 serigrafi uyarÄ±sÄ±), ÅŸemaâ€“PCB eÅŸleÅŸmesi 0 sorun. **49 baÄŸlantÄ± rotasÄ±z** (40 sinyal + 9 gÃ¼Ã§ ara baÄŸlantÄ±sÄ±). Bu yÃ¼zden `fab/` altÄ±ndaki Gerber'lar **sipariÅŸ edilemez**; rota tamamlanÄ±p DRC'de "unconnected = 0" gÃ¶rÃ¼lmeden PCB sipariÅŸi verilmez.

## 1. Dosyalar

Ãœretim Ã§Ä±ktÄ±larÄ± tek komutla yeniden Ã¼retilir (`hardware/pduv1` iÃ§inde):

```
"C:\Program Files\KiCad\10.0\bin\python.exe" scripts\fab_export.py
```

| Dosya | Ä°Ã§erik |
|---|---|
| `fab/pduv1_gerber_JLCPCB.zip` | 4 katman Gerber + Excellon delik dosyasÄ± |
| `fab/pduv1_BOM_JLCPCB.csv` | JLC dizgi BOM'u (LCSC C kodlu satÄ±rlar) |
| `fab/pduv1_BOM_full.csv` | TÃ¼m parÃ§alar (elle montaj dahil) |
| `fab/pduv1_CPL_JLCPCB.csv` | Dizgi yerleÅŸim dosyasÄ± (65 parÃ§a) |
| `fab/pduv1_sema.pdf`, `fab/pduv1_pcb_katmanlar.pdf` | Ä°nceleme Ã§Ä±ktÄ±larÄ± |

## 2. PCB sipariÅŸ parametreleri (JLCPCB)

| Parametre | DeÄŸer |
|---|---|
| Katman | 4 |
| Boyut | 80 Ã— 60 mm |
| KalÄ±nlÄ±k | 1,6 mm |
| YÄ±ÄŸÄ±n | JLC04161H-7628 (impedans kontrolÃ¼ gerekmez) |
| DÄ±ÅŸ bakÄ±r | 1 oz (gÃ¼Ã§ izleri 1 oz'a gÃ¶re boyutlandÄ±, bkz. `hesaplar.md` Â§7) |
| YÃ¼zey | ENIG Ã¶nerilir (HTSSOP-20 alt pedi ve ince adÄ±mlÄ± pedler iÃ§in dÃ¼zlÃ¼k) |
| Lehim maskesi | YeÅŸil |
| Via | KapatÄ±lmÄ±ÅŸ (tented); termal via'lar pedin altÄ±nda |

Katman gÃ¶revleri: F.Cu gÃ¼Ã§ bakÄ±rÄ± + parÃ§a pedleri, In1 kesintisiz GND, In2 ve B.Cu sinyal + GND dolgusu.

## 3. Montaj

JLC dizgisine girmeyenler (elle lehim):

| Ref | ParÃ§a | Neden |
|---|---|---|
| U1, U3 | TPS26631PWPR (HTSSOP-20, alt ped) | JLC stoÄŸunda yok; sÄ±cak hava + flux, alt ped iÃ§in stencil ile pasta |
| J1, J2 | Phoenix MKDS 5,08 mm vida klemens | THT |
| J3 | 1Ã—10 pin header | THT, Nucleo baÄŸlantÄ±sÄ± |
| J4 | KonnektÃ¶r | THT |
| TP1â€“TP8 | Test noktalarÄ± | THT |

Montaj sÄ±rasÄ±: Ã¶nce U1/U3 (en zor, alt ped), sonra kalan SMD, en son THT. U1/U3 alt pedinin GND'ye lehimlendiÄŸini ilk enerjiden Ã¶nce ohmmetreyle doÄŸrula (alt pedâ€“GND < 1 Î©).

## 4. SipariÅŸ Ã¶ncesi kontrol listesi

- [ ] Kalan 49 baÄŸlantÄ± rotalandÄ±, DRC: 0 hata, 0 rotasÄ±z
- [ ] `scripts/fab_export.py` yeniden Ã§alÄ±ÅŸtÄ±rÄ±ldÄ±
- [ ] Gerber gÃ¶rÃ¼ntÃ¼leyicide 4 katman ve delikler kontrol edildi
- [ ] BOM'daki LCSC kodlarÄ±nÄ±n stok durumu sipariÅŸ gÃ¼nÃ¼ kontrol edildi
- [ ] U1/U3 ayrÄ±ca sipariÅŸ edildi (Mouser/DigiKey/TI)

## 5. Bilinen sÄ±nÄ±rlamalar

- `route_power.py` tÃ¼m izleri silip yeniden kurar; sinyal rotasÄ± yapÄ±ldÄ±ktan sonra yalnÄ±zca `--force` ile Ã§alÄ±ÅŸÄ±r.
- 6 serigrafi Ã¶rtÃ¼ÅŸme uyarÄ±sÄ± iÅŸlevsel deÄŸil; rotadan sonra `silk.py` ile dÃ¼zeltilecek.

