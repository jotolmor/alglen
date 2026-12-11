// Alglen UI - tabla de variables (nombre, tipo, valor)
#pragma once
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../motor/valor.h"
#include "comun.h"

namespace ui {

class PanelVariables {
public:
    using Fila = std::pair<std::string, alglen::Valor>;
    static void registrarClase();
    HWND crear(HWND padre, int id);
    HWND hwnd() const { return cont_; }
    HWND lista() const { return lv_; }

    void actualizar(const std::vector<Fila>& vars);   // marca en color los valores que cambiaron
    void limpiar();
    void aplicarTema();
    void aplicarFuente();

    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);

private:
    LRESULT msg(UINT, WPARAM, LPARAM);
    void distribuir();

    HWND cont_ = nullptr, lv_ = nullptr;
    std::vector<std::wstring> nombres_, tipos_, valores_;
    std::vector<bool> cambiada_;
    std::map<std::wstring, std::wstring> anteriores_;   // nombre -> valor mostrado
};

}  // namespace ui
