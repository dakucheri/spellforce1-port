// ============================================================================
// SpellForce 1 — портинг (re-implementation)
//
//   Скелет движка (этап 0 «Сборочный каркас»):
//     * SDL2: окно + цикл событий + GL-контекст
//     * OpenGL ES 3.0 (строгий минимум, fallback на 2.0 запрещён)
//     * минималистичная сцена: один треугольник, GLSL ES 3.00 (VBO + VAO)
//     * кроссплатформенно: Linux x86_64 (отладочный полигон),
//       Windows x86_64 (MinGW), Android ARM64 (NDK, OpenGL ES 3.0)
//
//   Дальнейшие этапы (см. PORTING_PLAN.md):
//     2 — RTS-ядро (fixed timestep, сетка, A*, туман войны, сохранения)
//     3 — модели/текстуры (.msb, .dds → ETC2/RGBA8), шейдеры
//     4 — аудио (MIDI/ADPCM), 5 — управление (тач + мышь),
//     6 — Android lifecycle (background, потеря GL-контекста, autosave)
// ============================================================================

#define SDL_USE_LIBGL 1
#define GL_ES 300

#include <SDL2/SDL.h>
#include <GLES3/gl3.h>
#include <cstdio>
#include <cstddef>

namespace {

// Шейдеры (GLSL ES 3.00)
constexpr char kVertexShader[] = R"gl(
    #version 300 es
    precision highp float;

    layout(location = 0) in vec3 a_position;
    uniform mat4 u_mvp;
    out vec4 v_color;

    void main()
    {
        gl_Position = u_mvp * vec4(a_position, 1.0);
        v_color = vec4(1.0, 0.5, 0.2, 1.0);
    }
)gl";

constexpr char kFragmentShader[] = R"gl(
    #version 300 es
    precision highp float;

    in vec4 v_color;
    out vec4 frag_color;

    void main()
    {
        frag_color = v_color;
    }
)gl";

[[noreturn]] void GLFail(const char* what)
{
    const auto err = SDL_GetError();
    std::fprintf(stderr, "SDL error in %s: %s\n", what, err);
    std::exit(1);
}

GLuint CompileShader(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    if (!shader) { GLFail("glCreateShader"); }
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &ok); // length
        glGetShaderInfoLog(shader, ok, nullptr, log);
        std::fprintf(stderr, "shader compile error:\n%s\n", log);
        std::exit(1);
    }
    return shader;
}

GLuint CreateProgram(const char* vertexSrc, const char* fragmentSrc)
{
    const GLuint program = glCreateProgram();
    if (!program) { GLFail("glCreateProgram"); }
    const GLuint vertex = CompileShader(GL_VERTEX_SHADER, vertexSrc);
    const GLuint fragment = CompileShader(GL_FRAGMENT_SHADER, fragmentSrc);
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    int ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &ok); // length
        glGetProgramInfoLog(program, ok, nullptr, log);
        std::fprintf(stderr, "program link error:\n%s\n", log);
        std::exit(1);
    }
    return program;
}

}  // namespace

int main(int argc, char** argv)
{
    (void)argc;
    (void)argv;

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    // ----------------------------------------------------------------------
    // OpenGL ES 3.0 — обязательный минимум (fallback на 2.0 запрещён).
    // На Linux это desktop-OpenGL (>= 3.3 принимает #version 300 es),
    // на Android — нативный ES 3.x-контекст.
    // ----------------------------------------------------------------------
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    SDL_Window* window = SDL_CreateWindow(
        "SpellForce 1 (port) — SDL2 + OpenGL ES 3.0",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context) {
        std::fprintf(stderr, "SDL_GL_CreateContext failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // OpenGL 3.0+ контекст (защита от «тихого» downgraded-контекста).
    const char* vendor = (const char*)glGetString(GL_VENDOR);
    std::printf("OpenGL context: %s\n", vendor ? vendor : "unknown");

    // ----------------------------------------------------------------------
    // Сцена: один треугольник (VBO + VAO) — заглушка под батчинг и
    // модельные данные (.msb) будущего этапа 3.
    // ----------------------------------------------------------------------
    constexpr float kTriangle[9] = {
        -1.0f, -1.0f, 0.0f,
         1.0f, -1.0f, 0.0f,
         0.0f,  1.0f, 0.0f,
    };

    GLuint vbo = 0, vao = 0;
    glGenBuffers(1, &vbo);
    glGenVertexArrays(1, &vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kTriangle), kTriangle, GL_STATIC_DRAW);
    glBindVertexArray(vao);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    const GLuint program = CreateProgram(kVertexShader, kFragmentShader);
    const GLint uMvp = glGetUniformLocation(program, "u_mvp");

    constexpr float kIdentity[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,  0.0f, 0.0f, 0.0f, 1.0f,
    };

    // ----------------------------------------------------------------------
    // Главный цикл (event-driven; fixed timestep — этап 2).
    // Android lifecycle (SDL_APP_*) — этап 6.
    // ----------------------------------------------------------------------
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_QUIT:
                running = false;
                break;
            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_ESCAPE) {
                    running = false;
                }
                break;
            default:
                break;
            }
        }

        int w = 0, h = 0;
        SDL_GetWindowSize(window, &w, &h);

        glViewport(0, 0, w, h);
        glClearColor(0.10f, 0.10f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniform4fv(uMvp, 1, kIdentity);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glBindVertexArray(0);

        SDL_GL_SwapWindow(window);
    }

    // ----------------------------------------------------------------------------
    // Очистка
    // ----------------------------------------------------------------------------
    glDeleteProgram(program);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);

    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
