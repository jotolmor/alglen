// Alglen UI - editor de texto: RichEdit + numeracion de lineas + resaltado + autocompletado
#pragma once
#include <map>
#include <string>
#include <vector>

#include "../motor/diagnostico.h"
#include "comun.h"

namespace ui {

class Editor {
public:
    static void registrarClases();
    HWND crear(HWND padre, int id);
    HWND hwnd() const { return cont_; }
    HWND edicion() const { return ed_; }

    std::string texto() const;                  // UTF-8, saltos "\n"
    void ponerTexto(const std::string& utf8);   // acepta \n o \r\n
    bool modificado() const { return sucio_; }
    void marcarLimpio() { sucio_ = false; }

    void aplicarTema();
    void aplicarFuente();
    void marcarErrores(const std::vector<alglen::Diagnostico>& d);
    // Mensaje (con sugerencia) del primer error de esa linea, o "".
    std::wstring mensajeDeLinea(int linea) const;
    void marcarLineaActual(int linea);          // 0 = ninguna; la lleva a la vista
    void posicion(int& linea, int& columna) const;
    void irALinea(int linea);
    void insertarTexto(const std::wstring& t);  // en el cursor (reemplaza la seleccion)

    void deshacer();
    void rehacer();
    void cortar();
    void copiar();
    void pegar();
    void seleccionarTodo();
    void autocompletar();   // Ctrl+Espacio
    bool popupVisible() const;
    HWND popup() const { return popup_; }

    // internos (usados por los procedimientos de ventana)
    static LRESULT CALLBACK procContenedor(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK procGutter(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK subEdicion(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    static LRESULT CALLBACK subLista(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

private:
    LRESULT msgContenedor(UINT, WPARAM, LPARAM);
    LRESULT msgEdicion(HWND, UINT, WPARAM, LPARAM);
    void pintarGutter(HWND g);
    void distribuir();
    int anchoGutterNecesario() const;
    std::wstring textoAncho() const;      // saltos '\r', mismos indices que el RichEdit
    void repintar();                       // colores + marcas (sin tocar texto ni deshacer)
    void programarRepintado();
    void suspenderUndo(bool suspender);
    void formato(int ini, int fin, DWORD mascara, DWORD efectos, COLORREF color, COLORREF fondo = 0,
                 bool ondulado = false);
    void alCambiar();
    void sangriaAutomatica();
    void insertarEspacios();

    // autocompletado
    void abrirPopup(bool forzar);
    void filtrarPopup();
    void cerrarPopup();
    void aceptarPopup();
    bool teclaPopup(WPARAM tecla);
    std::wstring prefijoLinea(int& iniLinea, int& cursor) const;

    HWND cont_ = nullptr, ed_ = nullptr, gutter_ = nullptr, popup_ = nullptr;
    bool sucio_ = false;
    bool repintando_ = false;
    bool cargando_ = false;
    int anchoGutter_ = 0;
    int lineaEjec_ = 0;
    int lineasPrevias_ = 0;
    std::map<int, std::wstring> errores_;
    // popup
    std::vector<std::wstring> itemsInsertar_;
    int popupIniLinea_ = 0;
};

}  // namespace ui
