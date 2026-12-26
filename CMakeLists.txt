# ============================================================================
# SpellForce 1 — ре-имплементация движка (Linux x86_64 + Android ARM64)
#
#   Стек: C++17, SDL2, OpenGL ES 3.0 (строгий минимум — без fallback на 2.0)
#   Сборка: CMake, единое tree для Linux/Android/Windows(MinGW)
# ============================================================================

cmake_minimum_required(VERSION 3.16)
project(spellforce1_port LANGUAGES CXX)

add_executable(spellforce1_port src/main.cpp)

# Engine: test для верификации парсера GameData.cff
add_executable(verify_cff engine/verify_cff.cpp)
target_include_directories(verify_cff PRIVATE ${CMAKE_SOURCE_DIR}/engine)
target_link_libraries(verify_cff PRIVATE sf1_cff_parser)

# Engine: библиотечный код (парсер) — отдельная библиотека для тестов
add_library(sf1_cff_parser STATIC
    engine/cff_parser.cpp
    engine/cff_export.cpp
)
target_include_directories(sf1_cff_parser PUBLIC ${CMAKE_SOURCE_DIR}/engine)
target_link_libraries(spellforce1_port PRIVATE sf1_cff_parser)


# ----------------------------------------------------------------------------
# OpenGL ES 3.0 (строгий минимум)
#   * SDL2: find_package(SDL2) — Linux/Android (vcpkg/NDK)
#   * Windows (MSVC): SDL_opengl.h + SDL2main.h из third_party
#   * OpenGL ES 3.0: SDL_opengl3.h — если отсутствует в include, используем SDL2 opengl
#   * Графика: VAO/VBO, GLSL ES 3.00, батчинг draw calls
# ----------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(WIN32 AND NOT MSVC)
    set(SDL2_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/include")
    set(SDL2_LIBRARY "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/lib/libSDL2.a")
    set(SDL2_DLL "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/bin/SDL2.dll")
else()
    find_package(SDL2 REQUIRED)
endif()

# Windows (MSVC): явные пути и библиотека SDL2 (third_party)
if(WIN32 AND MSVC)
    set(SDL2_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/include")
    set(SDL2main_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/include")
    set(SDL2_LIBRARY "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/lib/libSDL2.lib")
    set(SDL2_DLL "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/bin/SDL2.dll")

    # Добавляем путь к SDL2 в CMAKE_CXX_INCLUDE_DIRS для системного компилятора
    set(CMAKE_CXX_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/include")
    set(CMAKE_C_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/include")

    # Всегда добавляем include для SDL2/SDL.h
    target_include_directories(spellforce1_port PRIVATE ${SDL2_INCLUDE_DIR})
    # SDL2main.h для Win32 (если есть в include) — добавляем SDL2main.lib в зависимости
    if(EXISTS "${SDL2main_INCLUDE_DIR}/SDL2main.h")
        target_include_directories(spellforce1_port PRIVATE ${SDL2main_INCLUDE_DIR})
    endif()

    # SDL2main.lib для Win32 — проверяем наличие в lib/
    if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/lib/SDL2main.lib")
        target_link_libraries(spellforce1_port PRIVATE "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/lib/SDL2main.lib")
    endif()

    target_link_libraries(spellforce1_port PRIVATE
        "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/lib/libSDL2.lib"
    )

    # Копируем SDL2.dll рядом с exe (MSVC shared-сборка)
    add_custom_command(TARGET spellforce1_port POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/third_party/x86_64-w64-mingw32/bin/SDL2.dll"
            "$<TARGET_FILE_DIR:spellforce1_port>"
        VERBATIM)
endif()

# Linux/Android: OpenGL ES 3.0 strict
if(NOT WIN32)
    # SDL2: стандартные пути из /usr/include
    find_path(SDL2_INCLUDE_DIR NAMES SDL2/SDL.h PATHS /usr/include/SDL2 /usr/include)
    find_library(SDL2_LIBRARY SDL2 PATHS /usr/lib/x86_64-linux-gnu /usr/lib)
    find_library(GLESv2_LIBRARY GLESv2 PATHS /usr/lib/x86_64-linux-gnu /usr/lib)
    if(NOT SDL2_LIBRARY)
        set(SDL2_LIBRARY "${SDL2_LIBRARY}")
    endif()
    if(NOT GLESv2_LIBRARY)
        set(GLESv2_LIBRARY "${GLESv2_LIBRARY}")
    endif()
    set(SDL2_INCLUDE_DIRS "${SDL2_INCLUDE_DIR}")
    set(SDL2_LIBRARIES "${SDL2_LIBRARY}" "${GLESv2_LIBRARY}" PARENT_SCOPE)
    # GLESv2/gl2.h и GLES3/gl3.h (для ES 3.0)
    if(NOT EXISTS "${SDL2_INCLUDE_DIR}/GLES2/gl2.h")
        find_file(GLES2_GL2_H NAMES GLES2/gl2.h PATHS /usr/include /usr/include/GLES2)
    endif()
    if(NOT EXISTS "${SDL2_INCLUDE_DIR}/GLES3/gl3.h")
        find_file(GLES3_GL3_H NAMES GLES3/gl3.h PATHS /usr/include /usr/include/GLES3)
    endif()
    # GLES3/gl3.h в /usr/include/GLES3/gl3.h
    if(NOT GLES3_GL3_H)
        set(GLES3_GL3_H "/usr/include/GLES3/gl3.h")
    endif()
    message(STATUS "OpenGL ES 3.0: ${CMAKE_SYSTEM_NAME} ${CMAKE_SYSTEM_PROCESSOR} — strict no ES 2.0 fallback")
    find_library(SDL2_LIBRARY SDL2 PATHS /usr/lib/x86_64-linux-gnu /usr/lib)
    find_library(GLESv2_LIBRARY GLESv2 PATHS /usr/lib/x86_64-linux-gnu /usr/lib)
    # GLESv2/gl2.h и GLES3/gl3.h (для ES 3.0)
    target_include_directories(spellforce1_port PRIVATE
        "${SDL2_INCLUDE_DIR}"           # SDL2/SDL.h, SDL2/SDL_opengl.h
        "${SDL2_INCLUDE_DIR}/GLES2"     # GLES2/gl2.h
        "${SDL2_INCLUDE_DIR}/GLES3"     # GLES3/gl3.h
        /usr/include/GLES2               # GLES2/gl2.h
        /usr/include/GLES3               # GLES3/gl3.h
    )
    # Линковка SDL2 и GLESv2 (системные библиотеки)
    target_link_libraries(spellforce1_port PRIVATE "${SDL2_LIBRARY}" "${GLESv2_LIBRARY}")

endif()

message(STATUS "Platform: ${CMAKE_SYSTEM_NAME} (${CMAKE_SYSTEM_PROCESSOR}) — build target: spellforce1_port")
message(STATUS "SDL2: ${SDL2_INCLUDE_DIRS}")
