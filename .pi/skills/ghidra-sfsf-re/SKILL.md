---
name: ghidra-sfsf-re
description: Сопоставление декомпилированного кода Windows x86 (Ghidra) с C API проекта Spellforce-Spell-Framework (SFSF) для воссоздания игровой логики.
---
# Реверс-инжиниринг и сверка с SFSF

1. **Соглашения о вызовах:** оригинал SpellForce 1 собран MSVC под x86 32-bit. Методы классов используют `__thiscall` (указатель `this` передаётся через регистр `ECX`), системные вызовы — `__stdcall`.
2. **Опора на SFSF:** перед реверсом новой подсистемы (заклинания, юниты, здания, AI, итераторы) проверять заголовки `muddykat-tech/Spellforce-Spell-Framework` (`registrationAPI`, `spellAPI`, `figureAPI`, `buildingAPI`) — там уже зафиксированы смещения полей и сигнатуры структур движка.
3. **Headless-изоляция:** воссоздаваемую игровую логику писать в чистом C++17 без привязки к рендеру и Win32-типам (`DWORD` -> `uint32_t`, `BOOL` -> `bool`).