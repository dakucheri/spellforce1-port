import csv, sys
from pathlib import Path

import xml.etree.ElementTree as ET

REPO = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")

creos_path = next(REPO.rglob("*Creos.xml"))
units_path = next(REPO.rglob("*Units.xml"))
xp_path = next(REPO.rglob("*XPTable.xml"))

xp = {int(r.get("Level")): (int(r.get("HealthFactor")), int(r.get("ManaFactor")))
      for r in ET.parse(xp_path).findall(".//XP")}

rows = []
missed = 0
for c in ET.parse(creos_path).findall(".//Creo"):
    lvl = int(c.get("Level", 0) or 0)
    if lvl not in xp:
        missed += 1
        continue
    hf, mf = xp[lvl]
    sta = int(c.get("Stamina", 0) or 0)
    wis = int(c.get("Wisdom", 0) or 0)
    hp = sta * hf // 100          # вики: округление вниз
    mana = wis * mf // 100
    rows.append({
        "CreoID": c.get("CreoID"), "Level": lvl, "Race": c.get("Race"),
        "Stamina": sta, "Wisdom": wis, "HealthFactor": hf, "ManaFactor": mf,
        "HP_calc": hp, "Mana_calc": mana, "Scaling": c.get("Scaling", ""),
        "RandomInit": c.get("RandomInit", ""),
    })

print(f"Creo всего: 2536, с уровнем вне таблицы: {missed}")
print("\n=== Санити-чек: повторяющиеся (Level, Stamina) должны давать одинаковый HP ===")
seen = {}
for r in rows:
    key = (r["Level"], r["Stamina"])
    seen.setdefault(key, set()).add(r["HP_calc"])
bad = {k: v for k, v in seen.items() if len(v) > 1}
print(f"пар (Level, Stamina): {len(seen)}, коллизий: {len(bad)} — должно быть 0")

print("\n=== Примеры по уровням ===")
by_lvl = {}
for r in rows:
    by_lvl.setdefault(r["Level"], r)
for lvl in sorted(by_lvl)[:12]:
    r = by_lvl[lvl]
    print(f"  L={r['Level']:>2}  Sta={r['Stamina']:>3}  HF={r['HealthFactor']:>5}  HP={r['HP_calc']:>5}  Mana={r['Mana_calc']:>4}")

out = REPO / "tools" / "creo_hp_table.csv"
with out.open("w", newline="", encoding="utf-8-sig") as f:
    w = csv.DictWriter(f, fieldnames=list(rows[0]))
    w.writeheader()
    w.writerows(rows)
print(f"\nПолная таблица: {out}")
