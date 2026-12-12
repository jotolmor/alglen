// Alglen UI - dialogos: abrir/guardar, preguntas, ventana de codigo exportado, catalogo de frases
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "comun.h"

namespace ui {

bool dialogoAbrir(HWND padre, std::wstring& ruta);
// (v0.8) Cuadro Abrir con seleccion multiple (OFN_ALLOWMULTISELECT): rellena las rutas completas, en el orden del cuadro.
bool dialogoAbrirVarios(HWND padre, std::vector<std::wstring>& rutas);
// Interpreta el buffer de OFN_ALLOWMULTISELECT + OFN_EXPLORER: "ruta completa NUL NUL" (uno) o "carpeta NUL a NUL b NUL NUL" (varios).
std::vector<std::wstring> partirSeleccionMultiple(const wchar_t* buf, size_t capacidad);
// filtro: pares "Descripcion\0*.ext\0" terminados en doble NUL.
bool dialogoGuardar(HWND padre, const wchar_t* titulo, const wchar_t* filtro, const wchar_t* extension,
                    const std::wstring& sugerido, std::wstring& ruta);

enum class RespuestaGuardar { Guardar, NoGuardar, Cancelar };
RespuestaGuardar preguntarGuardar(HWND padre, const std::wstring& nombre);

void mensaje(HWND padre, const std::wstring& titulo, const std::wstring& texto, bool error = false);
// Pregunta Si / No (cuadro propio en el tema oscuro, MessageBox en el claro). true = Si.
bool preguntarSiNo(HWND padre, const std::wstring& titulo, const std::wstring& texto, bool defectoNo = false);

// Ventana (no modal) con el codigo y botones Copiar / Guardar.
void mostrarCodigo(HWND padre, const std::wstring& titulo, const std::string& codigo, const wchar_t* extension,
                   const std::wstring& nombreSugerido);

// Ventana con todas las frases del catalogo; "insertar" recibe el ejemplo elegido.
void mostrarFrases(HWND padre, std::function<void(const std::string&)> insertar);

void mostrarAcercaDe(HWND padre);

bool copiarAlPortapapeles(HWND dueno, const std::wstring& texto);

void registrarClasesDialogos();

}  // namespace ui
