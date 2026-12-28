"""PDU v1 yerlesim betigi: 4 katman, 80x60 mm kart, guc akisi soldan saga.
Kullanim: python place.py pduv1.kicad_pcb
"""
import pcbnew, sys

PCB = sys.argv[1]
b = pcbnew.LoadBoard(PCB)
MM = pcbnew.FromMM
X0, Y0, W, H = 100.0, 100.0, 80.0, 60.0

# --- 4 katman ---
b.SetCopperLayerCount(4)
ds = b.GetDesignSettings()
ds.SetCopperLayerCount(4)
ds.SetBoardThickness(MM(1.6))

# --- kart cercevesi (Edge.Cuts), 2 mm kose yuvarlatma ---
HAS_OUTLINE = any(d.GetLayer() == pcbnew.Edge_Cuts for d in b.GetDrawings())
r = 2.0
def seg(x1, y1, x2, y2):
    s = pcbnew.PCB_SHAPE(b); s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(pcbnew.VECTOR2I(MM(x1), MM(y1))); s.SetEnd(pcbnew.VECTOR2I(MM(x2), MM(y2)))
    s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(MM(0.1)); b.Add(s)
def arc(cx, cy, sx, sy, ang):
    a = pcbnew.PCB_SHAPE(b); a.SetShape(pcbnew.SHAPE_T_ARC)
    a.SetCenter(pcbnew.VECTOR2I(MM(cx), MM(cy))); a.SetStart(pcbnew.VECTOR2I(MM(sx), MM(sy)))
    a.SetArcAngleAndEnd(pcbnew.EDA_ANGLE(ang, pcbnew.DEGREES_T), True)
    a.SetLayer(pcbnew.Edge_Cuts); a.SetWidth(MM(0.1)); b.Add(a)
x1, y1, x2, y2 = X0, Y0, X0 + W, Y0 + H
if not HAS_OUTLINE:
  seg(x1 + r, y1, x2 - r, y1); seg(x2, y1 + r, x2, y2 - r); seg(x2 - r, y2, x1 + r, y2); seg(x1, y2 - r, x1, y1 + r)
  arc(x2 - r, y1 + r, x2 - r, y1, 90); arc(x2 - r, y2 - r, x2, y2 - r, 90)
  arc(x1 + r, y2 - r, x1 + r, y2, 90); arc(x1 + r, y1 + r, x1, y1 + r, 90)

# --- yerlesim: ref -> (x, y, rot) ---
P = {}  # PLACEHOLDER
exec(open(__file__.replace('place.py','placement_table.py'), encoding='utf-8').read())
missing = []
for fp in b.GetFootprints():
    ref = fp.GetReference()
    if ref not in P:
        missing.append(ref); continue
    x, y, rot = P[ref]
    if fp.IsFlipped():
        fp.Flip(fp.GetPosition(), False)
    fp.SetOrientationDegrees(rot)
    fp.SetPosition(pcbnew.VECTOR2I(MM(x), MM(y)))
print("yerlestirilmedi:", missing)
b.Save(PCB)
print("ok")

