# PDU v1 firmware (NUCLEO-F401RE)

The board is safe without the Nucleo: the eFuses' hardware current limit, OVP / UVLO and reverse-polarity protection do not depend on the microcontroller. The firmware adds **SSPC behaviour** on top: current measurement, I²t overload protection, retry and lockout logic, and UART telemetry.

## Protection layers

| Layer | Where | Response | Catches |
|---|---|---|---|
| 1. Current limit + fault timer | TPS26631 (U1, U3), hardware | Limits within µs, latches after ~25 ms | Short circuit, hard overcurrent |
| 2. I²t with thermal memory | `core/pdu_core.c` | Current dependent, e.g. CH1 3 A → 1.0 s, 2.5 A → 2.2 s | Sustained overload below the hardware limit |
| 3. Retry / back-off / lockout | `core/pdu_core.c` | 1 s → 2 s → 4 s, LOCKOUT on the 4th trip | Repeated faults, damaged cable or load |

I²t model: `acc += (I² − I_r²)·dt`, trip when `acc ≥ K`. While `I < I_r`, `acc` decreases (cooling). Trip time is `t = K / (I² − I_r²)`. Defaults:

| Channel | IMON gain | I_r | K | Hardware ILIM |
|---|---|---|---|---|
| IN (U1) | 0.3822 V/A (R4 = 13.7 kΩ) | 4.0 A | 9 A²s | ≈ 5.0 A |
| CH1 (U3) | 0.8398 V/A (R11 = 30.1 kΩ) | 2.0 A | 5 A²s | ≈ 3.0 A |

## State machine

```
        ON command               FLT (after blanking) / I²t ≥ K
 OFF ───────────────▶ ON ───────────────────────────────▶ TRIP_HW / TRIP_I2T
  ▲                   ▲  ◀──── after 1·2ⁿ s delay ─────────────┘   │
  │ OFF / RST         │                                            │ retries exhausted
  └──────────── RST ◀─┴──────────────────────────────── LOCKOUT ◀──┘
```

- At power-up: input (IN) on, CH1 off.
- 10 s of fault-free operation in ON resets the retry counter.
- Going from TRIP to ON toggles SHDN low → high, which clears the eFuse latch.
- FLT is ignored for 50 ms after switch-on (inrush and dV/dt ramp).

## UART protocol (115200 8N1, ST-LINK virtual COM port)

| Command | Description |
|---|---|
| `ON CH1` / `OFF CH1` / `RST CH1` | Channel control (`IN` also valid). Only `RST` leaves LOCKOUT. |
| `STAT` | One status line per channel (`S,...`) |
| `TLM 100` | Telemetry period in ms (0 = off, 10–60000) |
| `SET CH1 IR 1.5` | Parameter: `IR` (A), `K` (A²s, 0 disables I²t), `RETRY`, `BASE` (ms) |
| `BUS` / `BUS RST` | Bus voltage: class, present / min / max, LOW / HIGH event counters (`RST` clears) |
| `CAL 28.3` | Enter the bus voltage measured with a multimeter; the divider ratio is corrected (±10 % limit) |
| `HELP` | Help |

Telemetry line:
```
T,t_ms,in_mA,ch1_mA,in_st,ch1_st,in_i2t_pct,ch1_i2t_pct,in_flt,ch1_flt,in_trips,ch1_trips,vbus_mV,bus
T,12500,1502,1249,ON,ON,0,0,0,0,0,0,28012,NORMAL
```
The `bus` classes follow the MIL-STD-704F 28 V normal steady-state limits: `LOW` < 22 V, `HIGH` > 29 V, 0.3 V hysteresis. The class is reported only; protection is in hardware (U1 UVLO 11.05 V / OVP 55.5 V, U3 UVLO 11.07 V / OVP 34.3 V). Min / max values are captured after a 2 ms filter and serve as the board's own record during 704 dip and interruption tests. Use `tools/pdu_logger.py` to record.

## Wiring (J3 → NUCLEO-F401RE)

Pin mapping from UM1724 Table 16.

| J3 | Signal | Nucleo | STM32 |
|---|---|---|---|
| 1 | +3V3 | CN6-4 | — |
| 2 | MCU_IN_EN | D2 | PA10 |
| 3 | IN_FLT | D3 | PB3 |
| 4 | MCU_IN_IMON | A0 | PA0 / ADC1_IN0 |
| 5 | MCU_CH1_EN | D4 | PB5 |
| 6 | CH1_FLT | D5 | PB4 |
| 7 | MCU_CH1_IMON | A1 | PA1 / ADC1_IN1 |
| 8 | MCU_VBUS | A2 | PA4 / ADC1_IN4 (bus ÷ 21, 69.3 V full scale) |
| 9 | GND | CN6-6 | — |
| 10 | GND | CN6-7 | — |

## Build

```bash
make -C firmware/test                        # unit tests on the PC (ASan + UBSan)
firmware/stm32/fetch_deps.sh                 # ST HAL v1.8.6 + CMSIS (pinned)
make -C firmware/stm32                       # build/pdu_fw.{elf,bin,hex}
make -C firmware/stm32 flash                 # flash with st-flash
```
To use CubeIDE instead, add `core/` and `stm32/src/pdu_board.c` to a CubeMX project and copy the loop from `main()`.

## Verification status

- [x] 74 unit tests pass: scaling, I²t trip time (±2 %), thermal memory, retry / back-off / lockout, FLT blanking, command parser, tick overflow, bus classes and hysteresis, `BUS` / `CAL`, telemetry fields.
- [x] Builds with `arm-none-eabi-gcc 13.2`: 35 KB flash, 3.7 KB RAM.
- [ ] Not verified on real hardware. IMON gain has ±6 % tolerance and will be calibrated at bring-up (see `docs/test_plani.md` T9). VBUS will be calibrated with `CAL` in T14.
