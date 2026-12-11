// Alglen - exportadores (CONTRATO; implementacion en exportar.cpp: Task 5)
#pragma once
#include <string>

#include "ast.h"

namespace alglen {

// Devuelven codigo fuente completo y compilable/ejecutable. Comentan cada instruccion con
// su frase original (Nodo::textoOriginal).
std::string exportarCpp(const Programa& p);      // C++17, usa <iostream>, <vector>, <string>, <cmath>
std::string exportarPython(const Programa& p);   // Python 3

}  // namespace alglen
