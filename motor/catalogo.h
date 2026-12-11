// Alglen - catalogo de frases (fuente unica para parser, autocompletado, manual) (CONTRATO)
#pragma once
#include <string>
#include <vector>

namespace alglen {

// patron: texto con
//   [opcional]     parte que puede omitirse
//   a|b|c          sinonimos (alternativas) dentro de un grupo, p.ej. (pedir|leer|preguntar)
//   {valor}        una expresion; {variable} un nombre; {texto} una cadena entre comillas;
//   {bloque}       indica que debajo va un bloque con sangria
// categoria: "Entrada y salida", "Variables", "Operaciones", "Decisiones", "Bucles",
//            "Listas", "Funciones", "Otros"
struct Plantilla {
    std::string id;           // unico, p.ej. "leer"
    std::string patron;
    std::string categoria;
    std::string descripcion;  // una frase en espanol
    std::string ejemplo;      // una linea que el parser DEBE aceptar tal cual
};

const std::vector<Plantilla>& catalogo();

}  // namespace alglen
