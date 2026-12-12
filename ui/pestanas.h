// Alglen UI - barra de pestanas propia (una sola fila con desplazamiento): una pestana por documento abierto
#pragma once
#include <string>
#include <vector>

#include "comun.h"

namespace ui {

// Codigos del mensaje WM_APP_PESTANA (wParam) que la barra envia a su ventana padre:
//   PEST_SELECCIONAR  lParam = indice de la pestana pulsada (SendMessage, sincrono)
//   PEST_MOVER        lParam = MAKELPARAM(desde, hasta): el usuario arrastra una pestana (SendMessage; el padre debe
//                     reordenar sus datos y llamar a BarraPestanas::mover)
//   PEST_CERRAR       lParam = id de la pestana (clic en la x o boton central)   (PostMessage)
//   PEST_NUEVA        lParam = 0 (boton "+" o doble clic en el hueco)             (PostMessage)
//   PEST_MENU         lParam = id de la pestana (boton derecho)                   (PostMessage)
enum { PEST_SELECCIONAR = 1, PEST_MOVER = 2, PEST_CERRAR = 3, PEST_NUEVA = 4, PEST_MENU = 5 };

class BarraPestanas {
public:
    static void registrarClase();
    HWND crear(HWND padre, int idControl);
    HWND hwnd() const { return h_; }
    int altoIdeal() const { return esc(31); }

    // --- modelo (lo gobierna la ventana principal) ---
    void agregar(int id, const std::wstring& titulo, const std::wstring& tooltip, bool modificado);
    void quitar(int indice);
    void limpiar();
    void seleccionar(int indice);
    void ponerTitulo(int indice, const std::wstring& titulo, const std::wstring& tooltip, bool modificado);
    void mover(int desde, int hasta);
    int cantidad() const { return (int)items_.size(); }
    int seleccion() const { return sel_; }
    int idDe(int indice) const { return indice >= 0 && indice < (int)items_.size() ? items_[indice].id : -1; }
    int indiceDeId(int id) const;
    std::wstring titulo(int indice) const { return indice >= 0 && indice < (int)items_.size() ? items_[indice].titulo : L""; }

    void aplicarFuente();
    void aplicarTema();   // repinta y pone los colores de los globos de ayuda

    // --- geometria (coordenadas de cliente; para la autoprueba) ---
    RECT rectPestana(int indice) const;   // visible o no (puede quedar fuera de la zona)
    RECT rectCerrar(int indice) const;
    RECT rectNueva() const;
    bool hayDesbordamiento() const { return desborda_; }
    int desplazamiento() const { return desp_; }

    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);

private:
    struct Item {
        int id = 0;
        std::wstring titulo, tooltip;
        bool modificado = false;
        int ancho = 0;
    };
    enum Zona { Nada, Pestana, Cerrar, Nueva, FlechaIzq, FlechaDer };

    LRESULT msg(UINT, WPARAM, LPARAM);
    void pintar();
    void recalcular();                    // anchos, desbordamiento, desplazamiento valido, tooltips
    void reconstruirTips();
    int anchoDe(const std::wstring& t) const;
    RECT zonaPestanas() const;
    RECT rectFlecha(bool izq) const;
    Zona golpe(int x, int y, int* indice) const;
    int pestanaEnX(int x) const;          // indice de la pestana bajo x (acotado a los extremos)
    void hacerVisible(int indice);
    void desplazar(int delta);
    void avisar(WPARAM codigo, LPARAM dato, bool enviar);

    HWND h_ = nullptr, tips_ = nullptr, padre_ = nullptr;
    std::vector<Item> items_;
    int sel_ = -1;
    int desp_ = 0, total_ = 0;
    bool desborda_ = false;
    int nTips_ = 0;
    // raton
    int sobre_ = -1;
    Zona sobreZona_ = Nada;
    int presionada_ = -1;         // pestana donde se pulso (para x / arrastrar)
    Zona presionadaZona_ = Nada;
    bool arrastrando_ = false;
    int xInicio_ = 0;
    bool siguiendo_ = false;
};

}  // namespace ui
