// ============================================================================
// engine/cff_export.h — экспорт чанков GameData.cff в JSON
//
//  Чтение бинарных чанков, парсинг структур, экспорт в JSON.
//
//  Используется для верификации данных с эталонными XML из game_data/.
//
// ============================================================================

#pragma once

#include "cff_parser.h"
#include <string>
#include <vector>

namespace sf1 {

// Парсинг Units (binary → struct Unit)
std::vector<Unit> parseUnits(const GameDataChunk& chunk);

// Парсинг Creos (binary → struct Creo)
std::vector<Creo> parseCreos(const GameDataChunk& chunk);

// Парсинг ItemStats (binary → struct ItemStat)
std::vector<ItemStat> parseItemStats(const GameDataChunk& chunk);

// Парсинг ItemWarStats (binary → struct ItemWarStat)
std::vector<ItemWarStat> parseItemWarStats(const GameDataChunk& chunk);

// Парсинг XPTable (binary → struct XPEntry)
std::vector<XPEntry> parseXPTable(const GameDataChunk& chunk);

// Парсинг Strings (binary → struct StringEntry)
std::vector<StringEntry> parseStrings(const GameDataChunk& chunk);

// Экспорт чанков в JSON
bool exportToJson(const std::string& path, const std::vector<GameDataChunk>& chunks,
                  const std::vector<std::string>& exportKeys);

} // namespace sf1
