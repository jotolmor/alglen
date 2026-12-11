// Alglen UI - logica pura de busqueda de texto (UTF-16): mayusculas/minusculas con tildes y enie, palabra completa
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace ui {

struct OpcionesBusqueda {
    bool mayusculas = false;   // true = distinguir mayusculas de minusculas
    bool palabra = false;      // true = solo palabras completas
};

// Minuscula de un caracter (Unicode: "Ñ" -> "ñ", "Á" -> "á"). Las tildes se conservan: "a" no es "á".
wchar_t plegarCaracter(wchar_t c);

// ¿Hay una coincidencia de q en t empezando en i?
bool coincideEn(const std::wstring& t, size_t i, const std::wstring& q, const OpcionesBusqueda& op);

// Primera coincidencia que empieza en pos o despues; -1 si no hay.
int buscarDesde(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op, int pos);
// Ultima coincidencia que termina en pos o antes; -1 si no hay.
int buscarAntes(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op, int pos);
// Todas las coincidencias sin solaparse: pares (inicio, fin).
std::vector<std::pair<int, int>> todasLasCoincidencias(const std::wstring& t, const std::wstring& q, const OpcionesBusqueda& op);

}  // namespace ui
