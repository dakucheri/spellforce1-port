---
name: gles3-sdl2-android
description: Правила написания кроссплатформенного рендера на SDL2 + OpenGL ES 3.0, сборки CMake под Linux и Android NDK и обработки жизненного цикла Android.
---
# Стек SDL2 + OpenGL ES 3.0 + Android NDK

1. **Контекст OpenGL ES 3.0:** всегда запрашивать `SDL_GL_CONTEXT_PROFILE_ES`, major `3`, minor `0` — как на Android, так и на Linux (через Mesa EGL/GLES), чтобы исключить расхождения драйверов.
2. **Шейдеры:** строго `#version 300 es` с явным указанием `precision mediump float;` (или `highp float;` для позиций и матриц). Запрещены функции desktop OpenGL (`glBegin`, fixed-function pipeline).
3. **Батчинг:** объединять однотипные меши и UI-спрайты в инстансинг / общие VBO, чтобы минимизировать количество draw calls на мобильных GPU.
4. **Android Lifecycle & Storage:**
   - Обрабатывать события `SDL_APP_WILLENTERBACKGROUND` и `SDL_APP_DIDENTERFOREGROUND` (пауза звука, сохранение состояния).
   - Игровые архивы (`.pak`, `.cff`) читать с внешнего хранилища (`SDL_AndroidGetExternalStoragePath()`), а не упаковывать гигабайты в APK.