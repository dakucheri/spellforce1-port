import re, sys
from pathlib import Path

import xml.etree.ElementTree as ET

REPO = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")

creos_path = next(REPO.rglob("*Creos.xml"))
units_path = next(REPO.rglob("*Units.xml"))
xp_path = next(REPO.rglob("*XPTable.xml"))

# 1. Полный ATTLIST Creo из DTD — без обрезки
dtd = next(REPO.rglob("SFCFF.dtd")).read_text(errors="replace")
m = re.search(r'<!ATTLIST\s+Creo\s+(.*?)>', dtd, re.S)
print("=== Полный ATTLIST Creo ===")
print(m.group(1).strip() if m else "не найден")

# 2. Полный набор атрибутов Creo в XML + примеры записей
creos = ET.parse(creos_path).findall(".//Creo")
print(f"\n=== Creo: {len(creos)} записей ===")
all_keys = set()
for c in creos:
    all_keys.update(c.attrib)
print("Все встречающиеся атрибуты:", ", ".join(sorted(all_keys)))
for c in creos[:3]:
    print(" ", c.attrib)

# 3. Джойн: Creo.Level -> XP.HealthFactor, поиск поля жизни
xp = {int(r.get("Level")): int(r.get("HealthFactor")) for r in ET.parse(xp_path).findall(".//XP")}
units = ET.parse(units_path).findall(".//Unit")
creo_by_id = {int(c.get("CreoID")): c for c in creos}
print(f"\n=== Units: {len(units)} записей ===")
HP_FIELDS = ["Life", "LifePoints", "Hitpoints", "Health", "LifeFactor", "HealthBonus"]
found = [k for k in all_keys if k.lower() in {h.lower() for h in HP_FIELDS}]
print("Кандидаты на поле жизни в Creo:", found or "ни одного")

if found:
    hp_field = found[0]
    rows = []
    for u in units:
        cid = u.get("CreoID")
        if not cid or int(cid) not in creo_by_id:
            continue
        c = creo_by_id[int(cid)]
        lvl = int(c.get("Level", 0))
        try:
            rows.append((
                int(u.get("UnitID")),
                lvl,
                xp.get(lvl, None),
                int(c.get("Stamina", 0) or 0),
                int(c.get("Strength", 0) or 0),
                int(c.get(hp_field)),
            ))
        except (TypeError, ValueError):
            pass
    print(f"\nСовпадающих юнитов: {len(rows)}; первые 10:")
    print("UnitID Level HealthFactor Stamina Strength HP")
    for r in rows[:10]:
        print("  ", r)
    # Простая проверка: HP / (HealthFactor/100) — что остаётся?
    print("\nHP / (HealthFactor/100) для первых 10 (остаётся 'база от статов'):")
    for uid, lvl, hf, sta, _str, hp in rows[:10]:
        if hf:
            print(f"  Unit {uid}: HP={hp}, HF={hf}, остаток={hp / (hf / 100):.1f}")
else:
    print("\nПоля жизни в Creo нет — значит, HP считается чисто из статов и HealthFactor.")
    print("Примеры (Level, Stamina, HealthFactor):")
    shown = 0
    for c in creos:
        lvl = int(c.get("Level", 0) or 0)
        if lvl in xp and shown < 10:
            print(f"  Creo {c.get('CreoID')}: L={lvl}, Sta={c.get('Stamina')}, HF={xp[lvl]}")
            shown += 1
