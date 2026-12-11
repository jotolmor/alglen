// Alglen UI - tokenizador para el resaltado de sintaxis del editor
#pragma once
#include <string>
#include <vector>

namespace ui {

struct Tramo {
    enum Tipo { Verbo, Clave, Literal, Cadena, Numero, Comentario };
    int ini = 0, fin = 0;   // [ini, fin) en indices del texto completo
    Tipo tipo = Verbo;
};

// El texto usa '\r' o '\n' como separador de lineas. Palabras clave: las que abren las frases del
// catalogo() (verbos) y conectores del lenguaje (entonces, veces, hasta...).
void tokenizar(const std::wstring& texto, std::vector<Tramo>& salida);

// Rangos [ini, fin) de cada linea (sin el separador).
void rangosDeLineas(const std::wstring& texto, std::vector<std::pair<int, int>>& lineas);

}  // namespace ui
