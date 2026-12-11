// Alglen UI - ejecucion del algoritmo en un hilo (el Interprete vive solo en ese hilo)
#pragma once
#include <atomic>
#include <string>
#include <utility>
#include <vector>

#include "../motor/ast.h"
#include "../motor/diagnostico.h"
#include "../motor/es.h"
#include "../motor/valor.h"
#include "comun.h"

namespace alglen { class Interprete; }

namespace ui {

// Foto del estado del interprete tomada en el hilo de ejecucion.
struct Instantanea {
    int linea = 0;   // proxima instruccion (0 = termino)
    std::vector<std::pair<std::string, alglen::Valor>> vars;
    bool termino = false;
    bool error = false;
    alglen::Diagnostico diag;
};

class Ejecucion : public alglen::EntradaSalida {
public:
    // El hilo avisa a "destino" con PostMessage(mensaje) cuando hay novedades; la UI
    // consulta con sondear(). Ademas la UI sondea con un temporizador (a prueba de perdidas).
    Ejecucion(alglen::Programa programa, HWND destino, UINT mensaje);
    ~Ejecucion() override;

    void iniciar();            // arranca el hilo; queda en pausa en la primera instruccion
    void ordenarPaso();        // ejecuta una instruccion
    void ordenarContinuar();   // ejecuta hasta terminar / error / pausa / entrada
    void pausar();             // detiene un "continuar" en curso al acabar la instruccion
    void cancelar();           // aborta (desbloquea una lectura pendiente)
    void responder(const std::string& texto);   // respuesta a Leer

    // --- consultas desde el hilo de la UI ---
    struct Novedades {
        std::vector<std::pair<std::string, bool>> salida;   // (linea, esError)
        bool hayInstantanea = false;
        Instantanea instantanea;
        bool pidioEntrada = false;
        std::string pregunta;
        bool termino = false;   // el hilo acabo (terminacion normal, error o cancelacion)
    };
    Novedades sondear();

    bool terminada() const { return terminada_; }
    bool corriendo() const { return corriendo_; }          // ejecutando en modo continuo
    bool esperandoEntrada() const { return esperando_; }
    bool pausada() const { return !terminada_ && !corriendo_ && !esperando_; }
    bool cancelada() const { return cancelar_; }

    // EntradaSalida (se llama desde el hilo)
    bool leer(const std::string& pregunta, std::string& respuesta) override;
    void escribir(const std::string& texto) override;

private:
    static DWORD WINAPI hiloThunk(LPVOID p);
    void hilo();
    void fotografiar(int forzarLinea = 0);   // forzarLinea > 0: usa esa linea (la instruccion en curso) en vez de la proxima
    void avisar();

    alglen::Programa programa_;
    HWND destino_;
    UINT mensaje_;
    HANDLE hilo_ = nullptr;
    HANDLE evOrden_ = nullptr;
    HANDLE evEntrada_ = nullptr;
    CRITICAL_SECTION cs_;

    std::atomic<int> orden_{0};   // 0 ninguna, 1 paso, 2 continuar
    std::atomic<bool> cancelar_{false};
    std::atomic<bool> pausar_{false};
    std::atomic<bool> corriendo_{false};
    std::atomic<bool> esperando_{false};
    std::atomic<bool> terminada_{false};
    std::atomic<bool> avisoPendiente_{false};

    // protegido por cs_
    std::vector<std::pair<std::string, bool>> salida_;
    bool salidaTruncada_ = false;
    Instantanea foto_;
    bool fotoNueva_ = false;
    bool pidioEntrada_ = false;
    std::string pregunta_;
    std::string respuesta_;
    bool respuestaValida_ = false;
    bool finNotificado_ = false;

    alglen::Interprete* interprete_ = nullptr;   // solo lo toca el hilo
    std::atomic<int> lineaEnCurso_{0};   // linea de la instruccion que se esta ejecutando (la que pide un dato)
};

}  // namespace ui
