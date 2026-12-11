// Alglen UI - ventana principal: menus, barra de herramientas, pestanas de documentos, divisores y comandos
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../motor/ast.h"
#include "../motor/diagnostico.h"
#include "../motor/edicion.h"
#include "comun.h"
#include "buscar.h"
#include "consola.h"
#include "dialogos.h"
#include "editor.h"
#include "ejecucion.h"
#include "panel_diagrama.h"
#include "pestanas.h"
#include "variables.h"

namespace ui {

// Un documento abierto = una pestana: SU editor (con su historial de deshacer, seleccion y scroll), su ruta y su numero.
struct Documento {
    int id = 0;                       // identificador estable (la barra de pestanas lo usa en vez del indice)
    std::unique_ptr<Editor> editor;
    std::wstring ruta;                // vacia = sin guardar todavia
    int numero = 0;                   // "Sin título N" (solo si no tiene ruta)
};

class Ventana {
public:
    // Crea y muestra la ventana (nullptr si falla). Cada archivo de la lista se abre en su pestana.
    static Ventana* crear(int mostrar, const std::vector<std::wstring>& archivosIniciales);
    int bucle();                  // bucle de mensajes; devuelve el codigo de salida
    void procesarMensajes(int ms);  // atiende mensajes durante ms milisegundos (pruebas)

    // --- componentes (publicos: tambien los usa la autoprueba) ---
    HWND hwnd_ = nullptr;
    PanelDiagrama diagrama_;
    Consola consola_;
    PanelVariables variables_;
    Buscador buscador_;
    BarraPestanas barra_;

    // El editor de la pestana ACTIVA (siempre hay al menos una pestana desde que se crea la ventana).
    Editor& editor() { return *docs_[activo_]->editor; }
    const std::wstring& rutaActiva() const { return docs_[activo_]->ruta; }

    // --- pestanas ---
    int numPestanas() const { return (int)docs_.size(); }
    int indiceActivo() const { return activo_; }
    void activar(int indice);                       // cambia de pestana (detiene la ejecucion, re-analiza, etc.)
    int nuevaPestana();                             // crea una "Sin título" vacia y la activa; devuelve su indice
    bool cerrarPestana(int indice, bool preguntar); // false = el usuario cancelo (o fallo el guardado)
    bool cerrarTodas(bool preguntar);               // deja una "Sin título" vacia
    bool cerrarLasDemas(int indice, bool preguntar);
    std::wstring tituloPestana(int indice) const;   // sin la marca de modificado
    std::wstring rutaPestana(int indice) const { return docs_[indice]->ruta; }
    Editor& editorPestana(int indice) { return *docs_[indice]->editor; }
    bool modificadaPestana(int indice) const { return docs_[indice]->editor->modificado(); }
    // Ganchos para la autoprueba: sustituyen a los dialogos modales (si estan puestos).
    std::function<RespuestaGuardar(const std::wstring& nombre)> ganchoPregunta;
    std::function<bool(const std::wstring& sugerido, std::wstring& ruta)> ganchoGuardarComo;
    std::function<void(const std::wstring& titulo, const std::wstring& texto)> ganchoAviso;   // avisos de error de abrir/guardar

    // --- edicion desde el diagrama (v0.4; ventana_edicion.cpp) ---
    // Ganchos de prueba: sustituyen a los dialogos / menus modales.
    std::function<bool(const std::string& original, std::string& nueva, bool& aplicarAunqueError)> ganchoFrase;   // true = aceptar
    std::function<bool(const std::wstring& pregunta)> ganchoConfirmar;                                            // true = Si
    std::function<int(HMENU)> ganchoMenu;                                                                         // devuelve el id elegido (0 = nada)
    void seleccionarLinea(int linea, bool llevarEditor = true);   // 0 = deseleccionar
    int lineaSeleccionada() const { return diagrama_.lineaSeleccionada(); }
    bool editarFrase(int linea);                                  // dialogo (o gancho) + validacion + aplicar; true si cambio el texto
    bool editarSeleccion() { return lineaSeleccionada() > 0 && editarFrase(lineaSeleccionada()); }
    bool eliminarSeleccion();                                     // pide confirmacion si borra mas de una linea
    bool moverSeleccion(bool arriba);
    bool copiarFraseSeleccion();
    // Inserta la plantilla (id del catalogo) respecto a la linea y abre "Editar frase" sobre la linea nueva.
    bool insertarPlantilla(int linea, alglen::PosicionInsercion pos, const std::string& idPlantilla);
    bool insertarEnSeleccion(alglen::PosicionInsercion pos, const std::string& id) {
        return lineaSeleccionada() > 0 && insertarPlantilla(lineaSeleccionada(), pos, id);
    }
    void menuDiagrama(const GolpeDiagrama& g, POINT pantalla);
    void alClicDiagrama(const GolpeDiagrama& g);
    bool alTeclaDiagrama(UINT vk);

    // acciones
    void analizar();                       // parsea el editor activo, actualiza diagrama y marcas
    void iniciarEjecucion(bool pasoAPaso);
    void comandoEjecutar();
    void comandoPaso();
    void detener(bool avisar);
    void sondearEjecucion();
    // Abre el archivo en una pestana: si ya esta abierto solo cambia a ella; si la activa es una "Sin título" vacia
    // y sin modificar se reutiliza. Devuelve false si no se pudo leer.
    bool abrirArchivo(const std::wstring& ruta);
    bool guardarEn(const std::wstring& ruta);       // guarda la pestana activa en ruta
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
    bool aplicarEdicion(const alglen::ResultadoEdicion& r);   // aplica en el editor activo con UN paso de deshacer y re-analiza
    void asegurarAnalisis();                                   // si hay un analisis pendiente (temporizador) lo hace ya
    std::string validarFrase(const std::string& texto, int linea, const std::string& nueva, std::string& sugerencia);
    HMENU crearMenuFigura(int linea);
    HMENU crearMenuFlecha(int linea, alglen::PosicionInsercion pos);
    HMENU submenuInsertar(int linea, alglen::PosicionInsercion pos);
    void ejecutarIdInsertar(int id);
    int insLinea_ = 0;
    std::vector<const alglen::Plantilla*> insLista_[3];
    bool alCrear();
    HMENU crearMenu();
    HACCEL crearAceleradores();
    void crearBarra();
    void aplicarFuentes();
    void distribuir();
    // comandos
    void comando(int id);
    void abrir();
    bool guardar();
    bool guardarComo();
    void exportarCodigo(bool cpp);
    void exportarPNG();
    void exportarSVG();
    void abrirManual();
    void cambiarTema();
    HWND objetivoEdicion();
    // documentos y pestanas
    Documento& doc() { return *docs_[activo_]; }
    int crearDocumento();                           // anade (oculto) un documento vacio y su pestana; no lo activa
    int indiceDeEditor(HWND contenedor) const;
    int indiceDeId(int id) const;
    int indiceDeRuta(const std::wstring& ruta) const;
    std::wstring nombreDoc(const Documento& d) const;
    int siguienteNumero() const;
    bool esReutilizable(Documento& d);
    void refrescarPestana(int indice);
    bool abrirEnPestana(const std::wstring& ruta, bool silencioso);
    void abrirVarios(const std::vector<std::wstring>& rutas);
    bool confirmarDoc(Documento& d);                // pregunta Guardar / No guardar / Cancelar si hay cambios
    bool confirmarVarios(int excepto);              // recorre los modificados (menos el indice "excepto")
    bool guardarDoc(Documento& d);
    bool guardarDocEn(Documento& d, const std::wstring& ruta);
    bool guardarComoDoc(Documento& d);
    void quitarDocumento(int indice);               // destruye una pestana que NO es la activa
    void reiniciarDocumentos();                     // destruye todas y deja una "Sin título" vacia
    void menuDePestana(int id);
    void avisar(const std::wstring& titulo, const std::wstring& texto);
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

    HWND barraHerr_ = nullptr, estado_ = nullptr;
    HMENU menu_ = nullptr;
    HACCEL aceleradores_ = nullptr;
    std::wstring estadoTexto_ = L"Listo";

    std::vector<std::unique_ptr<Documento>> docs_;
    int activo_ = -1;
    int proximoId_ = 1;
    int ocupado_ = 0;                // >0 mientras hay un dialogo modal de cierre/guardado (evita reentradas)
    RECT rectEditor_ = {};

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
