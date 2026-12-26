// ============================================================================
// engine/cff_parser.h — GameData.cff binary format parser (C++17)
//
//  Парсер бинарного формата SpellForce 1 GameData.cff с экспортом ключевых
//  чанков: Spells, Units, Creos, ItemStats, ItemWarStats, XPTable, Strings.
//
//  Формат: https://github.com/UnSchtalch/Spellforce_ASI/blob/main/Spellforce_ASI/README.md
//  SFCFF: https://github.com/leszekd25/spellforce_data_editor/blob/master/SFCFF.cdt
//
//  Магический номер: 0x12DD72DD (4 байта)
//  Версия заголовка: 0x00020000 (4 байта, big-endian)
//
//  Структура чанка:
//    +------------------+
//    | Magic Number     | 4 bytes: 0x12DD72DD
//    +------------------+
//    | Version          | 4 bytes: 0x00020000 (big-endian)
//    +------------------+
//    | Flags            | 4 bytes
//    +------------------+
//    | SubType          | 4 bytes: 0x00000000 (псевдоним: PlayerMain)
//    +------------------+
//    | Size             | 4 bytes: размер данных чанка (байт)
//    +------------------+
//    | ...data...       | Size bytes
//    +------------------+
//
//  Чанки идентифицируются по ID (4 байта) и SubType (4 байта).
//
//  Пример ID чанков (hex):
//    Spells:      0x000007D2
//    Units:       0x000007E8
//    Creos:       0x000007D5
//    ItemStats:   0x000007D4
//    ItemWarStats:0x000007DF
//    XPTable:     0x00000800
//    Strings:     0x000007E0
//
// ============================================================================

#pragma once

#include <cstdint>
#include <cstddef>
#include <vector>
#include <string>
#include <unordered_map>

namespace sf1 {

// -----------------------------------------------------------------------------
// GameData.cff — магический номер и версия
// -----------------------------------------------------------------------------

constexpr uint32_t CFF_MAGIC = 0x12DD72DD;

// -----------------------------------------------------------------------------
// GameDataChunk — структура чанка
// -----------------------------------------------------------------------------

struct GameDataChunk
{
    uint32_t magic;    // 0x12DD72DD
    uint32_t version;  // 0x00020000 (big-endian)
    uint32_t flags;
    uint32_t subtype;  // псевдоним: PlayerMain
    size_t size;       // размер данных чанка (байт)
    std::vector<char> data;  // сырые данные чанка
    std::string rawData; // сырые данные (raw data mode)
    std::vector<GameDataChunk> chunks_; // чанки из сырых данных
};

// -----------------------------------------------------------------------------
// CFFHeader — заголовок файла
// -----------------------------------------------------------------------------

struct CFFHeader
{
    uint32_t magic;
    uint32_t version;
    uint32_t flags;
    uint32_t subtype;
    size_t size;
};

// -----------------------------------------------------------------------------
// ChunkType — тип чанка (hex ID)
// -----------------------------------------------------------------------------

enum class ChunkType : uint32_t
{
    Spells       = 0x000007D2,
    Units        = 0x000007E8,
    Creos        = 0x000007D5,
    ItemStats    = 0x000007D4,
    ItemWarStats = 0x000007DF,
    XPTable      = 0x00000800,
    Strings      = 0x000007E0,
};

// -----------------------------------------------------------------------------
// CFFParser — парсер GameData.cff
// -----------------------------------------------------------------------------

class CFFParser
{
public:
    CFFParser() = default;
    ~CFFParser() = default;

    bool open(const std::string& path);
    void close();

    // Чтение чанка по ID (hex-строка, например "0x000007D2")
    bool readChunk(const std::string& id, GameDataChunk& chunk);

    // Чтение всех чанков
    bool readAllChunks(std::vector<GameDataChunk>& chunks);

    // Поиск чанка по имени (например "Spells")
    bool findChunkByName(const std::string& name, GameDataChunk& chunk);

    // Запись чанка в бинарный файл
    bool writeChunk(const GameDataChunk& chunk, const std::string& path);

    // Запись всех чанков в файл
    bool writeAllChunks(const std::vector<GameDataChunk>& chunks, const std::string& path);

    // Получение заголовка файла
    CFFHeader getHeader() const { return header_; }

    // Получение списка всех чанков (hex ID)
    std::vector<std::string> getChunkList() const;
    size_t getRawDataSize() const { return rawData_.size(); }

private:
    CFFHeader header_;
    std::vector<GameDataChunk> chunks_;
    std::vector<char> rawData_; // сырые данные (raw data mode)
    bool opened_ = false;
};

// -----------------------------------------------------------------------------
// Unit — структура юнита (из Units.xml)
// -----------------------------------------------------------------------------

struct Unit
{
    uint32_t unitId;
    uint32_t stringId;
    uint32_t creoId;
    uint32_t xp;
    uint32_t xpThreshold;
    uint32_t coinDropAverage;
    uint32_t coinDropRandom;
    uint32_t type;
    uint32_t meatAmount;
    uint32_t acBase;
    uint32_t flags;
    std::string description;
};

// -----------------------------------------------------------------------------
// Creo — структура создания (из Creos.xml)
// -----------------------------------------------------------------------------

struct Creo
{
    uint32_t creoId;
    uint32_t level;
    uint32_t race;
    uint32_t agility;
    uint32_t charisma;
    uint32_t dexterity;
    uint32_t intelligence;
    uint32_t stamina;
    uint32_t strength;
    uint32_t wisdom;
    uint32_t randomInit;
    uint32_t resistFire;
    uint32_t resistIce;
    uint32_t resistBlackMagic;
    uint32_t resistMindMagic;
    uint32_t walkSpeed;
    uint32_t fightSpeed;
    uint32_t castSpeed;
    uint32_t scaling;
    uint32_t manaUsage;
    uint32_t castTime;
    uint32_t flags;
    uint32_t head;
    uint32_t equipMode;
};

// -----------------------------------------------------------------------------
// ItemStat — статы предмета (из ItemStats.xml)
// -----------------------------------------------------------------------------

struct ItemStat
{
    uint32_t itemId;
    uint32_t strength;
    uint32_t stamina;
    uint32_t agility;
    uint32_t dexterity;
    uint32_t life;
    uint32_t charisma;
    uint32_t intelligence;
    uint32_t wisdom;
    uint32_t mana;
    uint32_t ac;
    uint32_t resistFire;
    uint32_t resistIce;
    uint32_t resistBlackMagic;
    uint32_t resistMindMagic;
    float   walkSpeed;
    float   fightSpeed;
    float   castSpeed;
};

// -----------------------------------------------------------------------------
// ItemWarStat — боевые статы оружия (из ItemWarStats.xml)
// -----------------------------------------------------------------------------

struct ItemWarStat
{
    uint32_t itemId;
    float   damageMin;
    float   damageMax;
    float   rangeMin;
    float   rangeMax;
    float   speed;
    uint32_t weaponType;
    uint32_t weaponMaterial;
};

// -----------------------------------------------------------------------------
// XPEntry — запись таблицы опыта (из XPTable.xml)
// -----------------------------------------------------------------------------

struct XPEntry
{
    uint32_t level;
    uint32_t xp;
    uint32_t baseStatMax;
    uint32_t abilityMax;
    float   healthFactor;
    float   manaFactor;
    float   weaponFactor;
    float   armorFactor;
};

// -----------------------------------------------------------------------------
// StringEntry — строка (из Strings.xml)
// -----------------------------------------------------------------------------

struct StringEntry
{
    uint32_t id;
    uint32_t language;
    uint32_t dialog;
    uint32_t tag;
    std::string string;
};

// -----------------------------------------------------------------------------
// CFFChunkExport — результат экспорта чанка
// -----------------------------------------------------------------------------

struct CFFChunkExport
{
    std::string chunkName;
    std::string chunkId;
    size_t     size;
    std::string dataHex;
    std::vector<uint8_t> dataBytes;
};

} // namespace sf1
