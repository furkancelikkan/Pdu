# PDU v1: 28 V Smart Power Distribution Unit

A power distribution board for a 28 V DC avionics bus (MIL-STD-704F). Two eFuses protect the input and one switched 28 V channel in hardware, a buck converter supplies 5 V / 3 A, and an STM32 adds solid-state power controller (SSPC) behaviour: I²t overload protection, retry and lockout, bus-voltage classification and UART telemetry.

```
28 V ─▶ J1 ─▶ D1 TVS (SMCJ45CA, bidirectional)
          ─▶ U1 eFuse TPS26631 (reverse polarity, UVLO 11.05 V, OVP 55.5 V, ILIM 5 A, IMON)
          ─┬▶ L1 + damped LC filter ─▶ U2 TPS54560B buck, 400 kHz ─▶ +5 V / 3 A (J4)
           └▶ U3 eFuse TPS26631 (UVLO 11.07 V, ILIM 3 A, IMON, FLT) ─▶ +28 V CH1 (J2)
J3 ─▶ NUCLEO-F401RE: EN / FLT / IMON / VBUS ─▶ I²t SSPC firmware, bus monitor, UART telemetry
```

- **Safe without the microcontroller.** Short circuit, overvoltage, reverse polarity and inrush are handled by the eFuses.
- **Firmware on top.** I²t overload trip with thermal memory, retry with exponential back-off and lockout, 704 NORMAL / LOW / HIGH bus classification with min/max capture, CSV telemetry.

![PDU v1, KiCad 3D render](docs/images/pdu_v1_3d_iso.png)

<sub>KiCad 3D render of the current layout (80 × 60 mm, 4 layers). The board has not been fabricated yet and signal routing is still in progress.</sub>

## Status

| Stage | State |
|---|---|
| Schematic | Done: 5 hierarchical sheets, ERC clean, MPN and LCSC code on every part |
| PCB | Placement, power copper and GND pours done; **signal routing in progress** |
| Firmware | Done: 74 unit tests (ASan, UBSan), ARM build in CI, 35 KB flash |
| Fabrication, bring-up, test campaign | Not started; test plan written (T1–T16) |

Nothing on this board has been measured yet. All values below are design values.

## Board

![PDU v1 top view](docs/images/pdu_v1_3d_top.png)

- **Input, lower left:** J1, D1 (TVS) and the U1 eFuse.
- **Filter, centre:** L1 and the C7 damping capacitor.
- **5 V buck, lower right:** U2, D2 and L2, with the output on J4.
- **28 V channel:** the U3 eFuse at the top, with the output on J2 at the right.
- **Microcontroller header:** J3 at the top left goes to the NUCLEO-F401RE.
- **Test points:** TP1 (raw input), TP2 (protected bus), TP4 (+5 V), TP5 (switch node), TP6 (CH1), and TP7/TP8 (GND).

## Key numbers

| Parameter | Value | Source |
|---|---|---|
| Input range | 11.05–55.5 V operating (UVLO / OVP, includes the 704 12 V start regime), −60 V reverse | TPS2663 datasheet §9.2.2.2, `docs/hesaplar.md` §1 |
| Bus measurement | 200 k / 10 k divider to ADC, 69.3 V full scale, `CAL` command for calibration | §5 |
| 5 V output | 5.00 V, 3 A, 400 kHz, ΔI_L ≈ 0.57 A at 28 V | §3 |
| CH1 | 28 V, ILIM 2.98 A, SSPC rating 2 A, trip in 1.0 s at 3 A | §4, `firmware/README.md` |
| Input filter | f₀ ≈ 24 kHz, ≈ 49 dB at 400 kHz, Middlebrook damping | §2 |
| PCB | 4 layers, 80 × 60 mm, 1.6 mm, unbroken GND on In1 | §7 |

## Repository layout

| Path | Contents |
|---|---|
| `hardware/pduv1/` | KiCad 10 project: hierarchical schematic (`01_giris` … `05_telemetri`), 4-layer PCB, placement and copper scripts, fabrication outputs in `fab/` |
| `firmware/` | Hardware-independent C99 core with unit tests (`core/`, `test/`) and the NUCLEO-F401RE HAL project (`stm32/`) |
| `tools/` | `pdu_logger.py`: records telemetry to CSV |
| `docs/` | Design calculations, bring-up and test plan, fabrication notes, MVP definition (in Turkish) |

## Build

```bash
make -C firmware/test          # unit tests on the PC
firmware/stm32/fetch_deps.sh   # ST HAL v1.8.6 + CMSIS, pinned
make -C firmware/stm32         # build/pdu_fw.{elf,bin,hex}
```

## Known limitations (v2 candidates)

- **Asynchronous buck:** about 1.7 W loss in D2 at 3 A. A synchronous buck is planned for v2.
- **No hold-up:** 5 V drops during a 50 ms power interruption (to be measured in T5).
- **Bus class is reported only:** firmware does not switch channels off on LOW / HIGH; protection is the U1 / U3 UVLO and OVP.
- **CH1 internal OVP is 34.3 V:** CH1 is deliberately cut during the 704 +50 V transient to protect the load; U1 and the 5 V rail keep running.
- **TVS margin:** the SMCJ45CA clamps at 72.7 V at full Ipp, above U1's 67 V absolute maximum. Not sufficient for DO-160 spike levels.
