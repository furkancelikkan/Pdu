"""PDU v1 GND dolgulari: dort katmanda kart boyu GND zonu (oncelik 0, guc zonlarinin altinda).
Kullanim: python gnd_pours.py pduv1.kicad_pcb
Idempotent: yalnizca adi GND_POUR_ ile baslayan zonlari silip yeniden kurar, sonra tum zonlari doldurur.
In1 kesintisiz GND duzlemi (sinyal izi yok); F/In2/B bosluklari GND ile doldurulur, tek basina kalan
adalar silinir (ISLAND_REMOVAL_MODE_ALWAYS).
"""
import pcbnew, sys

PCB = sys.argv[1]
b = pcbnew.LoadBoard(PCB)
MM = pcbnew.FromMM
V = lambda x, y: pcbnew.VECTOR2I(MM(x), MM(y))

for z in list(b.Zones()):
    if z.GetZoneName().startswith("GND_POUR_"):
        b.Delete(z)

# Kart dis siniri: (100,100)-(180,160). Kenar boslugu kurallardaki copper-edge clearance ile kirpilir.
RECT = [(100.0, 100.0), (180.0, 100.0), (180.0, 160.0), (100.0, 160.0)]
gnd = b.FindNet("GND")
for layer, name in ((pcbnew.F_Cu, "F"), (pcbnew.In1_Cu, "In1"), (pcbnew.In2_Cu, "In2"), (pcbnew.B_Cu, "B")):
    z = pcbnew.ZONE(b)
    z.SetLayer(layer); z.SetNet(gnd)
    z.Outline().NewOutline()
    for x, y in RECT:
        z.AppendCorner(V(x, y), -1)
    z.SetAssignedPriority(0)
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THT_THERMAL)  # SMD dolu, THT termal
    z.SetMinThickness(MM(0.25))
    z.SetThermalReliefGap(MM(0.3)); z.SetThermalReliefSpokeWidth(MM(0.5))
    try:
        z.SetLocalClearance(MM(0.3))
    except Exception:
        pass
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    z.SetZoneName("GND_POUR_" + name)
    b.Add(z)

pcbnew.ZONE_FILLER(b).Fill(b.Zones())
b.Save(PCB)
print("ok:", sum(1 for z in b.Zones()), "zon")
