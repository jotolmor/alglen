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
#include "sesion.h"
#include "variables.h"

namespace ui {

// Un documento abierto = una pestana: SU editor (con su historial de deshacer, seleccion y scroll), su ruta y su numero.
struct Documento {
    int id = 0;                       // identificador estable (la barra de pestanas lo usa en vez del indice)
    std::unique_ptr<Editor> editor;
    std::wstring ruta;                // vacia = sin guardar todavia
    int numero = 0;                   // "Sin título N" (solo si no tiene ruta)
    int scrollPend = -1;              // primera linea visible por aplicar al activarla (sesion restaurada); -1 = ninguna
    std::wstring rutaHuerfana;        // (v0.8) archivo original que ya no existe al restaurar la sesion: la pestana conserva su nombre pero sin ruta valida (Guardar pide "Guardar como")
    int hashBase = 0;                 // (v0.8) huella del contenido del archivo cuando se abrio / guardo (0 = desconocida); detecta que cambio en disco
};

// Opciones de sesion (v0.5): por defecto la ventana NO lee ni escribe ninguna sesion (asi la autoprueba nunca toca el
// %APPDATA% real). principal.cpp las activa con la carpeta por defecto.
struct OpcionesSesion {
    bool activa = false;
    bool principal = true;        // solo la ventana principal (la primera en abrirse) restaura y guarda
    std::wstring carpeta;         // vacia = carpeta Alglen dentro de APPDATA
    int msRetardo = 1500;         // guardado tras abrir/cerrar/reordenar pestanas (0 = nunca)
    int msPeriodo = 30000;        // guardado periodico (0 = nunca)
};

class Ventana {
public:
    static constexpr UINT_PTR kTimerAnalisisId = 10, kTimerSesionId = 12;
    // Crea y muestra la ventana (nullptr si falla). Cada archivo de la lista se abre en su pestana.
    static Ventana* crear(int mostrar, const std::vector<std::wstring>& archivosIniciales, const OpcionesSesion* sesion = nullptr);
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
    int numeroPestana(int indice) const { return docs_[indice]->numero; }   // "Sin título N" (0 si tiene ruta)
    std::wstring rutaPestana(int indice) const { return docs_[indice]->ruta; }
    Editor& editorPestana(int indice) { return *docs_[indice]->editor; }
    bool modificadaPestana(int indice) const { return docs_[indice]->editor->modificado(); }
    // Ganchos para la autoprueba: sustituyen a los dialogos modales (si estan puestos).
    std::function<RespuestaGuardar(const std::wstring& nombre)> ganchoPregunta;
    std::function<bool(const std::wstring& sugerido, std::wstring& ruta)> ganchoGuardarComo;
    std::function<void(const std::wstring& titulo, const std::wstring& texto)> ganchoAviso;   // avisos de error de abrir/guardar
    std::function<bool(std::vector<std::wstring>& rutas)> ganchoAbrir;   // (v0.8) sustituye al cuadro Abrir (true = aceptar; rellena las rutas elegidas)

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

    // --- sesion (v0.5; ventana_sesion.cpp) ---
    void configurarSesion(const OpcionesSesion& o);
    bool sesionActiva() const { return sesionActiva_; }
    const std::wstring& carpetaSesion() const { return carpetaSesion_; }
    bool recordarPestanas() const { return recordar_; }
    void ponerRecordar(bool recordar);              // casilla del menu Ver: si se desactiva, borra el archivo de sesion y los borradores
    bool guardarSesion(bool alCerrar = false);      // false si no esta activa / no es la principal / fallo la escritura
    int restaurarSesion();                          // devuelve las pestanas restauradas (archivos + borradores)
    const EstadoSesion& sesionLeida() const { return sesionLeida_; }
    int archivosNoEncontrados() const { return faltanSesion_; }
    int archivosCambiadosSesion() const { return (int)cambiadosSesion_.size(); }   // (v0.8) con texto recuperado y el archivo cambio en disco
    int archivosPerdidosSesion() const { return (int)perdidosSesion_.size(); }     // (v0.8) con texto recuperado y el archivo ya no existe
    std::wstring rutaPerdidaPestana(int indice) const { return docs_[indice]->rutaHuerfana; }
    void avisarFaltantes();                         // "No se encontraron N archivos de la sesion anterior"
    bool prepararCierre();                          // lo que hace WM_CLOSE antes de destruir: preguntas + guardar sesion; false = cancelar
    bool reabrirCerrada();                          // Ctrl+Mayus+T
    int numCerradas() const { return (int)cerradas_.size(); }
    void olvidarCerradas() { cerradas_.clear(); }
    double divisorX() const { return splitX_; }
    double divisorYL() const { return splitYL_; }
    double divisorYR() const { return splitYR_; }
    void ponerDisposicion(double x, double yl, double yr);
    bool temaOscuro() const { return oscuro_; }
    void aplicarTemaOscuro(bool oscuro) { if (oscuro != oscuro_) cambiarTema(); }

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
    void aplicarTemaCompleto();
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
    bool confirmarVarios(int excepto, bool omitirBorradores = false);   // recorre los modificados (menos "excepto"); omitirBorradores: no pregunta por los "Sin título" con texto (van a un borrador)
    bool guardarDoc(Documento& d);
    bool guardarDocEn(Documento& d, const std::wstring& ruta);
    bool guardarComoDoc(Documento& d);
    void quitarDocumento(int indice);               // destruye una pestana que NO es la activa
    void reiniciarDocumentos();                     // destruye todas y deja una "Sin título" vacia
    void menuDePestana(int id);
    void avisar(const std::wstring& titulo, const std::wstring& texto);
    // sesion
    void marcarSesion();                            // programa un guardado pronto (cambio de pestanas)
    void marcarSesionTexto();                       // programa un guardado a los msRetardo del PRIMER cambio de texto (sin reiniciar con cada tecla)
    void alTemporizadorSesion();
    void aplicarScrollPendiente(Documento& d);
    void refrescarActiva();                         // re-analiza y actualiza la barra tras cambiar el documento activo en sitio
    void recordarCerrada(Documento& d);
    int crearDocumentoDeSesion(const EntradaSesion& e, const std::wstring& ruta, const std::string& texto, bool primeroLibre,
                              bool modificada = false, const std::wstring& rutaHuerfana = L"", int hashBase = 0);
    bool esBorradorSesion(const Documento& d) const;   // se guarda en un borrador y NO se pregunta al cerrar la ventana (con la sesion activa)
    void borrarBorradorDoc(const Documento& d);        // quita el borrador de un documento con archivo (guardado / cerrado)
    void borrarBorradorRuta(const std::wstring& ruta);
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
    // sesion
    bool sesionActiva_ = false, principal_ = true, recordar_ = true;
    std::wstring carpetaSesion_;
    int msRetardoSesion_ = 1500, msPeriodoSesion_ = 30000;
    std::string ultimoGuardadoSesion_;
    EstadoSesion sesionLeida_;
    int faltanSesion_ = 0;
    std::vector<std::wstring> cambiadosSesion_, perdidosSesion_;   // nombres de archivos con texto recuperado (v0.8)
    std::vector<int> descartados_;      // ids de documentos con "No guardar" durante un cierre de ventana (v0.8)
    bool sesionTextoPend_ = false;      // hay un guardado programado por un cambio de texto (no se reinicia con cada tecla)
    struct Cerrada { std::wstring ruta; int linea = 1, columna = 1; };
    std::vector<Cerrada> cerradas_;

    double splitX_ = 0.46, splitYL_ = 0.72, splitYR_ = 0.70;
    int arrastre_ = 0;   // 0 nada, 1 vertical, 2 izquierdo, 3 derecho
    RECT sepV_ = {}, sepL_ = {}, sepR_ = {};
    int areaTop_ = 0, areaBottom_ = 0, areaW_ = 0;

public:
    HACCEL aceleradores() const { return aceleradores_; }
};

}  // namespace ui
