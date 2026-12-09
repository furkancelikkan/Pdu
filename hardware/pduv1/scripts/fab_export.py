"""PDU v1 uretim ciktilari: JLCPCB formatinda BOM + CPL, Gerber + delik + zip.
Kullanim (hardware/pduv1 icinden):
    python scripts/fab_export.py          # hepsi
    python scripts/fab_export.py bom      # yalnizca BOM + CPL
Cikti: fab/
"""
import csv, io, os, shutil, subprocess, sys, zipfile

CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
if not os.path.exists(CLI):
    CLI = "kicad-cli"
SCH, PCB, OUT = "pduv1.kicad_sch", "pduv1.kicad_pcb", "fab"
os.makedirs(OUT, exist_ok=True)


def run(*args):
    r = subprocess.run([CLI, *args], capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("kicad-cli hata: %s\n%s%s" % (" ".join(args), r.stdout, r.stderr))
    return r.stdout


def bom():
    tmp = os.path.join(OUT, "_bom_raw.csv")
    run("sch", "export", "bom", SCH, "-o", tmp,
        "--fields", "Value,Reference,Footprint,LCSC,MPN,Manufacturer,${QUANTITY},${DNP}",
        "--labels", "Value,Refs,Footprint,LCSC,MPN,Manufacturer,Qty,DNP",
        "--group-by", "Value,Footprint,LCSC", "--ref-range-delimiter", "")
    rows = list(csv.DictReader(open(tmp, encoding="utf-8")))
    os.remove(tmp)
    jlc, full, hand = [], [], []
    for r in rows:
        fp = r["Footprint"].split(":")[-1]
        if fp.startswith("MountingHole") or r["DNP"].strip():
            continue
        full.append([r["Refs"], r["Qty"], r["Value"], r["MPN"], r["Manufacturer"], r["LCSC"], fp])
        if r["LCSC"].strip():
            jlc.append([r["Value"], r["Refs"], fp, r["LCSC"]])
        else:
            hand.append(r["Refs"])
    with open(os.path.join(OUT, "pduv1_BOM_JLCPCB.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f); w.writerow(["Comment", "Designator", "Footprint", "LCSC Part #"]); w.writerows(jlc)
    with open(os.path.join(OUT, "pduv1_BOM_full.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f); w.writerow(["Refs", "Qty", "Value", "MPN", "Manufacturer", "LCSC", "Footprint"]); w.writerows(full)
    print("BOM: %d satir JLC, LCSC kodu olmayan (elle): %s" % (len(jlc), " ".join(hand) or "-"))

    tmp = os.path.join(OUT, "_pos.csv")
    run("pcb", "export", "pos", PCB, "-o", tmp, "--format", "csv", "--units", "mm", "--side", "both",
        "--exclude-dnp")
    pos = list(csv.DictReader(open(tmp, encoding="utf-8")))
    os.remove(tmp)
    with open(os.path.join(OUT, "pduv1_CPL_JLCPCB.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f); w.writerow(["Designator", "Mid X", "Mid Y", "Layer", "Rotation"])
        for p in pos:
            if p["Ref"].startswith("H"):
                continue
            w.writerow([p["Ref"], p["PosX"] + "mm", p["PosY"] + "mm",
                        "Top" if p["Side"].lower().startswith("top") else "Bottom", p["Rot"]])
    print("CPL: %d parca" % len(pos))


def gerbers():
    g = os.path.join(OUT, "gerber")
    shutil.rmtree(g, ignore_errors=True); os.makedirs(g)
    layers = "F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts"
    run("pcb", "export", "gerbers", PCB, "-o", g + os.sep, "--layers", layers, "--subtract-soldermask")
    run("pcb", "export", "drill", PCB, "-o", g + os.sep, "--format", "excellon", "--drill-origin", "absolute",
        "--excellon-units", "mm", "--generate-map", "--map-format", "gerberx2")
    z = os.path.join(OUT, "pduv1_gerber_JLCPCB.zip")
    with zipfile.ZipFile(z, "w", zipfile.ZIP_DEFLATED) as zf:
        for fn in sorted(os.listdir(g)):
            zf.write(os.path.join(g, fn), fn)
    print("Gerber: %d dosya -> %s" % (len(os.listdir(g)), z))
    run("pcb", "export", "pdf", PCB, "-o", os.path.join(OUT, "pduv1_pcb_katmanlar.pdf"),
        "--layers", "F.Cu,In1.Cu,In2.Cu,B.Cu,Edge.Cuts", "--mode-multipage")
    run("sch", "export", "pdf", SCH, "-o", os.path.join(OUT, "pduv1_sema.pdf"))
    print("PDF: sema + PCB katmanlari")


if __name__ == "__main__":
    bom()
    if len(sys.argv) < 2 or sys.argv[1] != "bom":
        gerbers()
