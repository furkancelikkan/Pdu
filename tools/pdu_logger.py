#!/usr/bin/env python3
"""PDU v1 telemetri kaydedici.

NUCLEO'nun sanal COM portundan "T,..." satirlarini okur, CSV'ye yazar, istenirse
komut gonderir. Test kampanyasinda her olcumun ham verisi bu dosyalardir.

Kullanim:
    pip install pyserial
    python tools/pdu_logger.py COM5 -o olcum/t10_i2t_3A.csv --cmd "ON CH1"
    python tools/pdu_logger.py /dev/ttyACM0 --sure 60
"""
import argparse
import csv
import sys
import time

try:
    import serial  # pyserial
except ImportError:  # pragma: no cover
    sys.exit("pyserial gerekli: pip install pyserial")

ALANLAR = ["t_ms", "in_mA", "ch1_mA", "in_st", "ch1_st", "in_i2t_pct",
           "ch1_i2t_pct", "in_flt", "ch1_flt", "in_trips", "ch1_trips",
           "vbus_mV", "bus"]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port")
    ap.add_argument("-o", "--cikti", default=time.strftime("pdu_%Y%m%d_%H%M%S.csv"))
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--cmd", action="append", default=[], help="baslangicta gonderilecek komut (tekrarlanabilir)")
    ap.add_argument("--sure", type=float, default=0.0, help="saniye; 0 = Ctrl+C'ye kadar")
    a = ap.parse_args()

    with serial.Serial(a.port, a.baud, timeout=0.2) as s, open(a.cikti, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["pc_time_s"] + ALANLAR)
        for c in a.cmd:
            s.write((c + "\r\n").encode())
            time.sleep(0.05)
        t0 = time.time()
        n = 0
        try:
            while a.sure <= 0 or time.time() - t0 < a.sure:
                line = s.readline().decode(errors="replace").strip()
                if not line:
                    continue
                if line.startswith("T,"):
                    parts = line.split(",")[1:]
                    if len(parts) == len(ALANLAR):
                        w.writerow([f"{time.time() - t0:.3f}"] + parts)
                        n += 1
                else:
                    print(line)  # OK/ERR/S, satirlari ekrana
        except KeyboardInterrupt:
            pass
    print(f"{n} satir -> {a.cikti}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
