# hardware/

KiCad 10 project: `hardware/pduv1/pduv1.kicad_pro`.

| File | Contents |
|---|---|
| `01_giris.kicad_sch` | Input protection: TVS, U1 eFuse, UVLO / OVP divider, IMON |
| `02_filtre.kicad_sch` | Damped LC input filter for the buck |
| `03_buck.kicad_sch` | TPS54560B 28 V → 5 V / 3 A buck |
| `04_ch1.kicad_sch` | Switched 28 V channel, U3 eFuse |
| `05_telemetri.kicad_sch` | J3 MCU header, bus divider, test points |
| `pduv1.kicad_pcb` | 4-layer board, 80 × 60 mm |
| `lib/pdu_lib.kicad_sym` | Project symbol library |
| `scripts/` | Placement, power copper, design rules, silkscreen, GND pours, fabrication export (KiCad Python) |
| `fab/` | Gerber, drill, BOM, CPL and PDFs. **Do not order until routing and DRC are complete.** |
