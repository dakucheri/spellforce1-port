# ТЗ: набор Python-утилит для игровых данных SpellForce 1

Репозиторий: D:\!Projects\spellforce1-port
Все скрипты кладутся в tools\, запускаются как:
python tools/<имя>.py "D:\!Projects\spellforce1-port" [аргументы]

## Известные факты о данных (проверено, опираться на это)

Файлы распакованы rda_extract.py в game_data\GameData.cff.data\:
- "[i003, t2005] Creos.xml" — 2536 записей <Creo>, поля:
  CreoID, Level, Race, Agility, Charisma, Dexterity, Intelligence,
  Stamina, Strength, Wisdom, RandomInit, Resist*, WalkSpeed,
  FightSpeed, CastSpeed, Scaling, ManaUsage, CastTime, Flags, Head, EquipMode
- "[i017, t2024] Units.xml" — 2617 записей <Unit>: UnitID, StringID,
  CreoID, XP, XPThreshold, CoinDropAverage, CoinDropRandom, Type,
  MeatAmount, ACBase, Flags
- "[i032, t2048] XPTable.xml" — 51 запись <XP>: Level 1..51,
  XP, BaseStatMax, AbilityMax, HealthFactor, ManaFactor,
  WeaponFactor, ArmorFactor (уровень 50 = предел, 51 — заглушка)
- Полная схема полей: tools\SFCFF.dtd (ATTLIST)
- Имена файлов содержат пробелы, скобки и запятые — rglob по "*Creos.xml" и т.п.

Формулы (сообщество, сверено с XPTable):
- Health = floor(Stamina * HealthFactor(Level) / 100)
- Mana   = floor(Wisdom * ManaFactor(Level) / 100)
- HealthFactor: L1=100 ... L28=1246, L30=1390, L50=3500

## Что нужно сделать (каждый скрипт отдельным файлом)

1. tools/gamedata.py — общий модуль: функции locate(repo, pattern),
   load_creos(), load_units(), load_xp_table(), load_dtd_attlist(tag).
   Все остальные скрипты импортируют его. Обработка: отсутствующий файл ->
   внятная ошибка с путём; некорректный XML -> предупреждение и пропуск.

2. tools/verify_hp.py — пересчёт HP и Mana для всех Creo по формулам.
   Вывод: число обработанных, число Creo с Level вне таблицы.
   Сохранение: tools\creo_hp_table.csv (utf-8-sig, разделитель ;).
   Колонки: CreoID, Level, Race, Stamina, Wisdom, HealthFactor,
   ManaFactor, HP_calc, Mana_calc, Scaling, RandomInit.
   Санити-чек: одинаковые (Level, Stamina) обязаны давать одинаковый HP.

3. tools/unit_stats.py — джойн Units -> Creo -> XP: таблица юнитов
   с колонками UnitID, StringID, CreoID, Level, Stamina, Wisdom,
   HP_calc, Mana_calc, ACBase, XP, XPThreshold.
   Важно: у некоторых StringID кириллица/латиница-1 (данные в кодировке
   игры, например "Hдndler Klaus") — не ломать при чтении, errors="replace".
   Сохранение: tools\unit_stats.csv.

4. tools/check_formula.py — проверка формул на внешних эталонах:
   CLI-аргументы --stamina --level --hp (можно несколько пар), выводит
   расчётный HP и ДЕЛЬТУ с эталоном. Пример эталона для самопроверки:
   Stamina 43, Level 28 -> HP 535 (если дельта 0, формула ок).

5. tools/scan_resists.py — сводка по резистам (ResistFire/Ice/BlackMagic/
   MindMagic) из Creos.xml: мин/макс/медиана по каждой оси,
   распределение по 20 бинов, таблица в tools\resists_summary.csv.

## Требования к качеству

- Python 3.10+, только stdlib (xml.etree, csv, argparse, pathlib, statistics).
- Никаких жёстко вбитых путей кроме дефолтного REPO из argv.
- CSV: delimiter=";", encoding="utf-8-sig" (Excel-friendly).
- Каждый скрипт печатает короткую сводку в stdout.
- Код без внешних зависимостей и без Windows-специфичных вызовов
  (проект мультиплатформенный: Windows/Linux/Android).

## Критерии приёмки

- Все пять скриптов запускаются по команде из корня репозитория без правок.
- verify_hp.py: 2536 записей, Level вне таблицы — только уровень >50.
- unit_stats.py: строки для всех Units с валидным CreoID.
- Вывод каждого скрипта — человекочитаемый, без tracebacks на корректных данных.
