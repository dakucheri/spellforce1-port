# Справочник структуры данных юнитов (SpellForce 1)

## Статус
Данные подтверждены анализом XML-экспорта из `GameData.cff`. Lua-файлы (`sql_unit.lua` и др.) содержат только метаданные (цвета, имена, категории) и не хранят численные статы.

## Источники истины
1.  **Схема:** `tools/SFCFF/SFCFF.dtd` (описывает все поля таблиц).
2.  **Данные:** Распакованные XML в `game_data/GameData.cff.data/`.
3.  **Утилиты:** `rda_extract.py` (для распаковки бинарных ресурсов, не требуется для статов).

## Основные таблицы и их роль

| Таблица | Файл | Ключевое поле | Назначение |
| :--- | :--- | :--- | :--- |
| **Units** | `Units.xml` | `UnitID`, `CreoID` | Идентификация юнита, базовая броня (`ACBase`), дроп монет, флаги. **Не содержит HP.** |
| **Creos** | `Creos.xml` | `CreoID` | Базовые атрибуты существа: `Strength`, `Stamina`, `Agility`, сопротивления, скорости. Отсюда берется база для расчета HP. |
| **ItemStats** | `ItemStats.xml` | `ItemID` | Бонусы от экипировки: `AC` (броня), `Life`, атрибуты. |
| **ItemWarStats** | `ItemWarStats.xml` | `ItemID` | Параметры оружия: `DamageMin/Max`, `Range`, `Speed`. |
| **XPTable** | `XPTable.xml` | `Level` | Множители роста: `HealthFactor`, `ArmorFactor`, `WeaponFactor`. |
| **UnitEquipment** | `UnitEquipment.xml` | `UnitID` | Связь: какой предмет (`ItemID`) в каком слоте носит юнит. |

## Как рассчитываются боевые характеристики

### Здоровье (HP)
Формула:  
`HP = (BaseHP_from_Attributes × HealthFactor) + BonusLife_from_Equipment`

Где:
*   **BaseHP_from_Attributes**: Зависит от атрибутов в `Creos.xml` (`Strength`, `Stamina`) и уровня. Точная формула должна быть найдена в скриптах игры (поиск по "life", "health").
*   **HealthFactor**: Берется из `XPTable.xml` для текущего уровня юнита.
*   **BonusLife_from_Equipment**: Сумма поля `Life` из всех предметов в `ItemStats.xml`, экипированных юнитом (через `UnitEquipment`).

> **Важно:** В `Units.xml` поля `Life` или `HP` нет.

### Броня (AC)
Формула:  
`AC_Total = ACBase (из Units.xml) + Sum(AC from ItemStats)`

Где:
*   **ACBase**: Прямое числовое поле в записи юнита (пример: 200 у голема).
*   **Sum(AC from ItemStats)**: Сумма бонусов брони от экипировки.

### Урон (Damage)
Формула:  
`Damage = DamageRange (из ItemWarStats) × WeaponFactor`

Где:
*   **DamageRange**: `DamageMin` / `DamageMax` из характеристик оружия.
*   **WeaponFactor**: Множитель из `XPTable.xml`.

## Пример разбора юнита (UnitID: 117, "Golem Ice")

1.  **Из Units.xml:**
    *   `ACBase = 200` (базовая броня).
    *   `CreoID = 304` (ссылка на базовые статы).
    *   `XP = 128` (текущий опыт для определения уровня и множителей).
2.  **Из Creos.xml (по ID 304):**
    *   Получаем `Strength`, `Stamina` для расчета базового здоровья.
3.  **Из UnitEquipment:**
    *   Находим экипировку юнита.
4.  **Из ItemStats / ItemWarStats:**
    *   Получаем бонусы к броне и урон оружия.
5.  **Из XPTable:**
    *   Находим множители (`HealthFactor`, `ArmorFactor`) для уровня, соответствующего XP=128.

## Непроверенные гипотезы (требует поиска в скриптах)
*   Точная формула конвертации `Strength/Stamina` в `BaseHP`.
*   Влияние уровня на множители (линейный рост или ступенчатый).

## План действий
1.  Найти формулу HP в исходных скриптах игры (`SpellForceLUASources`).
2.  Написать парсер `engine/extract_units.py`, который соберет все эти данные в `engine/units.json`.
