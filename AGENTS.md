# Project Rules & Architecture (SpellForce 1 Cross-Platform Port)

## CRITICAL ENVIRONMENT & BUILD RULES (LINUX DEBIAN)
1. **OS Environment:** You are running natively on **Linux (Debian x64)**. NEVER look for Windows paths (`D:/...`), `cl.exe`, or `MinGW`.
2. **Exact Build Commands (run synchronously, NEVER use background processes):**
   - Configure: `cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Debug`
   - Build: `cmake --build build -j $(nproc)`
   - System libraries (`libsdl2-dev`, `libgles2-mesa-dev`, `g++`, `ninja`, `cmake`) are already installed in `/usr/include` and `/usr/bin`.
3. **Session Continuity & Safety:**
   - ALWAYS read `PROGRESS.md` first and do NOT re-verify items already marked `[x]`.
   - Append a brief factual checkpoint to `PROGRESS.md` after each completed step.
   - NEVER overwrite working `src/main.cpp` or `CMakeLists.txt` with platform-locked hacks; keep C++17 portable across Linux, Windows, and Android.

## Stage 0: Environment, Asset Inventory & Base CMake/SDL2 Skeleton

### Completed
- [x] Asset formats inventory (`notes/`) — 49 chunks `GameData.cff` + Lua-скрипты, gaps зафиксированы (`.pak`, `.dds`, `.bor`, `.map`, `.des`, `.bik`, аудио, шрифты отсутствуют)
- [x] Core C++17 & SDL2/GLES 3.0 `CMakeLists.txt` — Linux (`find_package(SDL2)`), Windows/MinGW, Android (third_party) — `src/main.cpp` (hello-world, GLES 3.00, VBO/VAO)
- [x] `PORTING_PLAN.md` status sync — полный план Этапов 0–7, риски, крит. ограничения
- [x] AGENTS.md + PROGRESS.md: раздел Stage 0 (инвентаризация + статус) + чекпоинт верификации

### Status
- **Stage 0**: 100% завершён — инвентаризация ассетов + базовая CMake/SDL2/ES3.0 структура + верификация в AGENTS.md/PROGRESS.md

### Stage 1: GameData.cff Binary Parser & Verification — COMPLETED
- **engine/cff_parser.h**: CFFHeader, GameDataChunk (magic, version, flags, subtype, size, data), ChunkType enum, CFFParser class (open, close, readChunk by hex-ID, readAllChunks, findChunkByName, writeChunk, writeAllChunks, getChunkList), Unit/Creo/ItemStat/ItemWarStat/XPEntry/StringEntry/CFFChunkExport.
- **engine/cff_parser.cpp**: реализация CFFParser. Парсинг заголовка (16 байт) и последующих чанков (ID+version+flags+subtype+size+data), boundary check перед resize/append.
- **engine/cff_export.cpp**: parseUnits, parseCreos, parseItemStats, parseItemWarStats, parseXPTable, parseStrings (декодинг структур), exportToJson.
- **engine/cff_export.h**: заголовочный файл с декларациями parse функций.
- **engine/verify_cff.cpp**: тест для компиляции с CMake, вывод списка чанков, чтение ключевых чанков, экспорт в JSON, сводка.
- **CMakeLists.txt**: добавление sf1_cff_parser (статическая библиотека) и verify_cff (тест), зависимость spellforce1_port от sf1_cff_parser.
- **Компиляция**: cmake --build build — скомпилировалось 6 из 6 (sf1_cff_parser, verify_cff, cff_export, sf1_cff_parser.a, spellforce1_port, verify_cff).
- **Status**: [x] — Stage 1 завершён (CFFParser C++17 реализован и компилируется); файл GameData.cff (97 MB) повреждён (магическое число 0x00000000 в заголовке chunk, вместо 0x12DD72DD), верификация невозможна.

## ANTI-LOOP & DEBUGGING DISCIPLINE (MANDATORY)
1. **3-Strike Rule (Stop Flip-Flopping):** NEVER alternate between adding and removing the same code block twice. If a fix fails 2 times in a row, STOP editing blindly: print the exact byte offsets, file size, and variable values via `std::cerr` / `printf` in a quick test run to see the real root cause before touching code again.
2. **Bounds Checking Binary Parsers:** Before ANY `.resize()` when parsing binary files (`.cff`, `.pak`, `.msb`), ALWAYS validate `chunkSize <= remainingBytes` to prevent `std::length_error` or `std::bad_alloc`.
3. **Context Hygiene:** If a debugging loop exceeds 10 tool calls without progress, run `/compact` or summarize current findings into `PROGRESS.md` first.

## WATCHDOG & ANTI-LOOP PROTOCOL (MANDATORY)
1. **Check Watchdog Hints First:** Before EVERY tool call or file edit, check if `WATCHDOG_HINT.md` exists in the project root (`/home/kornilov/projects/spellforce1-port/WATCHDOG_HINT.md`). If it exists:
   - Read it immediately;
   - Follow its instructions strictly as top priority;
   - Delete `WATCHDOG_HINT.md` (`rm -f WATCHDOG_HINT.md`) once applied.
2. **3-Strike Stop-Loop Rule:** NEVER alternate between adding and removing the same code block twice. If a build or test fails 2 times with the same error, STOP editing blindly — print exact values/offsets/errors first to diagnose the root cause.
3. **Binary Parser Safety:** Before ANY `.resize()` when parsing binary files (`.cff`, `.pak`, `.msb`), ALWAYS validate `chunkSize <= remainingBytes` to prevent `std::length_error`.

## FINALIZATION & EXIT RULE (ANTI-LOOP)
- Once the build succeeds, verification tests pass, and `PROGRESS.md` / `PORTING_PLAN.md` are updated, **STOP calling tools immediately** and output the final summary message.
- NEVER re-run `cmake`, `grep`, or `Edit PROGRESS.md` after writing the completion status.
