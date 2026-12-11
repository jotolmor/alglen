// Alglen - entrada/salida abstracta para el interprete (CONTRATO COMPARTIDO)
#pragma once
#include <string>

namespace alglen {

struct EntradaSalida {
    virtual ~EntradaSalida() = default;
    // Muestra la pregunta (si no esta vacia) y obtiene una linea del usuario.
    // Devuelve false si no hay mas entrada (fin de datos / cancelado).
    virtual bool leer(const std::string& pregunta, std::string& respuesta) = 0;
    // Escribe una linea completa de salida (sin salto final).
    virtual void escribir(const std::string& texto) = 0;
};

}  // namespace alglen
