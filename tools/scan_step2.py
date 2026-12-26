import re, sys
from pathlib import Path
from collections import Counter

import xml.etree.ElementTree as ET

REPO = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")

# 1. XML-файлы, содержащие теги Creo / XP / Unit (по содержимому, не по имени)
print("=== XML с тегами Creo/XP/Unit ===")
hits = []
for p in REPO.rglob("*.xml"):
    try:
        head = p.read_text(errors="replace")[:200000]
    except Exception:
        continue
    if re.search(r"<\s*(Creo|XP|Unit)\b", head):
        hits.append(p)
for p in hits:
    print("  ", p.relative_to(REPO))

# 2. Головы Lua-файлов — увидеть реальный формат
for name in ("sql_unit.lua", "sql_race.lua"):
    for p in REPO.rglob(name):
        print(f"\n=== {p.relative_to(REPO)} — первые 25 строк ===")
        for line in p.read_text(errors="replace").splitlines()[:25]:
            print("  ", line)

# 3. Таблица XP: уровень -> HealthFactor и остальные факторы
for p in REPO.rglob("*.xml"):
    try:
        tree = ET.parse(p)
    except Exception:
        continue
    xs = tree.findall(".//XP")
    if not xs:
        continue
    print(f"\n=== Таблица XP из {p.relative_to(REPO)}: строк {len(xs)} ===")
    for row in xs[:10] + (xs[-3:] if len(xs) > 13 else []):
        print("  ", row.attrib)
    break

# 4. Примеры Creo: сырые атрибуты первых записей
for p in REPO.rglob("*.xml"):
    try:
        tree = ET.parse(p)
    except Exception:
        continue
    cs = tree.findall(".//Creo")
    if not cs:
        continue
    print(f"\n=== Creo из {p.relative_to(REPO)}: записей {len(cs)} ===")
    for row in cs[:5]:
        print("  ", {k: row.get(k) for k in ("CreoID", "Level", "Race", "Stamina", "Strength") if k in row.attrib})
    break
