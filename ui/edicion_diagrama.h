// Alglen UI - dialogo "Editar frase" (modal) de la edicion desde el diagrama (v0.4)
#pragma once
#include <functional>
#include <string>

#include "comun.h"

namespace ui {

// Valida la frase propuesta: devuelve el mensaje de error ("" = valida) y, si hay, una sugerencia ("¿Quisiste decir...?").
using ValidarFrase = std::function<std::string(const std::string& frase, std::string& sugerencia)>;

// Dialogo modal con un campo de una linea (UTF-8/Unicode) con la frase original. Aceptar valida: si hay error lo muestra
// (con la sugerencia) y NO aplica; entonces aparece el boton "Aplicar de todos modos". Devuelve true si el usuario acepta
// (o fuerza) y deja la frase en `resultado`.
bool dialogoEditarFrase(HWND padre, const std::wstring& titulo, const std::string& original, const ValidarFrase& validar,
                        std::string& resultado);

}  // namespace ui
