import re
import pathlib

p = pathlib.Path("game_data/GameData.cff.data/[i017, t2024] Units.xml")
data = p.read_bytes()

i = data.find(b"Skelett")
print("hex around 'Skelett':")
print(data[max(0, i - 2): i + 40].hex(" "))

text = data.decode("utf-8", errors="replace")

m = None
for m in re.finditer(r'Description="([^"]+)"', text):
    if any(ord(c) > 127 for c in m.group(1)):
        break
if not m:
    print("no non-ASCII Description found")
    raise SystemExit

s = m.group(1)
print("first non-ASCII Description:", repr(s))

try:
    print("chain cp1251->latin-1:", repr(s.encode("cp1251").decode("latin-1")))
except Exception as e:
    print("chain cp1251->latin-1 failed:", type(e).__name__, e)

try:
    print("chain gbk->cp1252:", repr(s.encode("gbk").decode("cp1252")))
except Exception as e:
    print("chain gbk->cp1252 failed:", type(e).__name__, e)