// Alglen UI - panel del diagrama de flujo (GDI+, zoom con Ctrl+rueda, arrastrar para desplazar)
#pragma once
#include <string>
#include <vector>

#include "comun.h"
#include "dibujo_diagrama.h"

namespace ui {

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
    void aplicarTema();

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
    double zoom_ = 1.0;
    double offX_ = 0, offY_ = 0;   // posicion (px de pantalla) del origen del compuesto
    bool autoAjuste_ = true;
    bool arrastrando_ = false;
    POINT ultimo_ = {0, 0};
};

}  // namespace ui
