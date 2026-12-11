// Alglen UI - dibujo de diagramas de flujo con GDI+ (panel y exportacion PNG)
#pragma once
#include <string>
#include <vector>

#include "../motor/diagrama.h"
#include "comun.h"

namespace ui {

// Diagrama principal + diagramas de funciones apilados verticalmente.
struct Compuesto {
    std::vector<alglen::Diagrama> items;
    std::vector<double> ox, oy;   // desplazamiento de cada diagrama
    double ancho = 0, alto = 0;
    bool vacio() const { return items.empty(); }
};

Compuesto componer(const alglen::Diagrama& principal, const std::vector<alglen::Diagrama>& subs);

struct Paleta {
    Gdiplus::Color fondo, borde, texto, flecha, resalte, resalteBorde;
    Gdiplus::Color inicio, proceso, entradaSalida, decision, subproceso, conector;
    Gdiplus::Color seleccion, suave;   // contorno de la figura seleccionada / de la linea del cursor del editor
};
Paleta paletaClara();
Paleta paletaOscura();

// Dibuja todo en coordenadas del Compuesto (el llamador aplica traslacion/escala).
// lineaResaltada > 0 resalta las figuras cuyo Figura::linea coincide.
void dibujarCompuesto(Gdiplus::Graphics& g, const Compuesto& c, const Paleta& p, int lineaResaltada, int lineaSeleccion = 0,
                      int lineaSuave = 0);

// Busca la figura de esa linea; devuelve su centro en coordenadas del Compuesto.
bool centroDeLinea(const Compuesto& c, int linea, double& x, double& y, double& w, double& h);

// Guarda el compuesto completo como PNG (con margen y fondo blanco). escala = 2 -> mas nitido.
bool guardarPNG(const Compuesto& c, const std::wstring& ruta, double escala = 2.0);

}  // namespace ui
