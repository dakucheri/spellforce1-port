// ============================================================================
// engine/verify_cff.cpp — тестирование парсера GameData.cff
//
//  Читает GameData.cff, экспортирует ключевые чанки, выводит сводку.
//
//  Компиляция через CMake:
//    cmake -S . -B build -G "Ninja"
//    cmake --build build
//
//  Запуск:
//    ./build/verify_cff /path/to/GameData.cff
//
// ============================================================================

#include "cff_parser.h"
#include "cff_export.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>

using namespace sf1;

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " <path/to/GameData.cff>\n";
        return 1;
    }

    CFFParser parser;
    if (!parser.open(argv[1]))
    {
        std::cerr << "Failed to open: " << argv[1] << "\n";
        return 1;
    }

    std::cout << "CFF Parser — GameData.cff\n";
    std::cout << "=========================\n";
    std::printf("CFFParser::open: rawData_.size() = %lu\n", parser.getRawDataSize());
    std::cout << "\n";

    // Получаем заголовок
    const auto& header = parser.getHeader();
    std::cout << "File header:\n";
    std::cout << "  Magic: 0x" << std::hex << header.magic << "\n";
    std::cout << "  Version: 0x" << header.version << "\n";
    std::cout << "  Flags: 0x" << header.flags << "\n";
    std::cout << "  SubType: 0x" << header.subtype << "\n";
    std::cout << "  Total Size: " << header.size << " bytes\n\n";

    // Получаем список чанков
    auto chunkList = parser.getChunkList();
    std::printf("CFFParser::getChunkList: chunkList.size() = %zu\n", chunkList.size());
    std::cout << "Found " << chunkList.size() << " chunks:\n";
    for (const auto& id : chunkList)
    {
        std::cout << "  0x" << id << "\n";
    }
    std::cout << "\n";

    // Экспортируем ключевые чанки
    const std::vector<std::string> exportKeys = {
        "0x000007D2", // Spells
        "0x000007E8", // Units
        "0x000007D5", // Creos
        "0x000007D4", // ItemStats
        "0x000007DF", // ItemWarStats
        "0x00000800", // XPTable
        "0x000007E0", // Strings
    };

    std::vector<GameDataChunk> exportChunks;
    for (const auto& key : exportKeys)
    {
        GameDataChunk chunk;
        if (parser.readChunk(key, chunk))
        {
            exportChunks.push_back(chunk);
            std::cout << "Read chunk 0x" << key << " (" << chunk.size << " bytes)\n";
        }
        else
        {
            std::cerr << "Failed to read chunk 0x" << key << "\n";
        }
    }

    // Экспорт в JSON
    const std::string exportPath = "engine/cff_export.json";
    if (exportToJson(exportPath, exportChunks, exportKeys))
    {
        std::cout << "\nExported to: " << exportPath << "\n";
    }

    // Вывод статистики
    size_t totalEntries = 0;
    size_t totalSize = 0;
    for (const auto& chunk : exportChunks)
    {
        totalSize += chunk.size;
        switch (chunk.magic)
        {
            case 0x000007E8:
                totalEntries += chunk.size / 40; // 8 x uint32_t
                std::cout << "  Units: " << (chunk.size / 40) << " entries\n";
                break;
            case 0x000007D5:
                totalEntries += chunk.size / 100; // 16 x uint32_t
                std::cout << "  Creos: " << (chunk.size / 100) << " entries\n";
                break;
            case 0x000007D4:
                totalEntries += chunk.size / 100; // 24 x uint32_t
                std::cout << "  ItemStats: " << (chunk.size / 100) << " entries\n";
                break;
            case 0x000007DF:
                totalEntries += chunk.size / 56; // 6 x uint32_t + 2 x float
                std::cout << "  ItemWarStats: " << (chunk.size / 56) << " entries\n";
                break;
            case 0x00000800:
                totalEntries += chunk.size / 44; // 4 x uint32_t + 4 x float
                std::cout << "  XPTable: " << (chunk.size / 44) << " entries\n";
                break;
            case 0x000007E0:
                // Strings: переменный размер, считаем строки
                totalEntries = chunk.size / 36; // примерный
                std::cout << "  Strings: " << (chunk.size / 36) << " entries\n";
                break;
            default:
                std::cout << "  0x" << std::hex << chunk.magic << ": " << chunk.size << " bytes\n";
        }
    }

    std::cout << "\nTotal: " << totalEntries << " entries, "
              << std::fixed << std::setprecision(2)
              << (totalSize / (1024.0 * 1024.0)) << " MB\n";

    return 0;
}
