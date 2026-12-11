#include "ejecucion.h"

#include <exception>

#include "../motor/interprete.h"

namespace ui {

using alglen::Interprete;

Ejecucion::Ejecucion(alglen::Programa programa, HWND destino, UINT mensaje)
    : programa_(std::move(programa)), destino_(destino), mensaje_(mensaje) {
    InitializeCriticalSection(&cs_);
    evOrden_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    evEntrada_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
}

Ejecucion::~Ejecucion() {
    cancelar();
    if (hilo_) {
        // El hilo comprueba cancelar_ entre instrucciones (cancelacion cooperativa) y las lecturas
        // se desbloquean con evEntrada_. TerminateThread queda solo como ultimo recurso.
        if (WaitForSingleObject(hilo_, 10000) == WAIT_TIMEOUT) TerminateThread(hilo_, 1);
        CloseHandle(hilo_);
    }
    CloseHandle(evOrden_);
    CloseHandle(evEntrada_);
    DeleteCriticalSection(&cs_);
}

void Ejecucion::iniciar() {
    hilo_ = CreateThread(nullptr, 0, &Ejecucion::hiloThunk, this, 0, nullptr);
}

DWORD WINAPI Ejecucion::hiloThunk(LPVOID p) {
    static_cast<Ejecucion*>(p)->hilo();
    return 0;
}

void Ejecucion::avisar() {
    if (!avisoPendiente_.exchange(true)) PostMessageW(destino_, mensaje_, 0, 0);
}

void Ejecucion::fotografiar(int forzarLinea) {
    Interprete* in = interprete_;
    Instantanea f;
    f.linea = forzarLinea > 0 ? forzarLinea : in->lineaActual();
    for (const auto& kv : in->variables()) f.vars.emplace_back(kv.first, kv.second);
    f.termino = in->termino();
    f.error = in->huboError();
    if (f.error) f.diag = in->error();
    EnterCriticalSection(&cs_);
    foto_ = std::move(f);
    fotoNueva_ = true;
    LeaveCriticalSection(&cs_);
    avisar();
}

void Ejecucion::hilo() {
    // Si algo falla de forma inesperada (p. ej. std::bad_alloc) se deja una foto final con error:
    // ninguna excepcion puede escapar del hilo (terminaria el proceso).
    auto errorFatal = [this](const std::string& msg) {
        interprete_ = nullptr;
        Instantanea f;
        f.termino = true;
        f.error = true;
        f.diag.mensaje = msg;
        f.diag.esError = true;
        EnterCriticalSection(&cs_);
        foto_ = std::move(f);
        fotoNueva_ = true;
        LeaveCriticalSection(&cs_);
    };
    try {
        Interprete interp(programa_, *this);
        interprete_ = &interp;
        fotografiar();
        for (;;) {
            WaitForSingleObject(evOrden_, INFINITE);
            if (cancelar_) break;
            int o = orden_.exchange(0);
            if (o == 0) continue;
            bool fin = false;
            if (o == 1) {
                lineaEnCurso_ = interp.lineaActual();
                interp.paso();
                fin = interp.termino() || interp.huboError();
                fotografiar();
            } else {
                corriendo_ = true;
                pausar_ = false;
                ULONGLONG ultima = GetTickCount64();
                // cancelacion cooperativa: se consulta cancelar_ entre instrucciones; como el
                // interprete limita textos y listas, ninguna instruccion se queda bloqueada mucho rato
                while (!cancelar_) {
                    lineaEnCurso_ = interp.lineaActual();
                    bool ok = interp.paso();
                    if (!ok || interp.termino() || interp.huboError()) {
                        fin = true;
                        break;
                    }
                    if (pausar_) break;
                    ULONGLONG ahora = GetTickCount64();
                    if (ahora - ultima > 60) {
                        fotografiar();
                        ultima = ahora;
                    }
                }
                corriendo_ = false;
                fotografiar();
            }
            if (fin || cancelar_) break;
        }
        fotografiar();
    } catch (const std::exception& e) {
        errorFatal(std::string("Memoria insuficiente o fallo interno: ") + e.what());
    } catch (...) {
        errorFatal("Fallo interno inesperado durante la ejecución");
    }
    interprete_ = nullptr;
    corriendo_ = false;
    terminada_ = true;   // despues de la foto final: sondear() la ve ya completa
    // aviso final (siempre, aunque haya otro pendiente)
    PostMessageW(destino_, mensaje_, 1, 0);
}

void Ejecucion::ordenarPaso() {
    if (terminada_ || esperando_ || corriendo_) return;
    orden_ = 1;
    SetEvent(evOrden_);
}

void Ejecucion::ordenarContinuar() {
    if (terminada_ || corriendo_) return;
    corriendo_ = true;   // evita doble orden; el hilo lo reafirma
    orden_ = 2;
    SetEvent(evOrden_);
}

void Ejecucion::pausar() { pausar_ = true; }

void Ejecucion::cancelar() {
    cancelar_ = true;
    SetEvent(evOrden_);
    SetEvent(evEntrada_);
}

void Ejecucion::responder(const std::string& texto) {
    EnterCriticalSection(&cs_);
    respuesta_ = texto;
    respuestaValida_ = true;
    LeaveCriticalSection(&cs_);
    SetEvent(evEntrada_);
}

bool Ejecucion::leer(const std::string& pregunta, std::string& respuesta) {
    if (cancelar_) return false;
    fotografiar(lineaEnCurso_);   // tabla de variables al dia y linea de la instruccion que pide el dato
    EnterCriticalSection(&cs_);
    pregunta_ = pregunta;
    pidioEntrada_ = true;
    respuestaValida_ = false;
    LeaveCriticalSection(&cs_);
    esperando_ = true;
    avisar();
    PostMessageW(destino_, mensaje_, 2, 0);
    WaitForSingleObject(evEntrada_, INFINITE);
    esperando_ = false;
    if (cancelar_) return false;
    EnterCriticalSection(&cs_);
    bool ok = respuestaValida_;
    if (ok) respuesta = respuesta_;
    LeaveCriticalSection(&cs_);
    return ok;
}

void Ejecucion::escribir(const std::string& texto) {
    EnterCriticalSection(&cs_);
    if (salida_.size() < 200000) salida_.emplace_back(texto, false);
    else if (!salidaTruncada_) {
        salidaTruncada_ = true;
        salida_.emplace_back("(salida truncada: demasiadas lineas)", true);
    }
    LeaveCriticalSection(&cs_);
    avisar();
}

Ejecucion::Novedades Ejecucion::sondear() {
    Novedades n;
    avisoPendiente_ = false;
    EnterCriticalSection(&cs_);
    n.salida.swap(salida_);
    if (fotoNueva_) {
        n.hayInstantanea = true;
        n.instantanea = foto_;
        fotoNueva_ = false;
    }
    if (pidioEntrada_) {
        n.pidioEntrada = true;
        n.pregunta = pregunta_;
        pidioEntrada_ = false;
    }
    if (terminada_ && !finNotificado_) {
        // cuando el hilo acabo ya no cambiara nada mas: vaciamos tambien lo ultimo
        // y entregamos SIEMPRE la foto final (con el error, si lo hubo): si una foto anterior
        // ya se habia consumido como intermedia, la UI no debe quedarse sin ella
        n.hayInstantanea = true;
        n.instantanea = foto_;
        fotoNueva_ = false;
        n.termino = true;
        finNotificado_ = true;
    }
    LeaveCriticalSection(&cs_);
    return n;
}

}  // namespace ui
