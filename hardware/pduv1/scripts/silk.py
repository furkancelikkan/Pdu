"""Silkscreen duzeni: referanslari 0.8 mm yapar, courtyard disina (ust/alt/sol/sag) bos yere koyar.
Kullanim: python silk.py pduv1.kicad_pcb
"""
import pcbnew, sys
b = pcbnew.LoadBoard(sys.argv[1])
MM, T = pcbnew.FromMM, pcbnew.ToMM
X1, Y1, X2, Y2 = 100.6, 100.6, 179.4, 159.4

pads = []
for fp in b.GetFootprints():
    for p in fp.Pads():
        bb = p.GetBoundingBox()
        pads.append((T(bb.GetLeft()) - 0.2, T(bb.GetTop()) - 0.2, T(bb.GetRight()) + 0.2, T(bb.GetBottom()) + 0.2))
placed = []

def free(r):
    if r[0] < X1 or r[1] < Y1 or r[2] > X2 or r[3] > Y2:
        return False
    for q in pads + placed:
        if r[0] < q[2] and r[2] > q[0] and r[1] < q[3] and r[3] > q[1]:
            return False
    return True

bad = []
fps = sorted(b.GetFootprints(), key=lambda f: -T(f.GetBoundingBox(False).GetWidth()))
for fp in fps:
    ref = fp.Reference()
    v = fp.Value()
    v.SetVisible(False)  # deger F.Fab'da kalir, silk'te kalabalik yapmasin
    if fp.GetReference().startswith("H"):
        ref.SetVisible(False); continue
    ref.SetVisible(True)
    ref.SetTextSize(pcbnew.VECTOR2I(MM(0.8), MM(0.8))); ref.SetTextThickness(MM(0.12))
    ref.SetTextAngle(pcbnew.EDA_ANGLE(0, pcbnew.DEGREES_T))
    cy = fp.GetCourtyard(pcbnew.F_CrtYd)
    bb = cy.BBox() if cy.OutlineCount() else fp.GetBoundingBox(False)
    l, t, r_, btm = T(bb.GetLeft()), T(bb.GetTop()), T(bb.GetRight()), T(bb.GetBottom())
    cx, cyy = (l + r_) / 2, (t + btm) / 2
    w = 0.65 * len(fp.GetReference()) + 0.2; h = 1.0
    cands = [(cx, t - 0.6), (cx, btm + 0.6), (l - w / 2 - 0.1, cyy), (r_ + w / 2 + 0.1, cyy),
             (cx, t + 0.6), (cx, btm - 0.6)]
    ok = False
    for (x, y) in cands:
        rect = (x - w / 2, y - h / 2, x + w / 2, y + h / 2)
        if free(rect):
            ref.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y))); placed.append(rect); ok = True; break
    if not ok:
        x, y = cands[0]
        ref.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y))); bad.append(fp.GetReference())
print("yer bulunamayan:", bad)
b.Save(sys.argv[1])
print("ok")
