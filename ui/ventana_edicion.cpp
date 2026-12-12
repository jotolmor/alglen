// Alglen UI - editar el algoritmo desde el diagrama (v0.4).
// El TEXTO sigue siendo la unica fuente de verdad: cada accion del diagrama es una transformacion del texto del editor
// de la pestana activa (motor/edicion.h) que se aplica con UNA operacion de deshacer y despues se re-analiza.
#include <cwchar>

#include "../motor/edicion.h"
#include "../motor/parser.h"
#include "edicion_diagrama.h"
#include "tema_win.h"
#include "ventana.h"

namespace ui {

using alglen::PosicionInsercion;

static const UINT_PTR kTimerAnalisis = 10;   // el mismo de ventana.cpp

void Ventana::asegurarAnalisis() {
    // Si el temporizador de 0,4 s seguia pendiente, el diagrama esta desfasado: se analiza ya.
    if (KillTimer(hwnd_, kTimerAnalisis)) analizar();
}

// ---------------------------------------------------------------- seleccion

void Ventana::seleccionarLinea(int linea, bool llevarEditor) {
    diagrama_.seleccionarLinea(linea);
    if (linea > 0 && llevarEditor) editor().irALinea(linea);
}

void Ventana::alClicDiagrama(const GolpeDiagrama& g) {
    asegurarAnalisis();
    if (g.tipo == GolpeDiagrama::Tipo::Figura && g.linea > 0) {
        // el analisis pudo cambiar el diagrama: se vuelve a localizar con la misma figura de la linea
        seleccionarLinea(g.linea);
    } else {
        diagrama_.seleccionarLinea(0);
    }
}

bool Ventana::alTeclaDiagrama(UINT vk) {
    const int sel = lineaSeleccionada();
    switch (vk) {
        case VK_ESCAPE:
            if (!sel) return false;
            diagrama_.seleccionarLinea(0);
            return true;
        case VK_F2:
        case VK_RETURN:
            if (!sel) return false;
            editarFrase(sel);
            return true;
        case VK_DELETE:
            if (!sel) return false;
            eliminarSeleccion();
            return true;
    }
    return false;
}

// ---------------------------------------------------------------- aplicar al editor

bool Ventana::aplicarEdicion(const alglen::ResultadoEdicion& r) {
    if (!r.ok) {
        ponerEstado(aAncha(r.error));
        return false;
    }
    Editor& e = editor();
    e.aplicarEdit(e.texto(), r.edit);   // un unico EM_REPLACESEL: un solo Ctrl+Z lo revierte
    KillTimer(hwnd_, kTimerAnalisis);
    analizar();
    actualizarTitulo();
    return true;
}

// ---------------------------------------------------------------- editar frase

std::string Ventana::validarFrase(const std::string& texto, int linea, const std::string& nueva, std::string& sugerencia) {
    alglen::ResultadoEdicion r = alglen::reemplazarFrase(texto, linea, nueva);
    if (!r.ok) return r.error;
    std::vector<alglen::Diagnostico> diag;
    alglen::parsear(r.texto, diag);
    for (const auto& d : diag)
        if (d.esError && d.linea == linea) {
            sugerencia = d.sugerencia;
            return d.mensaje;
        }
    return "";
}

bool Ventana::editarFrase(int linea) {
    asegurarAnalisis();
    const std::string texto = editor().texto();
    const int le = alglen::lineaEditable(texto, linea);
    const std::string original = alglen::fraseDeLinea(texto, le);
    if (original.empty()) {
        ponerEstado(L"Esa línea no tiene ninguna frase que editar.");
        return false;
    }
    std::string nueva;
    if (ganchoFrase) {
        bool forzar = false;
        nueva = original;
        if (!ganchoFrase(original, nueva, forzar)) return false;
        std::string sug;
        std::string err = validarFrase(texto, le, nueva, sug);
        if (!err.empty() && !forzar) {
            avisar(L"No se aplicó el cambio", aAncha(err) + (sug.empty() ? L"" : L"\n¿Quisiste decir: «" + aAncha(sug) + L"»?"));
            return false;
        }
    } else {
        ValidarFrase v = [&](const std::string& f, std::string& sug) { return validarFrase(texto, le, f, sug); };
        std::wstring titulo = L"Editar frase (línea " + std::to_wstring(le) + L")";
        if (!dialogoEditarFrase(hwnd_, titulo, original, v, nueva)) return false;
    }
    if (nueva == original) return false;   // nada cambio: no se toca el historial
    alglen::ResultadoEdicion r = alglen::reemplazarFrase(texto, le, nueva);
    if (!aplicarEdicion(r)) return false;
    seleccionarLinea(linea);
    return true;
}

// ---------------------------------------------------------------- eliminar / mover / copiar / insertar

bool Ventana::eliminarSeleccion() {
    asegurarAnalisis();
    const int linea = lineaSeleccionada();
    if (linea <= 0) return false;
    const std::string texto = editor().texto();
    alglen::RangoSentencia rg = alglen::rangoSentencia(texto, linea);
    if (!rg.valido) return false;
    if (rg.lineas() > 1) {
        std::wstring q = L"Se van a eliminar " + std::to_wstring(rg.lineas()) + L" líneas (de la " + std::to_wstring(rg.desde) +
                         L" a la " + std::to_wstring(rg.hasta) + L"), con todo su bloque.\n\n¿Quieres continuar? (Ctrl+Z lo deshace)";
        bool si = ganchoConfirmar ? ganchoConfirmar(q) : preguntarSiNo(hwnd_, L"Eliminar", q, true);
        if (!si) return false;
    }
    alglen::ResultadoEdicion r = alglen::eliminarSentencia(texto, linea);
    if (!aplicarEdicion(r)) return false;
    diagrama_.seleccionarLinea(0);
    return true;
}

bool Ventana::moverSeleccion(bool arriba) {
    asegurarAnalisis();
    const int linea = lineaSeleccionada();
    if (linea <= 0) return false;
    alglen::ResultadoEdicion r = alglen::moverSentencia(editor().texto(), linea, arriba);
    if (!aplicarEdicion(r)) return false;
    seleccionarLinea(r.lineaSeleccion);
    return true;
}

bool Ventana::copiarFraseSeleccion() {
    const int linea = lineaSeleccionada();
    if (linea <= 0) return false;
    const std::string texto = editor().texto();
    std::string f = alglen::fraseDeLinea(texto, alglen::lineaEditable(texto, linea));
    if (f.empty()) return false;
    bool ok = copiarAlPortapapeles(hwnd_, aAncha(f));
    if (ok) ponerEstado(L"Frase copiada al portapapeles");
    return ok;
}

bool Ventana::insertarPlantilla(int linea, PosicionInsercion pos, const std::string& id) {
    asegurarAnalisis();
    alglen::ResultadoEdicion r = alglen::insertarPlantilla(editor().texto(), linea, pos, id);
    if (!aplicarEdicion(r)) return false;
    seleccionarLinea(r.lineaSeleccion);
    editarFrase(r.lineaSeleccion);   // si se cancela, la insercion se mantiene (Ctrl+Z la deshace)
    return true;
}

// ---------------------------------------------------------------- menus contextuales

namespace {

std::wstring recortar(const std::wstring& s, size_t n) { return s.size() <= n ? s : s.substr(0, n - 1) + L"…"; }
std::wstring sinAmpersand(const std::wstring& s) {
    std::wstring r;
    for (wchar_t c : s) {
        r += c;
        if (c == L'&') r += L'&';
    }
    return r;
}

}  // namespace

HMENU Ventana::submenuInsertar(int linea, PosicionInsercion pos) {
    const int p = (int)pos;
    insLista_[p] = alglen::plantillasInsertables(editor().texto(), linea, pos);
    HMENU raiz = CreatePopupMenu();
    // categorias en el orden del catalogo
    std::vector<std::string> cats;
    for (const auto* t : insLista_[p])
        if (std::find(cats.begin(), cats.end(), t->categoria) == cats.end()) cats.push_back(t->categoria);
    auto item = [&](HMENU m, size_t i) {
        const alglen::Plantilla* t = insLista_[p][i];
        std::wstring et = sinAmpersand(recortar(aAncha(t->descripcion), 52)) + L"\t" + sinAmpersand(recortar(aAncha(t->ejemplo), 34));
        AppendMenuW(m, MF_STRING, (UINT_PTR)(ID_DIAG_INS_BASE + 1000 * p + (int)i), et.c_str());
    };
    if (cats.size() == 1) {
        for (size_t i = 0; i < insLista_[p].size(); ++i) item(raiz, i);
    } else {
        for (const std::string& c : cats) {
            HMENU sub = CreatePopupMenu();
            for (size_t i = 0; i < insLista_[p].size(); ++i)
                if (insLista_[p][i]->categoria == c) item(sub, i);
            AppendMenuW(raiz, MF_POPUP, (UINT_PTR)sub, aAncha(c).c_str());
        }
    }
    return raiz;
}

HMENU Ventana::crearMenuFigura(int linea) {
    const std::string texto = editor().texto();
    insLinea_ = linea;
    alglen::RangoSentencia rg = alglen::rangoSentencia(texto, linea);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, ID_DIAG_EDITAR, L"Editar frase…\tF2");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    struct Fila { PosicionInsercion pos; const wchar_t* txt; };
    const Fila filas[] = {{PosicionInsercion::Antes, L"Insertar antes"},
                          {PosicionInsercion::Despues, L"Insertar después"},
                          {PosicionInsercion::Dentro, L"Insertar dentro (al principio del bloque)"}};
    for (const Fila& f : filas) {
        const bool puede = alglen::puedeInsertar(texto, linea, f.pos);
        if (f.pos == PosicionInsercion::Dentro && !puede) continue;   // solo las cabeceras de bloque
        if (puede) AppendMenuW(m, MF_POPUP, (UINT_PTR)submenuInsertar(linea, f.pos), (std::wstring(f.txt) + L" ▸").c_str());
        else AppendMenuW(m, MF_STRING | MF_GRAYED, 0, f.txt);
    }
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING | (rg.puedeSubir ? 0 : MF_GRAYED), ID_DIAG_SUBIR, L"Mover arriba");
    AppendMenuW(m, MF_STRING | (rg.puedeBajar ? 0 : MF_GRAYED), ID_DIAG_BAJAR, L"Mover abajo");
    AppendMenuW(m, MF_STRING, ID_DIAG_ELIMINAR, L"Eliminar\tSupr");
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_DIAG_COPIAR, L"Copiar frase");
    return m;
}

HMENU Ventana::crearMenuFlecha(int linea, PosicionInsercion pos) {
    insLinea_ = linea;
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_POPUP, (UINT_PTR)submenuInsertar(linea, pos), L"Insertar aquí ▸");
    return m;
}

void Ventana::menuDiagrama(const GolpeDiagrama& g, POINT pantalla) {
    asegurarAnalisis();
    HMENU m = nullptr;
    if (g.tipo == GolpeDiagrama::Tipo::Figura && g.linea > 0) {
        seleccionarLinea(g.linea);
        m = crearMenuFigura(g.linea);
    } else if (g.tipo == GolpeDiagrama::Tipo::Flecha) {
        const alglen::Diagrama& d = diagrama_.compuesto().items[(size_t)g.diagrama];
        int linea = 0;
        PosicionInsercion pos = PosicionInsercion::Despues;
        if (!alglen::insercionDeFlecha(editor().texto(), d, g.indice, linea, pos)) return;   // no se ofrece nada
        m = crearMenuFlecha(linea, pos);
    } else {
        return;
    }
    int id = 0;
    if (ganchoMenu) id = ganchoMenu(m);
    else {
        menuTemaPreparar(m);   // tema oscuro: elementos dibujados por el programa
        id = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN, pantalla.x, pantalla.y, 0, hwnd_, nullptr);
    }
    menuTemaDestruir(m);
    if (id) comando(id);
}

void Ventana::ejecutarIdInsertar(int id) {
    const int rel = id - ID_DIAG_INS_BASE;
    const int p = rel / 1000, i = rel % 1000;
    if (p < 0 || p > 2 || i >= (int)insLista_[p].size()) return;
    const std::string plantilla = insLista_[p][(size_t)i]->id;
    insertarPlantilla(insLinea_, (PosicionInsercion)p, plantilla);
}

}  // namespace ui
