// Alglen UI - ventana emergente de sugerencias (autocompletado), dibujada a mano en claro y en oscuro.
// No toma el foco: el editor sigue recibiendo las teclas y le dice que elemento seleccionar.
#pragma once
#include <string>
#include <vector>

#include "comun.h"

namespace ui {

struct Sugerencia {
    std::wstring frase;         // lo que se inserta
    std::wstring descripcion;   // se muestra al pie cuando esta seleccionada
    std::wstring categoria;     // etiqueta a la derecha de la fila
};

// "duena" es la ventana principal; al hacer doble clic se le envia "mensajeAceptar" a "avisar".
HWND crearListaSugerencias(HWND duena, HWND avisar, UINT mensajeAceptar);
// Sustituye el contenido y selecciona el primero. "marcados" = letras iniciales de cada frase que coinciden con lo escrito.
void ponerSugerencias(HWND lista, std::vector<Sugerencia> items, int marcados);
// La coloca bajo el punto (pantalla) del cursor, o encima si no cabe, y la muestra.
void colocarSugerencias(HWND lista, POINT cursor, int altoLinea);
int cuentaSugerencias(HWND lista);
int seleccionSugerencia(HWND lista);        // -1 si no hay
void moverSugerencia(HWND lista, int delta);

}  // namespace ui
