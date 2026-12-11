// Alglen UI - conversion UTF-8 <-> UTF-16 y utilidades de texto
#pragma once
#include <string>

namespace ui {

std::wstring aAncha(const std::string& utf8);
std::string aUtf8(const std::wstring& ancha);

// Minusculas sin tildes (para comparar y filtrar frases).
std::wstring normalizar(const std::wstring& s);

// Normaliza saltos de linea: "\r\n" y "\n" -> "\r" (formato interno de RichEdit).
std::wstring saltosARichEdit(const std::wstring& s);
// "\r" -> "\n" (formato para el motor).
std::wstring saltosAMotor(const std::wstring& s);

}  // namespace ui
