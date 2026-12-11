#include "busqueda.h"

#include <windows.h>

#include <algorithm>

namespace ui {

wchar_t plegarCaracter(wchar_t c) {
    // CharLowerW con un valor de 16 bits (palabra alta a cero) convierte un solo caracter
    return (wchar_t)(UINT_PTR)CharLowerW((LPWSTR)(UINT_PTR)c);
}

static bool esDePalabra(wchar_t c) { return c == L'_' || IsCharAlphaNumericW(c) != 0; }

bool coincideEn(const std::wstring& t, size_t i, const std::wstring& q, const OpcionesBusqueda& op) {
    if (q.empty() || i + q.size() > t.size()) return false;
    for (size_t k = 0; k < q.size(); ++k) {
        wchar_t a = t[i + k], b = q[k];
        if (a == b) continue;
        if (op.mayusculas || plegarCaracter(a) != plegarCaracter(b)) return false;
    }
    if (op.palabra) {
        if (esDePalabra(q.front()) && i > 0 && esDePalabra(t[i - 1])) return false;
        size_t fin = i + q.size();
        if (esDePalabra(q.back()) && fin < t.size() && esDePalabra(t[fin])) return false;
    }
    return true;
}

int buscarDesde(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op, int pos) {
    if (q.empty() || q.size() > t.size()) return -1;
    if (pos < 0) pos = 0;
    for (size_t i = (size_t)pos; i + q.size() <= t.size(); ++i)
        if (coincideEn(t, i, q, op)) return (int)i;
    return -1;
}

int buscarAntes(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op, int pos) {
    if (q.empty() || q.size() > t.size()) return -1;
    long ultimo = (long)std::min<size_t>((size_t)std::max(pos, 0), t.size()) - (long)q.size();
    for (long i = ultimo; i >= 0; --i)
        if (coincideEn(t, (size_t)i, q, op)) return (int)i;
    return -1;
}

std::vector<std::pair<int, int>> todasLasCoincidencias(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op) {
    std::vector<std::pair<int, int>> r;
    int pos = 0;
    while (true) {
        int i = buscarDesde(t, q, op, pos);
        if (i < 0) break;
        r.emplace_back(i, i + (int)q.size());
        pos = i + (int)q.size();
    }
    return r;
}

}  // namespace ui
