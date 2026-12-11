// Alglen UI - flujo de ejecucion (F5, F10, Detener) y presentacion de errores
#include "ventana.h"

namespace ui {

static const UINT_PTR kTimerSondeo = 11;

void Ventana::mostrarDiagnosticos(const std::vector<alglen::Diagnostico>& d) {
    std::vector<Consola::Linea> lineas;
    for (const auto& x : d) {
        std::wstring t = x.linea > 0 ? L"Línea " + std::to_wstring(x.linea) + L": " : L"";
        t += aAncha(x.mensaje);
        lineas.push_back({t, x.esError ? Consola::Tipo::Error : Consola::Tipo::Aviso});
        if (!x.sugerencia.empty())
            lineas.push_back({L"    ¿Quisiste decir: «" + aAncha(x.sugerencia) + L"\u00bb?", x.esError ? Consola::Tipo::Error : Consola::Tipo::Aviso});
    }
    consola_.escribir(lineas);
}

void Ventana::iniciarEjecucion(bool pasoAPaso) {
    detener(false);
    analizar();
    consola_.limpiar();
    variables_.limpiar();
    editor().marcarLineaActual(0);
    diagrama_.resaltarLinea(0);
    bool hayErrores = false;
    for (const auto& d : diag_) hayErrores = hayErrores || d.esError;
    if (!diag_.empty()) mostrarDiagnosticos(diag_);
    if (hayErrores) {
        consola_.escribir(L"No se puede ejecutar: corrige los errores marcados en el editor.", Consola::Tipo::Info);
        ponerEstado(L"Hay errores en el algoritmo");
        return;
    }
    ultimoModoPaso_ = pasoAPaso;
    hayLineaPend_ = false;
    ultimoResalte_ = 0;
    ejec_.reset(new Ejecucion(programa_, hwnd_, WM_APP_EJEC));
    ejec_->iniciar();
    SetTimer(hwnd_, kTimerSondeo, 40, nullptr);
    if (pasoAPaso) {
        ponerEstado(L"Paso a paso: pulsa F10 para ejecutar la instrucción marcada");
    } else {
        ponerEstado(L"Ejecutando...");
        ejec_->ordenarContinuar();
    }
    actualizarMenus();
}

void Ventana::comandoEjecutar() {
    if (!ejec_ || ejec_->terminada()) {
        iniciarEjecucion(false);
        return;
    }
    if (ejec_->pausada()) {
        ponerEstado(L"Ejecutando...");
        ejec_->ordenarContinuar();
    }
}

void Ventana::comandoPaso() {
    if (!ejec_ || ejec_->terminada()) {
        iniciarEjecucion(true);
        return;
    }
    if (ejec_->corriendo()) {
        ejec_->pausar();
        return;
    }
    if (ejec_->esperandoEntrada()) return;
    ejec_->ordenarPaso();
}

void Ventana::detener(bool avisar) {
    if (!ejec_) return;
    KillTimer(hwnd_, kTimerSondeo);
    ejec_->cancelar();
    ejec_.reset();   // espera a que el hilo termine
    hayLineaPend_ = false;
    consola_.ocultarEntrada();
    editor().marcarLineaActual(0);
    diagrama_.resaltarLinea(0);
    if (avisar) {
        consola_.escribir(L"Ejecución detenida.", Consola::Tipo::Info);
        ponerEstado(L"Detenido");
    }
    actualizarMenus();
}

void Ventana::aplicarInstantanea(const Instantanea& f, bool resaltar) {
    variables_.actualizar(f.vars);
    if (resaltar) {
        editor().marcarLineaActual(f.linea);
        diagrama_.resaltarLinea(f.linea);
    }
}

void Ventana::finalizarEjecucion(const Instantanea& f, bool cancelada) {
    KillTimer(hwnd_, kTimerSondeo);
    consola_.ocultarEntrada();
    variables_.actualizar(f.vars);
    if (f.error) {
        const alglen::Diagnostico& d = f.diag;
        std::vector<Consola::Linea> ls;
        ls.push_back({(d.linea > 0 ? L"Error en la línea " + std::to_wstring(d.linea) + L": " : L"Error: ") + aAncha(d.mensaje),
                      Consola::Tipo::Error});
        if (!d.sugerencia.empty()) ls.push_back({L"    ¿Quisiste decir: «" + aAncha(d.sugerencia) + L"\u00bb?", Consola::Tipo::Error});
        consola_.escribir(ls);
        // marca la linea en el editor junto con los errores del analisis
        std::vector<alglen::Diagnostico> todos = diag_;
        todos.push_back(d);
        editor().marcarErrores(todos);
        editor().marcarLineaActual(d.linea);
        diagrama_.resaltarLinea(d.linea);
        ponerEstado(L"Error durante la ejecución");
    } else if (cancelada) {
        consola_.escribir(L"Ejecución detenida.", Consola::Tipo::Info);
        editor().marcarLineaActual(0);
        diagrama_.resaltarLinea(0);
        ponerEstado(L"Detenido");
    } else {
        consola_.escribir(L"— El programa terminó —", Consola::Tipo::Info);
        editor().marcarLineaActual(0);
        diagrama_.resaltarLinea(0);
        ponerEstado(L"Terminó correctamente");
    }
}

void Ventana::sondearEjecucion() {
    if (!ejec_) return;
    Ejecucion::Novedades n = ejec_->sondear();
    if (!n.salida.empty()) {
        std::vector<Consola::Linea> ls;
        ls.reserve(n.salida.size());
        for (const auto& s : n.salida) ls.push_back({aAncha(s.first), s.second ? Consola::Tipo::Error : Consola::Tipo::Normal});
        consola_.escribir(ls);
    }
    bool terminada = n.termino;
    if (n.hayInstantanea && !terminada) {
        aplicarInstantanea(n.instantanea, false);   // variables
        lineaPend_ = n.instantanea.linea;
        hayLineaPend_ = true;
    }
    if (hayLineaPend_ && !terminada) {
        // En pausa / paso a paso / esperando un dato, la linea se marca al instante. Con F5 corriendo se
        // marca como mucho cada ~100 ms: recolorear el editor en cada foto (cada 60 ms) lo ralentizaria.
        bool continuo = ejec_->corriendo() && !ejec_->esperandoEntrada() && !n.pidioEntrada;
        ULONGLONG ahora = GetTickCount64();
        if (!continuo || ahora - ultimoResalte_ >= 100) {
            editor().marcarLineaActual(lineaPend_);
            diagrama_.resaltarLinea(lineaPend_);
            ultimoResalte_ = ahora;
            hayLineaPend_ = false;
            if (lineaPend_ > 0 && !ejec_->esperandoEntrada()) {
                if (continuo) ponerEstado(L"Ejecutando... línea " + std::to_wstring(lineaPend_));
                else ponerEstado(L"Paso a paso: próxima instrucción en la línea " + std::to_wstring(lineaPend_) + L" (F10 avanza, F5 continúa)");
            }
        }
    }
    if (n.pidioEntrada && !terminada) {
        if (!n.pregunta.empty()) consola_.escribir(aAncha(n.pregunta), Consola::Tipo::Normal);
        consola_.pedirEntrada(aAncha(n.pregunta));
        ponerEstado(L"Esperando un dato en la consola...");
    }
    if (terminada) {
        bool cancelada = ejec_->cancelada();
        Instantanea f = n.hayInstantanea ? n.instantanea : Instantanea();
        finalizarEjecucion(f, cancelada);
        ejec_.reset();
        actualizarMenus();
    }
}

}  // namespace ui
