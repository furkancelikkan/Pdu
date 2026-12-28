import pcbnew, sys
b = pcbnew.LoadBoard(sys.argv[1])
for fp in sorted(b.GetFootprints(), key=lambda f: f.GetReference()):
    cy = fp.GetCourtyard(pcbnew.F_CrtYd)
    bb = cy.BBox() if cy.OutlineCount() else fp.GetBoundingBox(False)
    pos = fp.GetPosition()
    pads = " ".join("%s:%.2f,%.2f" % (p.GetNumber(), pcbnew.ToMM(p.GetPosition().x - pos.x), pcbnew.ToMM(p.GetPosition().y - pos.y)) for p in fp.Pads() if p.GetNumber())
    print("%-5s rot=%5.1f crt x[%.2f..%.2f] y[%.2f..%.2f] | %s" % (fp.GetReference(), fp.GetOrientationDegrees(),
          pcbnew.ToMM(bb.GetLeft()-pos.x), pcbnew.ToMM(bb.GetRight()-pos.x), pcbnew.ToMM(bb.GetTop()-pos.y), pcbnew.ToMM(bb.GetBottom()-pos.y),
          pads if len(fp.Pads()) <= 4 else ""))
