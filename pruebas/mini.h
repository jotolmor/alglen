// Mini framework de pruebas (sin dependencias)
#pragma once
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace mini {
struct Caso { const char* nombre; std::function<void()> fn; };
inline std::vector<Caso>& casos() { static std::vector<Caso> c; return c; }
inline int& fallos() { static int f = 0; return f; }
struct Registro { Registro(const char* n, std::function<void()> f) { casos().push_back({n, f}); } };
}  // namespace mini

#define MINI_CAT2(a, b) a##b
#define MINI_CAT(a, b) MINI_CAT2(a, b)
#define PRUEBA(nombre) \
    static void MINI_CAT(prueba_, __LINE__)(); \
    static mini::Registro MINI_CAT(reg_, __LINE__)(nombre, MINI_CAT(prueba_, __LINE__)); \
    static void MINI_CAT(prueba_, __LINE__)()

#define ESPERAR(cond) \
    do { if (!(cond)) { ++mini::fallos(); std::printf("    FALLO %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

#define ESPERAR_IGUAL(a, b) \
    do { auto&& _a = (a); auto&& _b = (b); if (!(_a == _b)) { ++mini::fallos(); \
        std::printf("    FALLO %s:%d: %s == %s\n", __FILE__, __LINE__, #a, #b); } } while (0)
