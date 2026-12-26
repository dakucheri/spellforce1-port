import re, sys
from pathlib import Path
from collections import Counter

import xml.etree.ElementTree as ET

REPO = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")

CANDIDATES = {
    "Units.xml": ["Units.xml"],
    "Creos.xml": ["Creos.xml", "Creatures.xml"],
    "sql_unit.lua": ["sql_unit.lua"],
    "sql_race.lua": ["sql_race.lua"],
    "DTD": ["SFCFF.dtd"],
}

def find(names):
    for pat in names:
        hits = [p for p in REPO.rglob(pat) if p.is_file()]
        if hits:
            return hits
    return []

def xml_summary(path):
    tree = ET.parse(path)
    root = tree.getroot()
    tags = Counter()
    attrs = Counter()
    for el in root.iter():
        tags[el.tag] += 1
        for a in el.attrib:
            attrs[f"{el.tag}@{a}"] += 1
    print(f"\n=== {path.relative_to(REPO)} ===")
    print(f"  root: <{root.tag}>, всего элементов: {sum(tags.values())}")
    print("  топ-15 тегов:", ", ".join(f"{t}({n})" for t, n in tags.most_common(15)))
    print("  топ-25 атрибутов:")
    for a, n in attrs.most_common(25):
        print(f"    {a}: {n}")

def lua_summary(path):
    text = path.read_text(errors="replace")
    # имена полей: key = ... или ["key"] = ...
    keys = re.findall(r'(?:^\s*|\[")([A-Za-z_]\w+)(?:"?\]\s*=\s*|=\s*)', text, re.M)
    counts = Counter(keys)
    print(f"\n=== {path.relative_to(REPO)} ===")
    print(f"  строк: {len(text.splitlines())}, уникальных ключей: {len(counts)}")
    for k, n in counts.most_common(30):
        print(f"    {k}: {n}")

def dtd_summary(path):
    text = path.read_text(errors="replace")
    print(f"\n=== {path.relative_to(REPO)} ===")
    attlists = re.findall(r'<!ATTLIST\s+(\w+)\s+(.*?)>', text, re.S)
    print(f"  ATTLIST-определений: {len(attlists)}")
    for name, body in attlists:
        fields = re.findall(r'(\w+)\s+(?:CDATA|ID|NMTOKEN|\(%[^)]+%\))', body)
        print(f"    {name}: {', '.join(fields[:20])}{' ...' if len(fields) > 20 else ''}")

for label, names in CANDIDATES.items():
    for p in find(names):
        try:
            if p.suffix == ".xml":
                xml_summary(p)
            elif p.suffix == ".lua":
                lua_summary(p)
            else:
                dtd_summary(p)
        except Exception as e:
            print(f"\n=== {p} ===\n  ошибка разбора: {e}")
