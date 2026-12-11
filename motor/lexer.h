// Alglen - lexer (uso interno del analizador; no es parte de los contratos compartidos)
#pragma once
#include <string>
#include <vector>

namespace alglen {
namespace analisis {

struct Token {
    enum class Tipo { Palabra, Numero, Cadena, Simbolo, Error };
    Tipo tipo = Tipo::Error;
    std::string texto;   // Palabra: tal cual; Cadena: contenido sin comillas;
                         // Simbolo: simbolo normalizado; Error: mensaje
    std::string clave;   // Palabra: minusculas y sin tildes (n con tilde -> n)
    double num = 0;      // Numero
    int ini = 0;         // desplazamiento (bytes) dentro de LineaFuente::texto
    int fin = 0;
};

struct LineaFuente {
    int numero = 0;      // 1-based
    int sangria = 0;     // columnas (tab = 4)
    std::string texto;   // sin sangria, sin comentario, sin punto final
    std::vector<Token> tokens;
};

// Divide el fuente en lineas utiles (quita BOM, CRLF, comentarios, lineas vacias).
std::vector<LineaFuente> dividirLineas(const std::string& fuente);

std::string aMinusculas(const std::string& s);  // UTF-8, conserva tildes
std::string sinTildes(const std::string& s);    // minusculas + sin tildes (ñ -> n)
int distanciaEdicion(const std::string& a, const std::string& b);

}  // namespace analisis
}  // namespace alglen
