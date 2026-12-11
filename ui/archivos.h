// Alglen UI - lectura/escritura de archivos de texto UTF-8 y utilidades de rutas
#pragma once
#include <string>

namespace ui {

// Lee un archivo; quita el BOM UTF-8; si no es UTF-8 valido lo interpreta como Windows-1252.
// Devuelve el contenido en UTF-8 con saltos "\n".
bool leerArchivoTexto(const std::wstring& ruta, std::string& contenido);
// Escribe UTF-8 sin BOM con saltos "\r\n".
bool escribirArchivoTexto(const std::wstring& ruta, const std::string& contenido);

std::wstring nombreDeArchivo(const std::wstring& ruta);   // "C:\a\b.alg" -> "b.alg"
std::wstring carpetaDelEjecutable();                      // con barra final
bool existeArchivo(const std::wstring& ruta);

}  // namespace ui
