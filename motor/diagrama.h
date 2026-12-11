// Alglen - diagrama de flujo (CONTRATO; implementacion en diagrama.cpp: Task 4)
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "ast.h"

namespace alglen {

struct Figura {
    enum class Tipo { Inicio, Fin, Proceso, EntradaSalida, Decision, Subproceso, Conector };
    Tipo tipo = Tipo::Proceso;
    std::string texto;
    int linea = 0;            // linea fuente (0 para Inicio/Fin/Conector)
    double x = 0, y = 0;      // centro
    double w = 0, h = 0;
};

struct Flecha {
    int desde = 0, hasta = 0;                       // indices en Diagrama::figuras
    std::string etiqueta;                           // "Si", "No" o ""
    std::vector<std::pair<double, double>> puntos;  // polilinea ortogonal, incluye extremos
};

struct Diagrama {
    std::vector<Figura> figuras;     // figuras[0] siempre es Inicio
    std::vector<Flecha> flechas;
    double ancho = 0, alto = 0;
    std::string titulo;
};

// Un diagrama por el programa principal; las funciones aparecen como diagramas aparte en
// subDiagramas() (uno por funcion, con titulo = nombre de la funcion).
Diagrama construirDiagrama(const Programa& p);
std::vector<Diagrama> subDiagramas(const Programa& p);

// SVG autocontenido (UTF-8, texto escapado). Coordenadas = las del Diagrama.
std::string diagramaASVG(const Diagrama& d);

}  // namespace alglen
