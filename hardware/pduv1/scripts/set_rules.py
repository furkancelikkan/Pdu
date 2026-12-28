"""Proje kurallari + netclass (JLCPCB 4 katman yeteneklerine gore, guvenli tarafta)."""
import json, sys
p = sys.argv[1]
j = json.load(open(p, encoding="utf-8"))
r = j["board"]["design_settings"]["rules"]
r.update({"min_clearance": 0.15, "min_track_width": 0.15, "min_through_hole_diameter": 0.2,
          "min_via_diameter": 0.45, "min_via_annular_width": 0.1, "min_copper_edge_clearance": 0.5,
          "min_hole_clearance": 0.25, "min_hole_to_hole": 0.25})
ns = j["net_settings"]
base = dict(ns["classes"][0])
base.update({"name": "Default", "track_width": 0.25, "clearance": 0.2, "via_diameter": 0.6, "via_drill": 0.3})
pwr = dict(base); pwr.update({"name": "PWR", "track_width": 0.5, "clearance": 0.2, "priority": 0})
sw = dict(base); sw.update({"name": "SW", "track_width": 0.5, "clearance": 0.2, "priority": 1})
ns["classes"] = [base, pwr, sw]
ns["netclass_patterns"] = [
    {"netclass": "PWR", "pattern": "*+28V*"},
    {"netclass": "PWR", "pattern": "+5V"},
    {"netclass": "SW", "pattern": "/Buck/SW"},
]
json.dump(j, open(p, "w", encoding="utf-8"), indent=2)
print("ok")
