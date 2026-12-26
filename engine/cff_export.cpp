// ============================================================================
// engine/cff_export.cpp — экспорт чанков GameData.cff в JSON
//
//  Чтение бинарных чанков, парсинг структур, экспорт в JSON.
//
//  Используется для верификации данных с эталонными XML из game_data/.
//
//  Компиляция: g++ -std=c++17 -c cff_export.cpp -o cff_export.o
//  Связывание: g++ cff_export.o -lstdc++fs
//
//  Пример:
//    ./cff_export /path/to/GameData.cff > export.json
//
// ============================================================================

#include "cff_parser.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <limits>
#include <cstring>

namespace sf1 {

// -----------------------------------------------------------------------------
// parseUnits — парсинг Units (binary → struct Unit)
// -----------------------------------------------------------------------------

std::vector<Unit> parseUnits(const GameDataChunk& chunk)
{
    std::vector<Unit> units;
    if (chunk.data.empty())
    {
        return units;
    }

    const uint32_t entrySize = 32; // 8 x uint32_t
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t unitId, stringId, creoId, xp, xpThreshold, coinDropAverage,
                 coinDropRandom, type, meatAmount, acBase, flags;
        memcpy(&unitId, entry + 0, sizeof(uint32_t));
        memcpy(&stringId, entry + 4, sizeof(uint32_t));
        memcpy(&creoId, entry + 8, sizeof(uint32_t));
        memcpy(&xp, entry + 12, sizeof(uint32_t));
        memcpy(&xpThreshold, entry + 16, sizeof(uint32_t));
        memcpy(&coinDropAverage, entry + 20, sizeof(uint32_t));
        memcpy(&coinDropRandom, entry + 24, sizeof(uint32_t));
        memcpy(&type, entry + 28, sizeof(uint32_t));
        memcpy(&meatAmount, entry + 32, sizeof(uint32_t));
        memcpy(&acBase, entry + 36, sizeof(uint32_t));
        memcpy(&flags, entry + 40, sizeof(uint32_t));

        units.push_back({
            .unitId = unitId,
            .stringId = stringId,
            .creoId = creoId,
            .xp = xp,
            .xpThreshold = xpThreshold,
            .coinDropAverage = coinDropAverage,
            .coinDropRandom = coinDropRandom,
            .type = type,
            .meatAmount = meatAmount,
            .acBase = acBase,
            .flags = flags,
            .description = "Unit" // TODO: decode stringId
        });
    }

    return units;
}

// -----------------------------------------------------------------------------
// parseCreos — парсинг Creos (binary → struct Creo)
// -----------------------------------------------------------------------------

std::vector<Creo> parseCreos(const GameDataChunk& chunk)
{
    std::vector<Creo> creos;
    if (chunk.data.empty())
    {
        return creos;
    }

    const uint32_t entrySize = 80; // 16 x uint32_t
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t creoId, level, race, agility, charisma, dexterity,
                  intelligence, stamina, strength, wisdom, randomInit,
                  resistFire, resistIce, resistBlackMagic, resistMindMagic,
                  walkSpeed, fightSpeed, castSpeed, scaling, manaUsage,
                  castTime, flags, head, equipMode;
        memcpy(&creoId, entry + 0, sizeof(uint32_t));
        memcpy(&level, entry + 4, sizeof(uint32_t));
        memcpy(&race, entry + 8, sizeof(uint32_t));
        memcpy(&agility, entry + 12, sizeof(uint32_t));
        memcpy(&charisma, entry + 16, sizeof(uint32_t));
        memcpy(&dexterity, entry + 20, sizeof(uint32_t));
        memcpy(&intelligence, entry + 24, sizeof(uint32_t));
        memcpy(&stamina, entry + 28, sizeof(uint32_t));
        memcpy(&strength, entry + 32, sizeof(uint32_t));
        memcpy(&wisdom, entry + 36, sizeof(uint32_t));
        memcpy(&randomInit, entry + 40, sizeof(uint32_t));
        memcpy(&resistFire, entry + 44, sizeof(uint32_t));
        memcpy(&resistIce, entry + 48, sizeof(uint32_t));
        memcpy(&resistBlackMagic, entry + 52, sizeof(uint32_t));
        memcpy(&resistMindMagic, entry + 56, sizeof(uint32_t));
        memcpy(&walkSpeed, entry + 60, sizeof(uint32_t));
        memcpy(&fightSpeed, entry + 64, sizeof(uint32_t));
        memcpy(&castSpeed, entry + 68, sizeof(uint32_t));
        memcpy(&scaling, entry + 72, sizeof(uint32_t));
        memcpy(&manaUsage, entry + 76, sizeof(uint32_t));
        memcpy(&castTime, entry + 80, sizeof(uint32_t));
        memcpy(&flags, entry + 84, sizeof(uint32_t));
        memcpy(&head, entry + 88, sizeof(uint32_t));
        memcpy(&equipMode, entry + 92, sizeof(uint32_t));

        creos.push_back({
            .creoId = creoId,
            .level = level,
            .race = race,
            .agility = agility,
            .charisma = charisma,
            .dexterity = dexterity,
            .intelligence = intelligence,
            .stamina = stamina,
            .strength = strength,
            .wisdom = wisdom,
            .randomInit = randomInit,
            .resistFire = resistFire,
            .resistIce = resistIce,
            .resistBlackMagic = resistBlackMagic,
            .resistMindMagic = resistMindMagic,
            .walkSpeed = walkSpeed,
            .fightSpeed = fightSpeed,
            .castSpeed = castSpeed,
            .scaling = scaling,
            .manaUsage = manaUsage,
            .castTime = castTime,
            .flags = flags,
            .head = head,
            .equipMode = equipMode,
        });
    }

    return creos;
}

// -----------------------------------------------------------------------------
// parseItemStats — парсинг ItemStats (binary → struct ItemStat)
// -----------------------------------------------------------------------------

std::vector<ItemStat> parseItemStats(const GameDataChunk& chunk)
{
    std::vector<ItemStat> stats;
    if (chunk.data.empty())
    {
        return stats;
    }

    const uint32_t entrySize = 100; // 3 x uint32_t + 2 x float = 24 bytes, но проверим
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t itemId, strength, stamina, agility, dexterity, life,
                  charisma, intelligence, wisdom, mana, ac,
                  resistFire, resistIce, resistBlackMagic, resistMindMagic;
        float   walkSpeed, fightSpeed, castSpeed;

        memcpy(&itemId, entry + 0, sizeof(uint32_t));
        memcpy(&strength, entry + 4, sizeof(uint32_t));
        memcpy(&stamina, entry + 8, sizeof(uint32_t));
        memcpy(&agility, entry + 12, sizeof(uint32_t));
        memcpy(&dexterity, entry + 16, sizeof(uint32_t));
        memcpy(&life, entry + 20, sizeof(uint32_t));
        memcpy(&charisma, entry + 24, sizeof(uint32_t));
        memcpy(&intelligence, entry + 28, sizeof(uint32_t));
        memcpy(&wisdom, entry + 32, sizeof(uint32_t));
        memcpy(&mana, entry + 36, sizeof(uint32_t));
        memcpy(&ac, entry + 40, sizeof(uint32_t));
        memcpy(&resistFire, entry + 44, sizeof(uint32_t));
        memcpy(&resistIce, entry + 48, sizeof(uint32_t));
        memcpy(&resistBlackMagic, entry + 52, sizeof(uint32_t));
        memcpy(&resistMindMagic, entry + 56, sizeof(uint32_t));
        memcpy(&walkSpeed, entry + 60, sizeof(float));
        memcpy(&fightSpeed, entry + 64, sizeof(float));
        memcpy(&castSpeed, entry + 68, sizeof(float));

        stats.push_back({
            .itemId = itemId,
            .strength = strength,
            .stamina = stamina,
            .agility = agility,
            .dexterity = dexterity,
            .life = life,
            .charisma = charisma,
            .intelligence = intelligence,
            .wisdom = wisdom,
            .mana = mana,
            .ac = ac,
            .resistFire = resistFire,
            .resistIce = resistIce,
            .resistBlackMagic = resistBlackMagic,
            .resistMindMagic = resistMindMagic,
            .walkSpeed = walkSpeed,
            .fightSpeed = fightSpeed,
            .castSpeed = castSpeed,
        });
    }

    return stats;
}

// -----------------------------------------------------------------------------
// parseItemWarStats — парсинг ItemWarStats (binary → struct ItemWarStat)
// -----------------------------------------------------------------------------

std::vector<ItemWarStat> parseItemWarStats(const GameDataChunk& chunk)
{
    std::vector<ItemWarStat> warStats;
    if (chunk.data.empty())
    {
        return warStats;
    }

    const uint32_t entrySize = 56; // 6 x uint32_t + 2 x float = 40 bytes
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t itemId, weaponType, weaponMaterial;
        float   damageMin, damageMax, rangeMin, rangeMax, speed;

        memcpy(&itemId, entry + 0, sizeof(uint32_t));
        memcpy(&damageMin, entry + 4, sizeof(float));
        memcpy(&damageMax, entry + 8, sizeof(float));
        memcpy(&rangeMin, entry + 12, sizeof(float));
        memcpy(&rangeMax, entry + 16, sizeof(float));
        memcpy(&speed, entry + 20, sizeof(float));
        memcpy(&weaponType, entry + 24, sizeof(uint32_t));
        memcpy(&weaponMaterial, entry + 28, sizeof(uint32_t));

        warStats.push_back({
            .itemId = itemId,
            .damageMin = damageMin,
            .damageMax = damageMax,
            .rangeMin = rangeMin,
            .rangeMax = rangeMax,
            .speed = speed,
            .weaponType = weaponType,
            .weaponMaterial = weaponMaterial,
        });
    }

    return warStats;
}

// -----------------------------------------------------------------------------
// parseXPTable — парсинг XPTable (binary → struct XPEntry)
// -----------------------------------------------------------------------------

std::vector<XPEntry> parseXPTable(const GameDataChunk& chunk)
{
    std::vector<XPEntry> entries;
    if (chunk.data.empty())
    {
        return entries;
    }

    const uint32_t entrySize = 44; // 1 x uint32_t + 3 x uint32_t + 4 x float = 44 bytes
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t level, xp, baseStatMax, abilityMax;
        float   healthFactor, manaFactor, weaponFactor, armorFactor;

        memcpy(&level, entry + 0, sizeof(uint32_t));
        memcpy(&xp, entry + 4, sizeof(uint32_t));
        memcpy(&baseStatMax, entry + 8, sizeof(uint32_t));
        memcpy(&abilityMax, entry + 12, sizeof(uint32_t));
        memcpy(&healthFactor, entry + 16, sizeof(float));
        memcpy(&manaFactor, entry + 20, sizeof(float));
        memcpy(&weaponFactor, entry + 24, sizeof(float));
        memcpy(&armorFactor, entry + 28, sizeof(float));

        entries.push_back({
            .level = level,
            .xp = xp,
            .baseStatMax = baseStatMax,
            .abilityMax = abilityMax,
            .healthFactor = healthFactor,
            .manaFactor = manaFactor,
            .weaponFactor = weaponFactor,
            .armorFactor = armorFactor,
        });
    }

    return entries;
}

// -----------------------------------------------------------------------------
// parseStrings — парсинг Strings (binary → struct StringEntry)
// -----------------------------------------------------------------------------

std::vector<StringEntry> parseStrings(const GameDataChunk& chunk)
{
    std::vector<StringEntry> strings;
    if (chunk.data.empty())
    {
        return strings;
    }

    const uint32_t entrySize = 36; // 1 x uint32_t + 1 x uint16_t (language) + 1 x uint16_t (dialog) + 1 x uint32_t (tag) + 1 x uint16_t (strlen) + strlen bytes
    const size_t numEntries = chunk.data.size() / entrySize;

    for (size_t i = 0; i < numEntries; ++i)
    {
        const uint8_t* entry = reinterpret_cast<const uint8_t*>(chunk.data.data()) + i * entrySize;
        uint32_t id;
        uint16_t language, dialog;
        uint32_t tag;
        uint16_t strLen;

        memcpy(&id, entry + 0, sizeof(uint32_t));
        memcpy(&language, entry + 4, sizeof(uint16_t));
        memcpy(&dialog, entry + 6, sizeof(uint16_t));
        memcpy(&tag, entry + 8, sizeof(uint32_t));
        memcpy(&strLen, entry + 12, sizeof(uint16_t));

        std::string str;
        if (strLen > 0 && entry + 14 <= reinterpret_cast<const uint8_t*>(chunk.data.data()) + chunk.data.size())
        {
            str.assign(reinterpret_cast<const char*>(entry + 14), strLen);
        }

        strings.push_back({
            .id = id,
            .language = language,
            .dialog = dialog,
            .tag = tag,
            .string = std::move(str),
        });
    }

    return strings;
}

// -----------------------------------------------------------------------------
// exportToJson — экспорт чанков в JSON
// -----------------------------------------------------------------------------

bool exportToJson(const std::string& path, const std::vector<GameDataChunk>& chunks,
                  const std::vector<std::string>& exportKeys)
{
    std::ofstream file(path);
    if (!file)
    {
        return false;
    }

    file << "{\n";
    file << "  \"cff_version\": 2,\n";
    file << "  \"magic\": " << std::hex << CFF_MAGIC << ",\n";

    for (const auto& chunk : chunks)
    {
        const std::string& key = exportKeys.empty()
            ? std::to_string(chunk.magic)
            : *std::find(exportKeys.begin(), exportKeys.end(), std::to_string(chunk.magic));

        if (key.empty())
        {
            continue;
        }

        file << "  \"" << std::hex << chunk.magic << "\": {\n";
        file << "    \"name\": \"" << key << "\",\n";
        file << "    \"version\": " << std::hex << chunk.version << ",\n";
        file << "    \"flags\": " << std::hex << chunk.flags << ",\n";
        file << "    \"subtype\": " << std::hex << chunk.subtype << ",\n";
        file << "    \"size\": " << chunk.size << ",\n";

        // Экспорт данных в зависимости от типа чанка
        if (chunk.magic == 0x000007E8) // Units
        {
            auto units = parseUnits(chunk);
            file << "    \"units\": [";
            for (size_t i = 0; i < units.size(); ++i)
            {
                const auto& u = units[i];
                file << "{\n";
                file << "      \"unitId\": " << u.unitId << ",\n";
                file << "      \"stringId\": " << u.stringId << ",\n";
                file << "      \"creoId\": " << u.creoId << ",\n";
                file << "      \"xp\": " << u.xp << ",\n";
                file << "      \"xpThreshold\": " << u.xpThreshold << ",\n";
                file << "      \"coinDropAverage\": " << u.coinDropAverage << ",\n";
                file << "      \"coinDropRandom\": " << u.coinDropRandom << ",\n";
                file << "      \"type\": " << u.type << ",\n";
                file << "      \"meatAmount\": " << u.meatAmount << ",\n";
                file << "      \"acBase\": " << u.acBase << ",\n";
                file << "      \"flags\": " << u.flags << "\n";
                file << "    }";
                if (i + 1 < units.size()) file << ",";
            }
            file << "]\n";
        }
        else if (chunk.magic == 0x000007D5) // Creos
        {
            auto creos = parseCreos(chunk);
            file << "    \"creos\": [";
            for (size_t i = 0; i < creos.size(); ++i)
            {
                const auto& c = creos[i];
                file << "{\n";
                file << "      \"creoId\": " << c.creoId << ",\n";
                file << "      \"level\": " << c.level << ",\n";
                file << "      \"race\": " << c.race << ",\n";
                file << "      \"agility\": " << c.agility << ",\n";
                file << "      \"charisma\": " << c.charisma << ",\n";
                file << "      \"dexterity\": " << c.dexterity << ",\n";
                file << "      \"intelligence\": " << c.intelligence << ",\n";
                file << "      \"stamina\": " << c.stamina << ",\n";
                file << "      \"strength\": " << c.strength << ",\n";
                file << "      \"wisdom\": " << c.wisdom << ",\n";
                file << "      \"randomInit\": " << c.randomInit << ",\n";
                file << "      \"resistFire\": " << c.resistFire << ",\n";
                file << "      \"resistIce\": " << c.resistIce << ",\n";
                file << "      \"resistBlackMagic\": " << c.resistBlackMagic << ",\n";
                file << "      \"resistMindMagic\": " << c.resistMindMagic << ",\n";
                file << "      \"walkSpeed\": " << c.walkSpeed << ",\n";
                file << "      \"fightSpeed\": " << c.fightSpeed << ",\n";
                file << "      \"castSpeed\": " << c.castSpeed << ",\n";
                file << "      \"scaling\": " << c.scaling << ",\n";
                file << "      \"manaUsage\": " << c.manaUsage << ",\n";
                file << "      \"castTime\": " << c.castTime << ",\n";
                file << "      \"flags\": " << c.flags << ",\n";
                file << "      \"head\": " << c.head << ",\n";
                file << "      \"equipMode\": " << c.equipMode << "\n";
                file << "    }";
                if (i + 1 < creos.size()) file << ",";
            }
            file << "]\n";
        }
        else if (chunk.magic == 0x000007D4) // ItemStats
        {
            auto stats = parseItemStats(chunk);
            file << "    \"itemStats\": [";
            for (size_t i = 0; i < stats.size(); ++i)
            {
                const auto& s = stats[i];
                file << "{\n";
                file << "      \"itemId\": " << s.itemId << ",\n";
                file << "      \"strength\": " << s.strength << ",\n";
                file << "      \"stamina\": " << s.stamina << ",\n";
                file << "      \"agility\": " << s.agility << ",\n";
                file << "      \"dexterity\": " << s.dexterity << ",\n";
                file << "      \"life\": " << s.life << ",\n";
                file << "      \"charisma\": " << s.charisma << ",\n";
                file << "      \"intelligence\": " << s.intelligence << ",\n";
                file << "      \"wisdom\": " << s.wisdom << ",\n";
                file << "      \"mana\": " << s.mana << ",\n";
                file << "      \"ac\": " << s.ac << ",\n";
                file << "      \"resistFire\": " << s.resistFire << ",\n";
                file << "      \"resistIce\": " << s.resistIce << ",\n";
                file << "      \"resistBlackMagic\": " << s.resistBlackMagic << ",\n";
                file << "      \"resistMindMagic\": " << s.resistMindMagic << ",\n";
                file << "      \"walkSpeed\": " << s.walkSpeed << ",\n";
                file << "      \"fightSpeed\": " << s.fightSpeed << ",\n";
                file << "      \"castSpeed\": " << s.castSpeed << "\n";
                file << "    }";
                if (i + 1 < stats.size()) file << ",";
            }
            file << "]\n";
        }
        else if (chunk.magic == 0x000007DF) // ItemWarStats
        {
            auto warStats = parseItemWarStats(chunk);
            file << "    \"itemWarStats\": [";
            for (size_t i = 0; i < warStats.size(); ++i)
            {
                const auto& ws = warStats[i];
                file << "{\n";
                file << "      \"itemId\": " << ws.itemId << ",\n";
                file << "      \"damageMin\": " << ws.damageMin << ",\n";
                file << "      \"damageMax\": " << ws.damageMax << ",\n";
                file << "      \"rangeMin\": " << ws.rangeMin << ",\n";
                file << "      \"rangeMax\": " << ws.rangeMax << ",\n";
                file << "      \"speed\": " << ws.speed << ",\n";
                file << "      \"weaponType\": " << ws.weaponType << ",\n";
                file << "      \"weaponMaterial\": " << ws.weaponMaterial << "\n";
                file << "    }";
                if (i + 1 < warStats.size()) file << ",";
            }
            file << "]\n";
        }
        else if (chunk.magic == 0x00000800) // XPTable
        {
            auto entries = parseXPTable(chunk);
            file << "    \"xpTable\": [";
            for (size_t i = 0; i < entries.size(); ++i)
            {
                const auto& e = entries[i];
                file << "{\n";
                file << "      \"level\": " << e.level << ",\n";
                file << "      \"xp\": " << e.xp << ",\n";
                file << "      \"baseStatMax\": " << e.baseStatMax << ",\n";
                file << "      \"abilityMax\": " << e.abilityMax << ",\n";
                file << "      \"healthFactor\": " << e.healthFactor << ",\n";
                file << "      \"manaFactor\": " << e.manaFactor << ",\n";
                file << "      \"weaponFactor\": " << e.weaponFactor << ",\n";
                file << "      \"armorFactor\": " << e.armorFactor << "\n";
                file << "    }";
                if (i + 1 < entries.size()) file << ",";
            }
            file << "]\n";
        }
        else if (chunk.magic == 0x000007E0) // Strings
        {
            auto strings = parseStrings(chunk);
            file << "    \"strings\": [";
            for (size_t i = 0; i < strings.size(); ++i)
            {
                const auto& s = strings[i];
                file << "{\n";
                file << "      \"id\": " << s.id << ",\n";
                file << "      \"language\": " << s.language << ",\n";
                file << "      \"dialog\": " << s.dialog << ",\n";
                file << "      \"tag\": " << s.tag << ",\n";
                file << "      \"string\": \"" << s.string << "\"\n";
                file << "    }";
                if (i + 1 < strings.size()) file << ",";
            }
            file << "]\n";
        }
    }

    file << "}\n";

    return true;
}

} // namespace sf1
