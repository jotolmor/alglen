// Alglen UI - editor de texto: RichEdit + numeracion de lineas + resaltado + autocompletado
#pragma once
#include <map>
#include <string>
#include <vector>

#include "../motor/diagnostico.h"
#include "../motor/edicion.h"
#include "busqueda.h"
#include "comun.h"

namespace ui {

class Editor {
public:
    static void registrarClases();
    HWND crear(HWND padre, int id);
    HWND hwnd() const { return cont_; }
    HWND edicion() const { return ed_; }

    std::string texto() const;                  // UTF-8, saltos "\n"
    // Acepta \n o \r\n. colorear=false (pestanas ocultas al restaurar la sesion) aplaza el coloreado hasta asegurarColor().
    void ponerTexto(const std::string& utf8, bool colorear = true);
    void asegurarColor() { if (colorPendiente_) repintar(); }   // al mostrar el editor
    bool modificado() const { return sucio_; }
    void marcarLimpio() { sucio_ = false; }
    void marcarModificado() { sucio_ = true; }   // p. ej. un borrador restaurado: todavia no esta guardado en ningun archivo
    // Sesion (v0.5): cursor (linea y columna desde 1, acotados) y primera linea visible (desde 0).
    void ponerCursor(int linea, int columna);
    int primeraLineaVisible() const;
    void ponerPrimeraLinea(int indice);

    void aplicarTema();
    void aplicarFuente();
    void marcarErrores(const std::vector<alglen::Diagnostico>& d);
    // Mensaje (con sugerencia) del primer error de esa linea, o "".
    std::wstring mensajeDeLinea(int linea) const;
    void marcarLineaActual(int linea);          // 0 = ninguna; la lleva a la vista
    int lineaMarcada() const { return lineaEjec_; }   // linea resaltada por la ejecucion (0 = ninguna)
    void posicion(int& linea, int& columna) const;
    void irALinea(int linea);
    void insertarTexto(const std::wstring& t);  // en el cursor (reemplaza la seleccion)
    // Aplica un Edit del motor (offsets sobre texto() tal como estaba) con UNA sola operacion de deshacer.
    void aplicarEdit(const std::string& textoActual, const alglen::Edit& e);

    void deshacer();
    void rehacer();
    void cortar();
    void copiar();
    void pegar();
    void seleccionarTodo();
    // --- buscar y reemplazar (la seleccion del editor es la coincidencia actual) ---
    std::wstring seleccion() const;             // texto seleccionado ("" si no hay)
    // Cuenta las coincidencias; "actual" = n.o (desde 1) de la que esta seleccionada, 0 si ninguna.
    int contarCoincidencias(const std::wstring& q, const OpcionesBusqueda& op, int* actual = nullptr) const;
    // Selecciona la siguiente/anterior coincidencia (dando la vuelta al llegar al final/principio) y la
    // hace visible. incluirSeleccion: parte del inicio de la seleccion (busqueda mientras se escribe).
    bool buscar(const std::wstring& q, const OpcionesBusqueda& op, bool atras, bool incluirSeleccion, bool* dioVuelta = nullptr);
    // Si la seleccion es una coincidencia la sustituye por r (true); si no, no hace nada.
    bool reemplazarActual(const std::wstring& q, const std::wstring& r, const OpcionesBusqueda& op);
    // Sustituye todas las coincidencias en UNA sola operacion de deshacer. Devuelve cuantas.
    int reemplazarTodo(const std::wstring& q, const std::wstring& r, const OpcionesBusqueda& op);

    void autocompletar();   // Ctrl+Espacio
    bool popupVisible() const;
    void cerrarLista() { cerrarPopup(); }   // al cambiar de pestana
    HWND popup() const { return popup_; }

    // internos (usados por los procedimientos de ventana)
    static LRESULT CALLBACK procContenedor(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK procGutter(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK subEdicion(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    static const UINT kMensajeAceptar = WM_APP + 77;   // doble clic en la lista de sugerencias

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
    void mostrarLinea(int linea);          // desplaza lo justo para que la linea (desde 1) sea visible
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
    bool colorPendiente_ = false;
    bool repintando_ = false;
    bool cargando_ = false;
    int anchoGutter_ = 0;
    int lineaEjec_ = 0;
    int lineasPrevias_ = 0;
    std::map<int, std::wstring> errores_;
    // popup
    std::vector<std::wstring> itemsInsertar_;
    int popupIniLinea_ = 0;
    bool popupDebajo_ = false;             // lo elegido va en una linea nueva
};

}  // namespace ui
