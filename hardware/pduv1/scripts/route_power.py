"""PDU v1 guc bakiri: guc zonlari (F.Cu), GND saplamalari, GND fan-out vialari.
Kullanim: python route_power.py pduv1.kicad_pcb
Idempotent: onceki tum track/via/zone'lari siler, bastan kurar.
Koordinatlar mm, kart orijini (100,100), 80x60.
"""
import pcbnew, sys, math

PCB = sys.argv[1]
b = pcbnew.LoadBoard(PCB)
MM = pcbnew.FromMM
V = lambda x, y: pcbnew.VECTOR2I(MM(x), MM(y))
net = lambda n: b.FindNet(n)

# ---- temizle ----
# Koruma: sinyal rotasi yapildiktan sonra (In2/B.Cu'da iz varsa) bu betik rotayi da siler.
if "--force" not in sys.argv and any(
        t.GetLayer() in (pcbnew.In2_Cu, pcbnew.B_Cu) and t.Type() == pcbnew.PCB_TRACE_T
        for t in b.GetTracks()):
    sys.exit("Kartta sinyal rotasi var; bu betik tum izleri siler. Bilerek calistirmak icin --force.")
for t in list(b.GetTracks()):
    b.Delete(t)
for z in list(b.Zones()):
    b.Delete(z)

def track(pts, w, netname, layer=pcbnew.F_Cu):
    for (x1, y1), (x2, y2) in zip(pts[:-1], pts[1:]):
        t = pcbnew.PCB_TRACK(b)
        t.SetStart(V(x1, y1)); t.SetEnd(V(x2, y2)); t.SetWidth(MM(w))
        t.SetLayer(layer); t.SetNet(net(netname)); b.Add(t)

def via(x, y, netname, d=0.6, drill=0.3):
    v = pcbnew.PCB_VIA(b)
    v.SetPosition(V(x, y))
    try:
        v.SetWidth(MM(d))
    except TypeError:
        v.SetWidth(pcbnew.F_Cu, MM(d))
    v.SetDrill(MM(drill)); v.SetViaType(pcbnew.VIATYPE_THROUGH)
    v.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu); v.SetNet(net(netname)); b.Add(v)
    return v

def zone(poly, netname, layer=pcbnew.F_Cu, prio=10, name=""):
    z = pcbnew.ZONE(b)
    z.SetLayer(layer); z.SetNet(net(netname))
    z.Outline().NewOutline()
    for x, y in poly:
        z.AppendCorner(V(x, y), -1)
    z.SetAssignedPriority(prio)
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THT_THERMAL)
    z.SetMinThickness(MM(0.25))
    z.SetThermalReliefGap(MM(0.3)); z.SetThermalReliefSpokeWidth(MM(0.5))
    try:
        z.SetLocalClearance(MM(0.25))
    except Exception:
        pass
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    if name:
        z.SetZoneName(name)
    b.Add(z)
    return z

# ---- guc zonlari (F.Cu) ----
POWER = {
    "/Giris/+28V_RAW": [(103.4, 145.2), (113.0, 145.2), (113.0, 147.6), (117.6, 147.6), (117.6, 140.6),
                         (122.6, 140.6), (122.6, 142.55), (124.95, 142.55), (124.95, 144.65), (119.7, 144.65),
                         (119.7, 151.4), (122.6, 151.4), (122.6, 153.5), (103.4, 153.5)],
    "+28V_PROT": [(129.4, 105.0), (139.95, 105.0), (139.95, 108.6), (132.4, 108.6), (132.4, 142.5),
                  (134.3, 142.5), (134.3, 144.0), (138.4, 144.0), (138.4, 148.0), (134.6, 148.0),
                  (134.6, 144.6), (129.0, 144.6), (129.0, 142.5), (129.4, 142.5)],
    "+28V_FILT": [(140.6, 139.6), (146.6, 139.6), (146.6, 135.0), (148.8, 135.0), (148.8, 141.9),
                  (143.9, 141.9), (143.9, 145.85), (149.4, 145.85), (149.4, 147.2), (140.6, 147.2)],
    "/Buck/SW": [(151.3, 142.3), (158.3, 142.3), (158.3, 137.9), (162.5, 137.9), (162.5, 145.6),
                 (161.2, 145.6), (161.2, 154.2), (157.6, 154.2), (157.6, 145.6), (152.6, 145.6),
                 (152.6, 143.6), (151.3, 143.6)],
    "+5V": [(168.8, 154.2), (175.3, 154.2), (175.3, 141.5), (171.0, 141.5), (171.0, 130.7),
            (177.0, 130.7), (177.0, 125.0), (168.8, 125.0)],
    "+28V_CH1": [(144.0, 105.2), (147.7, 105.2), (147.7, 106.85), (158.6, 106.85), (158.6, 103.9),
                 (161.4, 103.9), (161.4, 106.85), (177.0, 106.85), (177.0, 113.4), (164.6, 113.4),
                 (164.6, 108.7), (144.0, 108.7)],
}
HOTGND = [(150.3, 134.9), (156.3, 134.9), (156.3, 141.9), (150.3, 141.9)]
for n, p in POWER.items():
    zone(p, n, prio=10, name="PWR_" + n.split("/")[-1])
zone(HOTGND, "GND", prio=10, name="GND_HOTLOOP")

# ---- sabit guc izleri ----
# TVS donusu: D1 anot (GND) -> J1 GND pini, kisa ve genis
track([(115.5, 142.6), (110.5, 142.6), (106.5, 141.92)], 2.0, "GND")
# IN_SYS (pin 6) -> giris zonu
track([(124.14, 146.33), (122.9, 146.33), (122.9, 144.4)], 0.25, "/Giris/+28V_RAW")
track([(139.14, 110.33), (137.9, 110.33), (137.9, 108.3)], 0.25, "+28V_PROT")
# 5V cikis kondansatorlerinin GND'lerini birlestir
track([(177.47, 143.2), (177.47, 150.0)], 1.0, "GND")

# ---- IC GND pinleri -> EP saplamalari ----
for ref, pins in (("U1", ("7", "9", "16")), ("U3", ("7", "8", "9")), ("U2", ("7",))):
    fp = b.FindFootprintByReference(ref)
    ep = [p for p in fp.Pads() if p.GetNumber() in ("21", "9") and p.GetSize().x > MM(2.0) and p.GetSize().y > MM(2.0)]
    epb = ep[0].GetBoundingBox()
    ex1 = pcbnew.ToMM(epb.GetLeft()) + 0.3; ex2 = pcbnew.ToMM(epb.GetRight()) - 0.3
    ecx = (ex1 + ex2) / 2
    for p in fp.Pads():
        if p.GetNumber() in pins and p.GetNetname() == "GND" and p.GetSize().x < MM(2.5):
            px_ = pcbnew.ToMM(p.GetPosition().x); py_ = pcbnew.ToMM(p.GetPosition().y)
            if ex1 <= px_ <= ex2:
                continue
            xt = ex2 if px_ > ecx else ex1
            track([(px_, py_), (xt, py_)], 0.3, "GND")

# ---- sicak dongu GND dikis vialari ----
for x in (152.4, 153.6, 154.8):
    for y in (135.8, 137.2):
        via(x, y, "GND")

# ---- GND fan-out: her SMD GND pedine via + kisa saplama ----
obst = []
for fp in b.GetFootprints():
    for p in fp.Pads():
        bb = p.GetBoundingBox()
        obst.append((pcbnew.ToMM(bb.GetLeft()), pcbnew.ToMM(bb.GetTop()), pcbnew.ToMM(bb.GetRight()),
                     pcbnew.ToMM(bb.GetBottom()), p.GetNetname(), id(p), fp.GetReference()))
zone_boxes = list(POWER.values())

def in_poly(x, y, poly):
    c = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]; xj, yj = poly[j]
        if ((yi > y) != (yj > y)) and (x < (xj - xi) * (y - yi) / (yj - yi + 1e-12) + xi):
            c = not c
        j = i
    return c

def dist_box(x, y, bx):
    dx = max(bx[0] - x, 0, x - bx[2]); dy = max(bx[1] - y, 0, y - bx[3])
    return math.hypot(dx, dy)

vias = []
def ok_point(x, y, r, own):
    if not (100.8 + r < x < 179.2 - r and 100.8 + r < y < 159.2 - r):
        return False
    for o in obst:
        if o[5] == own:
            continue
        need = 0.25 if o[4] != "GND" else 0.15
        if dist_box(x, y, o) < r + need:
            return False
    for poly in zone_boxes:
        if in_poly(x, y, poly):
            return False
        for (ax, ay), (bx_, by) in zip(poly, poly[1:] + poly[:1]):
            vx, vy = bx_ - ax, by - ay
            L = vx * vx + vy * vy
            t = 0 if L == 0 else max(0, min(1, ((x - ax) * vx + (y - ay) * vy) / L))
            if math.hypot(x - ax - t * vx, y - ay - t * vy) < r + 0.3:
                return False
    for (vx_, vy_) in vias:
        if math.hypot(x - vx_, y - vy_) < 0.6 + 0.2:
            return False
    return True

SKIP = {"U1", "U2", "U3", "C5", "C6", "D2", "J1", "J2", "J4", "H1", "H2", "H3", "H4", "TP7", "TP8"}
made = []
for fp in b.GetFootprints():
    ref = fp.GetReference()
    if ref in SKIP:
        continue
    fc = fp.GetPosition()
    for p in fp.Pads():
        if p.GetNetname() != "GND" or p.GetAttribute() != pcbnew.PAD_ATTRIB_SMD:
            continue
        pc = p.GetPosition(); px, py = pcbnew.ToMM(pc.x), pcbnew.ToMM(pc.y)
        bb = p.GetBoundingBox()
        hw = pcbnew.ToMM(bb.GetWidth()) / 2; hh = pcbnew.ToMM(bb.GetHeight()) / 2
        ox, oy = px - pcbnew.ToMM(fc.x), py - pcbnew.ToMM(fc.y)
        dirs = [(1, 0), (-1, 0), (0, 1), (0, -1), (0.707, 0.707), (-0.707, 0.707), (0.707, -0.707), (-0.707, -0.707)]
        dirs.sort(key=lambda d: -(d[0] * ox + d[1] * oy))
        done = False
        for k in range(0, 8):
            for dx, dy in dirs:
                ext = abs(dx) * hw + abs(dy) * hh
                dd = ext + 0.55 + 0.2 * k
                x, y = px + dx * dd, py + dy * dd
                if not ok_point(x, y, 0.3, id(p)):
                    continue
                good = True
                for s in range(1, 10):
                    f = s / 10.0
                    sx, sy = px + dx * dd * f, py + dy * dd * f
                    if dist_box(sx, sy, (px - hw, py - hh, px + hw, py + hh)) == 0:
                        continue
                    for o in obst:
                        if o[5] == id(p) or o[4] == "GND":
                            continue
                        if dist_box(sx, sy, o) < 0.2 + 0.2:
                            good = False; break
                    if not good:
                        break
                if not good:
                    continue
                via(x, y, "GND"); vias.append((x, y))
                track([(px, py), (x, y)], 0.4, "GND")
                made.append("%s.%s" % (ref, p.GetNumber())); done = True
                break
            if done:
                break
        if not done:
            made.append("%s.%s:YOK" % (ref, p.GetNumber()))

print("GND fan-out:", " ".join(made))
f = pcbnew.ZONE_FILLER(b)
f.Fill(b.Zones())
b.Save(PCB)
print("ok")
