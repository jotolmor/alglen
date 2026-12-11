// Alglen UI - ventana principal: menus, barra de herramientas, divisores y comandos
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "../motor/ast.h"
#include "../motor/diagnostico.h"
#include "comun.h"
#include "buscar.h"
#include "consola.h"
#include "editor.h"
#include "ejecucion.h"
#include "panel_diagrama.h"
#include "variables.h"

namespace ui {

class Ventana {
public:
    // Crea y muestra la ventana (nullptr si falla). Despues: bucle() o procesarMensajes().
    static Ventana* crear(int mostrar, const std::wstring& archivoInicial);
    int bucle();                  // bucle de mensajes; devuelve el codigo de salida
    void procesarMensajes(int ms);  // atiende mensajes durante ms milisegundos (pruebas)

    // --- componentes (publicos: tambien los usa la autoprueba) ---
    HWND hwnd_ = nullptr;
    Editor editor_;
    PanelDiagrama diagrama_;
    Consola consola_;
    PanelVariables variables_;
    Buscador buscador_;

    // acciones
    void analizar();                       // parsea el editor, actualiza diagrama y marcas
    void iniciarEjecucion(bool pasoAPaso);
    void comandoEjecutar();
    void comandoPaso();
    void detener(bool avisar);
    void sondearEjecucion();
    bool abrirArchivo(const std::wstring& ruta);
    bool guardarEn(const std::wstring& ruta);
    const std::vector<alglen::Diagnostico>& diagnosticos() const { return diag_; }
    bool hayEjecucion() const { return ejec_ != nullptr; }
    bool ejecucionContinua() const { return ejec_ && ejec_->corriendo(); }
    const alglen::Programa& programa() const { return programa_; }
    // Guarda el diagrama principal en ruta (.svg) y, si conFunciones, el de cada funcion en <ruta sin .svg>_<funcion>.svg.
    bool exportarSVGEn(const std::wstring& ruta, bool conFunciones, std::vector<std::wstring>* generados);
    std::wstring textoEstado() const { return estadoTexto_; }
    RECT divisorVertical() const { return sepV_; }
    void comandoMenu(int id) { comando(id); }

private:
    static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
    LRESULT msg(UINT, WPARAM, LPARAM);

    // construccion
    bool alCrear();
    HMENU crearMenu();
    HACCEL crearAceleradores();
    void crearBarra();
    void aplicarFuentes();
    void distribuir();
    // comandos
    void comando(int id);
    bool confirmarCambios();
    void abrirSoltado(const std::wstring& ruta, unsigned cuantos);
    void nuevo();
    void abrir();
    bool guardar();
    bool guardarComo();
    void exportarCodigo(bool cpp);
    void exportarPNG();
    void exportarSVG();
    void abrirManual();
    void cambiarTema();
    HWND objetivoEdicion() const;
    // estado
    void actualizarTitulo();
    void actualizarMenus();
    void actualizarPosicion();
    void ponerEstado(const std::wstring& t);
    void mostrarDiagnosticos(const std::vector<alglen::Diagnostico>& d);
    void aplicarInstantanea(const Instantanea& f, bool resaltar);
    void finalizarEjecucion(const Instantanea& f, bool cancelada);
    // divisores
    int golpeDivisor(int x, int y) const;
    void arrastrarDivisor(int x, int y);

    HWND barra_ = nullptr, estado_ = nullptr;
    HMENU menu_ = nullptr;
    HACCEL aceleradores_ = nullptr;
    std::wstring ruta_;
    std::wstring estadoTexto_ = L"Listo";

    alglen::Programa programa_;
    std::vector<alglen::Diagnostico> diag_;
    std::unique_ptr<Ejecucion> ejec_;
    bool ultimoModoPaso_ = false;
    int lineaPend_ = 0;              // ultima linea de la ejecucion pendiente de resaltar
    bool hayLineaPend_ = false;
    ULONGLONG ultimoResalte_ = 0;
    bool oscuro_ = false;

    double splitX_ = 0.46, splitYL_ = 0.72, splitYR_ = 0.70;
    int arrastre_ = 0;   // 0 nada, 1 vertical, 2 izquierdo, 3 derecho
    RECT sepV_ = {}, sepL_ = {}, sepR_ = {};
    int areaTop_ = 0, areaBottom_ = 0, areaW_ = 0;

public:
    HACCEL aceleradores() const { return aceleradores_; }
};

}  // namespace ui
