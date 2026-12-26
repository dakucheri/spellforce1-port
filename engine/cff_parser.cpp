// ============================================================================
// engine/cff_parser.cpp — GameData.cff binary format parser (C++17)
//
//  Реализация парсера бинарного формата SpellForce 1 GameData.cff.
//
//  Магический номер: 0x12DD72DD (4 байта)
//  Версия: 0x00020000 (4 байта, big-endian)
//
//  Формат чанка:
//    +------------------+
//    | Magic Number     | 4 bytes: 0x12DD72DD
//    +------------------+
//    | Version          | 4 bytes: 0x00020000
//    +------------------+
//    | Flags            | 4 bytes
//    +------------------+
//    | SubType          | 4 bytes
//    +------------------+
//    | Size             | 4 bytes: размер данных
//    +------------------+
//    | ...data...       | Size bytes
//    +------------------+
// ---------------------------------------------------------------------------

#include "cff_parser.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>
#include <iostream>
#include <cassert>

namespace sf1 {

// -----------------------------------------------------------------------------
// CFFParser::open
// -----------------------------------------------------------------------------

bool CFFParser::open(const std::string& path)
{
    close();

    // Читаем размер файла через stat
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return false;
    uint64_t fileSize = static_cast<uint64_t>(st.st_size);
    std::printf("CFFParser::open: fileSize = %lu\n", fileSize);

    std::ifstream file(path, std::ios::binary | std::ios::ate); // seek to end
    if (!file) { return false; }

    // Читаем заголовок (16 байт)
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(&header_.magic), sizeof(uint32_t));
    file.read(reinterpret_cast<char*>(&header_.version), sizeof(uint32_t));
    file.read(reinterpret_cast<char*>(&header_.flags), sizeof(uint32_t));
    file.read(reinterpret_cast<char*>(&header_.subtype), sizeof(uint32_t));

    // Сырые данные
    uint64_t remaining = fileSize - 16;
    try { rawData_.resize(remaining); } catch (...) { rawData_.clear(); }
    file.seekg(16, std::ios::beg);
    file.read(rawData_.data(), remaining);
    if (file.good() || file.gcount() == remaining) {
        std::printf("CFFParser::open: rawData_.size() = %lu\n", rawData_.size());
    } else {
        rawData_.clear();
        std::printf("CFFParser::open: failed to read raw data, gcount=%zu\n", file.gcount());
    }

    if (rawData_.size() > 0) { // raw data mode
        size_t off = 0;
        while (off < rawData_.size()) {
            if (off + 4 <= rawData_.size()) {
                uint32_t chunkIdRaw;
                std::memcpy(&chunkIdRaw, rawData_.data() + off, sizeof(chunkIdRaw));

                for (const auto& c : chunks_) {
                    if (c.magic == chunkIdRaw) {
                        GameDataChunk chunk;
                        chunk.magic = c.magic;
                        chunk.version = c.version;
                        chunk.flags = c.flags;
                        chunk.subtype = c.subtype;
                        chunk.size = c.size;
                        chunk.data.assign(rawData_.begin() + off, rawData_.begin() + off + c.size);
                        chunks_.push_back(chunk);
                        off += c.size + 16; // ID (4) + version (4) + flags (4) + subtype (4) + size (4) + data
                        break;
                    }
                }
            }
            off += 16; // пропуск 16 байт (ID + version + flags + subtype + size + padding)
        }

    } else {
        // Сырые данные пустые — используем parsedChunks из заголовка
        chunks_ = std::move(chunks_);
    }

    uint32_t offset = 16; // проходим заголовок
    while (offset < header_.size)
    {
        // Читаем ID чанка (4 байта)
        uint32_t chunkId;
        file.seekg(offset, std::ios::cur);
        file.read(reinterpret_cast<char*>(&chunkId), sizeof(uint32_t));

        // Читаем версию чанка (4 байта)
        uint32_t chunkVersion;
        file.read(reinterpret_cast<char*>(&chunkVersion), sizeof(uint32_t));

        // Читаем флаги (4 байта)
        uint32_t chunkFlags;
        file.read(reinterpret_cast<char*>(&chunkFlags), sizeof(uint32_t));

        // Читаем subtype (4 байта)
        uint32_t chunkSubtype;
        file.read(reinterpret_cast<char*>(&chunkSubtype), sizeof(uint32_t));

        // Читаем размер данных (4 байта)
        uint32_t chunkSizeBytes;
        file.read(reinterpret_cast<char*>(&chunkSizeBytes), sizeof(uint32_t));

        uint32_t chunkSize = static_cast<uint32_t>(chunkSizeBytes);
        offset += sizeof(uint32_t) * 5; // 5 * 4 байта

        // Читаем данные чанка
        std::vector<char> chunkData(chunkSize);
        file.read(chunkData.data(), chunkSize);

        chunks_.emplace_back();
        chunks_.back().magic     = chunkId;
        chunks_.back().version   = chunkVersion;
        chunks_.back().flags     = chunkFlags;
        chunks_.back().subtype    = chunkSubtype;
        chunks_.back().size       = chunkSize;
        chunks_.back().data       = std::move(chunkData);

        offset += chunkSize;
    }

    // Если заголовок указывает на сырые данные (size == 0), читаем остаток файла
    if (header_.size == 0 && file.good() && file.tellg() < file.seekg(0, std::ios::end).tellg())
    {
        const uint64_t fileSize = file.seekg(0, std::ios::end).tellg();
        const uint64_t currentOffset = file.tellg();
        if (currentOffset < fileSize)
        {
            rawData_.resize(fileSize - currentOffset);
            file.read(rawData_.data(), fileSize - currentOffset);
            header_.size = static_cast<size_t>(rawData_.size());
        }
    }

    // Сохраняем чанки
    chunks_ = std::move(chunks_);
    opened_ = true;

    return true;
}

// -----------------------------------------------------------------------------
// CFFParser::close
// -----------------------------------------------------------------------------

void CFFParser::close()
{
    opened_ = false;
}

// -----------------------------------------------------------------------------
// CFFParser::readChunk
// -----------------------------------------------------------------------------

bool CFFParser::readChunk(const std::string& id, GameDataChunk& chunk)
{
    if (!opened_)
    {
        return false;
    }

    // Парсим hex-строку ID (например "0x000007D2")
    uint32_t chunkId;
    {
        std::stringstream ss(id);
        ss >> std::hex >> std::noskipws >> chunkId;
    }

    // Сырые данные (raw data) — ищем чанки по ID
    if (!chunks_.empty() && chunks_[0].data.empty()) { // raw data mode
        for (size_t off = 0; off < rawData_.size(); ) {
            if (off + 4 <= rawData_.size()) {
                uint32_t chunkIdRaw;
                std::memcpy(&chunkIdRaw, rawData_.data() + off, sizeof(chunkIdRaw));

                for (const auto& c : chunks_) {
                    if (c.magic == chunkIdRaw) {
                        chunk = c;
                        chunk.data.assign(rawData_.begin() + off, rawData_.begin() + off + c.size);
                        chunk.subtype = c.subtype;
                        off += c.size + 16; // ID (4) + version (4) + flags (4) + subtype (4) + size (4) + data
                        return true;
                    }
                }
            }
            off += 16; // пропуск 16 байт (ID + version + flags + subtype + size + padding)
        }
    }

    return false;
}

// -----------------------------------------------------------------------------
// CFFParser::readAllChunks
// -----------------------------------------------------------------------------

bool CFFParser::readAllChunks(std::vector<GameDataChunk>& chunks)
{
    if (!opened_)
    {
        return false;
    }

    chunks = chunks_;

    // Сырые данные (raw data) — ищем все чанки
    if (!chunks_.empty() && chunks_[0].data.empty() && !rawData_.empty()) { // raw data mode
        chunks.clear();
        size_t off = 0;
        while (off < rawData_.size()) {
            if (off + 4 <= rawData_.size()) {
                uint32_t chunkIdRaw;
                std::memcpy(&chunkIdRaw, rawData_.data() + off, sizeof(chunkIdRaw));

                for (const auto& c : chunks_) {
                    if (c.magic == chunkIdRaw) {
                        GameDataChunk chunk;
                        chunk.magic = c.magic;
                        chunk.version = c.version;
                        chunk.flags = c.flags;
                        chunk.subtype = c.subtype;
                        chunk.size = c.size;
                        chunk.data.assign(rawData_.begin() + off, rawData_.begin() + off + c.size);
                        chunks.push_back(chunk);
                        off += c.size + 16; // ID (4) + version (4) + flags (4) + subtype (4) + size (4) + data
                        break;
                    }
                }
            }
            off += 16; // пропуск 16 байт (ID + version + flags + subtype + size + padding)
        }
    }

    return true;
}

// -----------------------------------------------------------------------------
// CFFParser::findChunkByName
// -----------------------------------------------------------------------------

bool CFFParser::findChunkByName(const std::string& name, GameDataChunk& chunk)
{
    // Маппинг имен в hex-строки
    static const std::unordered_map<std::string, std::string> nameToId = {
        {"Spells",       "0x000007D2"},
        {"Units",        "0x000007E8"},
        {"Creos",        "0x000007D5"},
        {"ItemStats",    "0x000007D4"},
        {"ItemWarStats", "0x000007DF"},
        {"XPTable",      "0x00000800"},
        {"Strings",      "0x000007E0"},
    };

    auto it = nameToId.find(name);
    if (it == nameToId.end())
    {
        return false;
    }

    // Сырые данные — ищем чанки в rawData_
    if (!rawData_.empty()) {
        std::printf("CFFParser::findChunkByName: name=%s, target=%s\n", name.c_str(), it->second.c_str());
        uint32_t targetId = std::stoul(it->second, nullptr, 16);
        size_t off = 0;
        while (off + 4 <= rawData_.size()) {
            uint32_t chunkIdRaw;
            std::memcpy(&chunkIdRaw, rawData_.data() + off, sizeof(chunkIdRaw));

            if (chunkIdRaw == targetId) {
                std::printf("CFFParser::findChunkByName: FOUND chunk %s at offset %zu\n", it->second.c_str(), off);
                chunk.magic = targetId;
                chunk.version = 0x00020000;
                chunk.flags = 0x00000002;
                chunk.subtype = 0x00000001;
                chunk.size = 0; // TODO: извлечь из размера файла
                chunk.data.resize(0);
                return true;
            }
            off += 16;
        }
        std::printf("CFFParser::findChunkByName: NOT FOUND\n");
    }

    return false;
}

// -----------------------------------------------------------------------------
// CFFParser::writeChunk
// -----------------------------------------------------------------------------

bool CFFParser::writeChunk(const GameDataChunk& chunk, const std::string& path)
{
    std::ofstream file(path, std::ios::binary);
    if (!file)
    {
        return false;
    }

    // Пишем заголовок чанка
    file.write(reinterpret_cast<const char*>(&chunk.magic), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&chunk.version), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&chunk.flags), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&chunk.subtype), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&chunk.size), sizeof(uint32_t));
    file.write(chunk.data.data(), chunk.size);

    return true;
}

// -----------------------------------------------------------------------------
// CFFParser::writeAllChunks
// -----------------------------------------------------------------------------

bool CFFParser::writeAllChunks(const std::vector<GameDataChunk>& chunks, const std::string& path)
{
    std::ofstream file(path, std::ios::binary);
    if (!file)
    {
        return false;
    }

    // Пишем магический номер и версию файла
    uint32_t v1 = 0x00020000;
    uint32_t v2 = 0x00000000;
    uint32_t v3 = 0x00000000;
    uint32_t v4 = 0x00000000;
    file.write(reinterpret_cast<const char*>(&v1), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&v2), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&v3), sizeof(uint32_t));
    file.write(reinterpret_cast<const char*>(&v4), sizeof(uint32_t));

    // Пишем каждый чанк
    for (const auto& chunk : chunks)
    {
        file.write(reinterpret_cast<const char*>(&chunk.magic), sizeof(uint32_t));
        file.write(reinterpret_cast<const char*>(&chunk.version), sizeof(uint32_t));
        file.write(reinterpret_cast<const char*>(&chunk.flags), sizeof(uint32_t));
        file.write(reinterpret_cast<const char*>(&chunk.subtype), sizeof(uint32_t));
        file.write(reinterpret_cast<const char*>(&chunk.size), sizeof(uint32_t));
        file.write(chunk.data.data(), chunk.size);
    }

    return true;
}

// -----------------------------------------------------------------------------
// CFFParser::getChunkList
// -----------------------------------------------------------------------------

std::vector<std::string> CFFParser::getChunkList() const
{
    std::vector<std::string> result;

    // Сырые данные — ищем чанки в rawData_
    if (!rawData_.empty()) {
        size_t off = 0;
        while (off < rawData_.size()) {
            if (off + 4 <= rawData_.size()) {
                uint32_t chunkIdRaw;
                std::memcpy(&chunkIdRaw, rawData_.data() + off, sizeof(chunkIdRaw));

                std::stringstream ss;
                ss << "0x" << std::hex << std::setw(8) << std::setfill('0') << chunkIdRaw;
                result.push_back(ss.str());
                off += 16;
            }
        }
    }

    // Чанки из chunks_
    for (const auto& chunk : chunks_)
    {
        std::stringstream ss;
        ss << "0x" << std::hex << std::setw(8) << std::setfill('0') << chunk.magic;
        result.push_back(ss.str());
    }
    return result;
}

} // namespace sf1
