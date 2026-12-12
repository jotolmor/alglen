// Alglen UI - tema oscuro de Windows (v0.6): barra de titulo, menus, controles estandar, cuadros de mensaje.
// Sin librerias externas: dwmapi.dll y uxtheme.dll se cargan en tiempo de ejecucion (si faltan, solo se pierde esa mejora).
// Principio: el tema claro NO se toca (todo lo que aqui se dibuja a mano solo actua con tema().oscuro).
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "comun.h"

namespace ui {

// ---------------------------------------------------------------- Windows (tema_win.cpp)

// Barra de titulo oscura (DWM), modo oscuro de uxtheme y colores de titulo de Windows 11, segun tema().oscuro.
void temaVentanaSuperior(HWND h);
// Estilo "DarkMode_Explorer" (barras de desplazamiento, seleccion de listas...) o el predeterminado, segun el tema.
void temaVisual(HWND h);
// Globos de ayuda (tooltips): colores propios en oscuro, tema del sistema en claro.
void temaTooltip(HWND tooltip);
// ListView: colores, cabecera oscura (subclase), cuadricula. propio = usar los colores del tema tambien en claro.
void temaLista(HWND lv, bool propio);
// Barra de estado: pintado propio en oscuro (subclase; en claro la dibuja el sistema).
void temaBarraEstado(HWND estado);
// Borde (el WS_EX_CLIENTEDGE) pintado con dos colores (anillo exterior / interior); lo llaman los paneles propios desde WM_NCPAINT.
void temaBordeNC(HWND h, COLORREF externo, COLORREF interno);
// Recorre los hijos de "raiz" y les pone el tema segun su clase (botones, casillas, campos, listas, richedit...).
// Es idempotente: se puede llamar al crear y otra vez al cambiar de tema.
void temaHijos(HWND raiz);
// Mensajes WM_CTLCOLOR* de un dialogo propio. Devuelve true (y res = pincel) solo con tema oscuro.
bool temaCtlColor(UINT m, WPARAM w, LPARAM l, LRESULT& res);
// WM_ERASEBKGND de un dialogo propio: true si lo ha pintado (tema oscuro).
bool temaFondoDialogo(HWND h, HDC dc);
// Ventanas propias (Buscar, Frases, Codigo...): se registran para volver a aplicarles el tema cuando cambia.
void temaRegistrar(HWND h);
void temaReaplicarTodas();
// Pincel de color (cacheado; no se destruye).
HBRUSH temaPincel(COLORREF c);
// "Seguir el tema de Windows": true si Windows esta en modo oscuro para aplicaciones (solo LEE el registro).
bool windowsPrefiereOscuro();

// Gancho de las pruebas: se llama con el HWND de cada dialogo modal propio justo despues de mostrarlo.
extern std::function<void(HWND)> g_alMostrarModal;
extern bool g_temaSeguirWindows;   // primer arranque sin tema guardado: usa el de Windows (la autoprueba lo desactiva)

// ---------------------------------------------------------------- menus (tema_menu.cpp)

// En tema oscuro convierte los elementos del arbol de menus a "dibujados por el programa" (y les pone fondo oscuro).
// En claro no hace nada. Se llama al construir un menu, antes de usarlo.
void menuTemaPreparar(HMENU m, bool esBarra = false);
// Libera los datos asociados a los elementos y destruye el menu.
void menuTemaDestruir(HMENU m);
// Mensajes de menu de la ventana principal: WM_MEASUREITEM / WM_DRAWITEM (de menu), WM_MENUCHAR, WM_UAHDRAWMENU, WM_UAHDRAWMENUITEM.
bool menuTemaMensaje(HWND h, UINT m, WPARAM w, LPARAM l, LRESULT& res);
// Linea fina bajo la barra de menu (tras WM_NCPAINT / WM_NCACTIVATE).
void menuTemaLineaBarra(HWND h);

// ---------------------------------------------------------------- cuadros de mensaje (tema_cuadro.cpp)

enum class IconoCuadro { Ninguno, Info, Aviso, Error, Pregunta };
struct BotonCuadro {
    int id;
    const wchar_t* texto;
};
// Cuadro modal con el tema oscuro (en claro se usan los del sistema). Devuelve el id del boton pulsado;
// con Esc o la X devuelve "cancelar" (si es 0, el id del ultimo boton).
// "instruccion" es la frase principal en negrita (opcional); "texto" el detalle.
int cuadroTema(HWND padre, const std::wstring& titulo, const std::wstring& instruccion, const std::wstring& texto, IconoCuadro icono,
               const std::vector<BotonCuadro>& botones, int defecto, int cancelar);

}  // namespace ui
