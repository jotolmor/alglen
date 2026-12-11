// Alglen - analizador (CONTRATO; implementacion en parser.cpp/lexer.cpp: Task 2)
#pragma once
#include <string>
#include <vector>

#include "ast.h"
#include "diagnostico.h"

namespace alglen {

// Analiza el texto fuente (UTF-8; tolera BOM, CRLF, tabs). Nunca lanza excepciones:
// los problemas se agregan a diag. Si hay errores, el Programa devuelto contiene lo que
// se pudo analizar.
Programa parsear(const std::string& fuente, std::vector<Diagnostico>& diag);

// Devuelve la ejemplo/patron del catalogo mas parecido a la frase (distancia de edicion),
// o "" si ninguno se parece razonablemente.
std::string sugerir(const std::string& frase);

}  // namespace alglen
