// Alglen - interprete (CONTRATO; implementacion en interprete.cpp: Task 3)
#pragma once
#include <map>
#include <string>

#include "ast.h"
#include "diagnostico.h"
#include "es.h"
#include "valor.h"

namespace alglen {

class Interprete {
public:
    // El Programa y la EntradaSalida deben sobrevivir al interprete.
    Interprete(const Programa& programa, EntradaSalida& es);
    ~Interprete();

    void reiniciar();               // vuelve al principio, borra variables
    bool paso();                    // ejecuta UNA instruccion; false cuando ya termino o hubo error
    void ejecutarTodo();            // paso() hasta terminar (respeta limite_pasos)

    int lineaActual() const;        // linea (1-based) de la PROXIMA instruccion a ejecutar; 0 si termino
    const std::map<std::string, Valor>& variables() const;  // ambito actual
    bool termino() const;
    bool huboError() const;
    const Diagnostico& error() const;

    long limite_pasos = 1000000;    // al superarlo: error "parece un bucle infinito"
    int profundidad_max = 1000;     // recursion: error "recursion demasiado profunda"

private:
    struct Impl;
    Impl* impl_;
};

}  // namespace alglen
