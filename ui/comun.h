// Alglen UI - cabecera comun: Windows/GDI+, tema, DPI y mensajes internos
#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
using std::max;  // gdiplus.h de MinGW usa min/max sin calificar
using std::min;

#include <windows.h>
#include <commctrl.h>
#include <richedit.h>
#include <gdiplus.h>

#include <string>
#include <vector>

#include "ids.h"
#include "utf8.h"

// Mensajes internos (ventana principal)
#define WM_APP_EJEC    (WM_APP + 1)  // el hilo de ejecucion tiene novedades
#define WM_APP_CAMBIO  (WM_APP + 2)  // el texto de un editor cambio: wParam = HWND del contenedor de ese editor
#define WM_APP_POS     (WM_APP + 3)  // el cursor se movio: wParam = HWND del contenedor del editor
#define WM_APP_ZOOM    (WM_APP + 4)  // el zoom del diagrama cambio
#define WM_APP_PESTANA (WM_APP + 6)  // la barra de pestanas avisa a la ventana (wParam = PEST_*, ver pestanas.h)
#define WM_APP_TEMA    (WM_APP + 7)  // el tema cambio: las ventanas propias registradas (temaRegistrar) reaplican sus colores
#define WM_APP_ABRIR   (WM_APP + 5)  // se solto un archivo sobre un control: lParam = std::wstring* (con new; lo libera quien recibe)

// Instancia unica: un Alglen recien lanzado con archivos se los pasa al ya abierto con WM_COPYDATA.
// dwData = ALGLEN_COPYDATA_ARCHIVOS; lpData = rutas absolutas UTF-16, cada una terminada en L'\0'.
#define ALGLEN_COPYDATA_ARCHIVOS 0x414C474CUL
#define ALGLEN_CLASE_VENTANA     L"AlglenVentana"

namespace ui {

struct Tema {
    bool oscuro;
    COLORREF fondo, texto;                  // editor y consola
    COLORREF gutterFondo, gutterTexto;
    COLORREF verbo, clave, literal, cadena, numero, comentario;
    COLORREF error, aviso, entrada, info;   // colores de consola / marcas
    COLORREF lineaEjec;                     // fondo de la linea en ejecucion
    COLORREF panelFondo;                    // fondo del diagrama
    COLORREF cabecera, cabeceraTexto;       // franjas de titulo de paneles
    // --- v0.6: paleta completa del tema (en el claro solo la usan los elementos dibujados por el programa) ---
    COLORREF ventana;                       // fondo de la ventana: es lo que se ve entre paneles (divisores)
    COLORREF superficie;                    // barras: menu, botones, pestanas, estado, dialogos
    COLORREF hover, pulsado;                // fondo de un boton con el raton encima / pulsado
    COLORREF borde;                         // lineas de separacion y bordes de paneles y campos
    COLORREF acento, sobreAcento;           // azul de enfoque / texto sobre fondo de acento
    COLORREF tenue;                         // texto secundario (atajos, estado)
    COLORREF deshab;                        // texto deshabilitado (atenuado pero legible)
    COLORREF campo;                         // fondo de los campos de texto de los dialogos
    COLORREF menuFondo, menuSel;            // desplegables: fondo y elemento activo
};

const Tema& tema();
void ponerTemaOscuro(bool oscuro);
COLORREF mezclarColor(COLORREF a, COLORREF b, int pctB);   // mezcla: pctB % de b

// DPI y escala
int dpi();
void ponerDpi(int d);
inline int esc(int px) { return MulDiv(px, dpi(), 96); }

HINSTANCE instancia();
void ponerInstancia(HINSTANCE h);

// Fuentes (se recrean al cambiar el DPI). pt = tamano en puntos.
HFONT fuenteUI();
HFONT fuenteNegrita();
HFONT fuenteMono(int pt);   // Consolas
void recrearFuentes();

// Icono de la aplicacion dibujado con GDI+ (diagrama de flujo en miniatura).
HICON crearIcono(int tam);

// Titulo de panel (franja superior de consola/variables)
void dibujarCabecera(HDC dc, const RECT& r, const wchar_t* texto);

}  // namespace ui
