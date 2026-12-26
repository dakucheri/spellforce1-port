import re, glob

path = glob.glob("*XPTable.xml")[0]
d = open(path, encoding="utf-8").read()

levels = re.findall(r'HealthFactor="(\d+)"', d)
print("Первые 15 HealthFactor:", levels[:15])

armor = re.findall(r'ArmorFactor="(\d+)"', d)
print("Первые 10 ArmorFactor:", armor[:10])

# Проверка гипотезы: Frostgolem, CreoID=304, Level=20, Stamina=50
# Если 20-й элемент levels (индекс 19) существует:
if len(levels) >= 20:
    hf = int(levels[19])
    print(f"HealthFactor(уровень 20) = {hf}  ->  HP гомма = {50 * hf // 100}")
