// Alglen - errores y avisos con numero de linea (CONTRATO COMPARTIDO)
#pragma once
#include <string>

namespace alglen {

struct Diagnostico {
    int linea = 0;            // 1-based; 0 = sin linea
    std::string mensaje;      // en espanol, claro y sin jerga
    std::string sugerencia;   // frase parecida del catalogo, o ""
    bool esError = true;      // false = aviso
};

}  // namespace alglen
