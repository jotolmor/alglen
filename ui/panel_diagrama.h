// Alglen UI - panel del diagrama de flujo (GDI+, zoom con Ctrl+rueda, arrastrar para desplazar, seleccion de figuras)
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "comun.h"
#include "dibujo_diagrama.h"

namespace ui {

// Lo que hay bajo un punto del panel (el hit-test se hace en coordenadas del diagrama: vale con cualquier zoom/desplazamiento).
struct GolpeDiagrama {
    enum class Tipo { Nada, Figura, Flecha } tipo = Tipo::Nada;
    int diagrama = -1;   // indice del diagrama dentro del compuesto (0 = principal)
    int indice = -1;     // indice de la figura o de la flecha en ese diagrama
    int linea = 0;       // linea fuente de la figura (solo Tipo::Figura con linea > 0 es seleccionable)
};

class PanelDiagrama {
public:
    static void registrarClase();
    HWND crear(HWND padre, int id);
    HWND hwnd() const { return hwnd_; }

    void poner(const alglen::Diagrama& principal, const std::vector<alglen::Diagrama>& subs);
    void resaltarLinea(int linea);   // 0 = ninguna; desplaza la vista para mostrar la figura
    void acercar();
    void alejar();
    void ajustar();
    double zoom() const { return zoom_; }
    bool exportarPNG(const std::wstring& ruta) const;
    bool hayDiagrama() const { return !comp_.vacio(); }
    int lineaResaltada() const { return linea_; }   // linea marcada ahora (0 = ninguna)
    int lineaSuave() const { return suave_; }
    void aplicarTema();

    // --- seleccion (v0.4) ---
    // Selecciona todas las figuras con esa linea (0 = deseleccionar). Devuelve false (y deja 0) si no hay ninguna figura asi.
    bool seleccionarLinea(int linea);
    int lineaSeleccionada() const { return sel_; }
    void ponerLineaSuave(int linea);   // contorno tenue de la linea donde esta el cursor del editor
    GolpeDiagrama golpe(int x, int y) const;                 // (x, y) en pixeles del cliente
    bool puntoDeFigura(int linea, int& x, int& y) const;     // centro de pantalla de la figura de esa linea
    bool hayFiguraDeLinea(int linea) const;
    const Compuesto& compuesto() const { return comp_; }
    double desplazamientoX() const { return offX_; }
    double desplazamientoY() const { return offY_; }
    void desplazarA(double ox, double oy);                   // para pruebas / restaurar la vista

    // Eventos para la ventana (se llaman sincronamente desde los mensajes del raton / teclado)
    std::function<void(const GolpeDiagrama&)> alClic;        // clic izquierdo sin arrastre
    std::function<void(const GolpeDiagrama&)> alDobleClic;   // doble clic (si no hay figura el panel hace "ajustar")
    std::function<void(const GolpeDiagrama&, POINT)> alMenu; // clic derecho / tecla de menu (POINT en pantalla)
    std::function<bool(UINT)> alTecla;                       // F2, Intro, Supr, Esc...: true = ya tratada

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT msg(UINT, WPARAM, LPARAM);
    void pintar();
    void zoomEn(double nuevo, int cx, int cy);
    void limitar();
    void avisarZoom();

    HWND hwnd_ = nullptr;
    Compuesto comp_;
    int linea_ = 0;
    int sel_ = 0;
    int suave_ = 0;
    double zoom_ = 1.0;
    double offX_ = 0, offY_ = 0;   // posicion (px de pantalla) del origen del compuesto
    bool autoAjuste_ = true;
    bool arrastrando_ = false;
    bool movido_ = false;
    bool botonIzq_ = false;
    POINT ultimo_ = {0, 0};
    POINT inicio_ = {0, 0};
};

}  // namespace ui
