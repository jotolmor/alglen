// Alglen UI - dialogo flotante (no modal) "Buscar y reemplazar" para el editor
#pragma once
#include <functional>
#include <string>

#include "comun.h"
#include "editor.h"

namespace ui {

class Buscador {
public:
    static void registrarClase();
    // dueno = ventana principal; estado = funcion para escribir en la barra de estado.
    void iniciar(HWND dueno, Editor* editor, std::function<void(const std::wstring&)> estado);
    void ponerEditor(Editor* e) { editor_ = e; }   // el editor de la pestana activa (cambia al cambiar de pestana)

    void mostrar(bool conReemplazo);        // Ctrl+F (false) / Ctrl+H (true): precarga la seleccion
    void siguiente(bool atras);             // F3 / Mayus+F3 (abre el dialogo si aun no hay nada que buscar)
    void refrescar();                       // recalcula la etiqueta (el texto del editor pudo cambiar)
    bool procesarTecla(MSG* m);             // teclado del dialogo (Tab, Enter, Esc, F3...); true = consumido
    bool visible() const { return h_ && IsWindowVisible(h_); }
    HWND hwnd() const { return h_; }

    // --- para la autoprueba ---
    void establecer(const std::wstring& buscar, const std::wstring& reemplazo, bool mayusculas, bool palabra);
    void pulsar(int idControl);             // simula un clic en un boton (ID_BUS_*)
    std::wstring etiqueta() const;
    std::wstring termino() const;

    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);

private:
    LRESULT msg(UINT, WPARAM, LPARAM);
    void crear();
    void distribuir();
    void leer();                            // copia los campos a termino_/reemplazo_/op_
    void ponerEtiqueta(const std::wstring& t);
    std::wstring textoResultado(bool dioVuelta);
    void buscarYMostrar(bool atras, bool incluirSeleccion);
    void reemplazarUna();
    void reemplazarTodas();
    void ocultar();

    HWND dueno_ = nullptr, h_ = nullptr;
    HWND etBuscar_ = nullptr, etReemplazo_ = nullptr, chMay_ = nullptr, chPal_ = nullptr, lbl_ = nullptr;
    Editor* editor_ = nullptr;
    std::function<void(const std::wstring&)> estado_;
    std::wstring termino_, reemplazo_;
    OpcionesBusqueda op_;
    bool ajustando_ = false;
};

}  // namespace ui
