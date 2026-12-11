// Alglen UI - consola de salida y entrada del algoritmo
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "comun.h"

namespace ui {

class Consola {
public:
    enum class Tipo { Normal, Error, Aviso, Entrada, Info };
    struct Linea {
        std::wstring texto;
        Tipo tipo;
    };

    static void registrarClase();
    HWND crear(HWND padre, int id);
    HWND hwnd() const { return cont_; }
    HWND salida() const { return rich_; }
    HWND campo() const { return edit_; }

    void limpiar();
    void escribir(const std::wstring& texto, Tipo tipo = Tipo::Normal);
    void escribir(const std::vector<Linea>& lineas);
    void pedirEntrada(const std::wstring& pregunta);   // muestra el campo y le da el foco
    void ocultarEntrada();
    bool esperandoEntrada() const { return entradaVisible_; }
    std::wstring textoPlano() const;
    void aplicarTema();
    void aplicarFuente();

    std::function<void(const std::string&)> alEnviar;   // texto UTF-8 de la respuesta

    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK subCampo(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

private:
    LRESULT msg(UINT, WPARAM, LPARAM);
    void distribuir();
    void agregar(const std::wstring& texto, Tipo tipo);
    void recortar();

    HWND cont_ = nullptr, rich_ = nullptr, edit_ = nullptr, etiqueta_ = nullptr;
    bool entradaVisible_ = false;
    std::wstring pregunta_;
    int lineas_ = 0;
};

}  // namespace ui
