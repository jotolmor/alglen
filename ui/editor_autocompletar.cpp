// Alglen UI - autocompletado (frases del catalogo); la ventana emergente esta en lista_sugerencias.cpp
#include "../motor/catalogo.h"
#include "editor.h"
#include "lista_sugerencias.h"

namespace ui {

bool Editor::popupVisible() const { return popup_ && IsWindowVisible(popup_); }

std::wstring Editor::prefijoLinea(int& iniLinea, int& cursor) const {
    CHARRANGE sel;
    SendMessageW(ed_, EM_EXGETSEL, 0, (LPARAM)&sel);
    cursor = sel.cpMax;
    int linea = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, cursor);
    int ini = (int)SendMessageW(ed_, EM_LINEINDEX, linea, 0);
    std::wstring t = textoAncho();
    std::wstring antes = t.substr((size_t)ini, (size_t)std::max(0, cursor - ini));
    size_t k = 0;
    while (k < antes.size() && (antes[k] == L' ' || antes[k] == L'\t')) ++k;
    iniLinea = ini + (int)k;
    return antes.substr(k);
}

void Editor::cerrarPopup() {
    if (popup_) {
        DestroyWindow(popup_);
        popup_ = nullptr;
    }
    itemsInsertar_.clear();
}

void Editor::autocompletar() { abrirPopup(true); }

// Reconstruye la lista segun lo escrito en la linea. Devuelve (via popup_) si hay coincidencias.
void Editor::abrirPopup(bool forzar) {
    int ini, cur;
    std::wstring pref = prefijoLinea(ini, cur);
    std::wstring np = normalizar(pref);
    while (!np.empty() && np.back() == L' ') np.pop_back();

    std::vector<Sugerencia> mostrar;
    std::vector<std::wstring> insertar;
    auto agregar = [&](const alglen::Plantilla& p) {
        std::wstring ej = aAncha(p.ejemplo);
        for (const auto& x : insertar)
            if (x == ej) return;
        insertar.push_back(ej);
        mostrar.push_back({ej, aAncha(p.descripcion), aAncha(p.categoria)});
    };
    const auto& cat = alglen::catalogo();
    for (const auto& p : cat)
        if (np.empty() || normalizar(aAncha(p.ejemplo)).compare(0, np.size(), np) == 0) agregar(p);
    int marcados = insertar.empty() ? 0 : (int)np.size();   // solo se subraya cuando coincide el principio
    if (insertar.empty() && !np.empty())
        for (const auto& p : cat)
            if (normalizar(aAncha(p.ejemplo)).find(np) != std::wstring::npos) agregar(p);
    if (insertar.empty() && !np.empty()) {
        // busqueda por palabras sueltas: todas deben aparecer en la frase o su descripcion
        std::vector<std::wstring> palabras;
        for (size_t i = 0; i < np.size();) {
            size_t j = np.find(L' ', i);
            if (j == std::wstring::npos) j = np.size();
            if (j > i) palabras.push_back(np.substr(i, j - i));
            i = j + 1;
        }
        for (const auto& p : cat) {
            std::wstring todo = normalizar(aAncha(p.ejemplo) + L" " + aAncha(p.descripcion));
            bool ok = !palabras.empty();
            for (const auto& w : palabras)
                if (todo.find(w) == std::wstring::npos) { ok = false; break; }
            if (ok) agregar(p);
        }
    }
    // Ctrl+Espacio sin coincidencias: ensena todas las frases. Si la linea ya se entiende, lo elegido se escribe
    // debajo en vez de sustituirla.
    popupDebajo_ = false;
    if (insertar.empty() && forzar) {
        for (const auto& p : cat) agregar(p);
        int linea = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, ini) + 1;
        popupDebajo_ = !np.empty() && !errores_.count(linea);
    }
    if (insertar.empty()) {
        cerrarPopup();
        return;
    }
    itemsInsertar_ = insertar;
    popupIniLinea_ = ini;

    if (!popup_) popup_ = crearListaSugerencias(GetAncestor(cont_, GA_ROOT), ed_, kMensajeAceptar);
    ponerSugerencias(popup_, std::move(mostrar), marcados);

    // posicion: bajo el cursor
    POINTL pt = {0, 0};
    SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&pt, cur);
    POINT p = {pt.x, pt.y};
    ClientToScreen(ed_, &p);
    colocarSugerencias(popup_, p, esc(20));
}

void Editor::filtrarPopup() {
    int ini, cur;
    prefijoLinea(ini, cur);
    if (ini != popupIniLinea_) {   // el cursor cambio de linea
        cerrarPopup();
        return;
    }
    abrirPopup(false);
}

void Editor::aceptarPopup() {
    if (!popup_) return;
    int sel = seleccionSugerencia(popup_);
    if (sel < 0 || sel >= (int)itemsInsertar_.size()) {
        cerrarPopup();
        return;
    }
    std::wstring texto = itemsInsertar_[(size_t)sel];
    int ini = popupIniLinea_, cur, dummy;
    bool debajo = popupDebajo_;
    prefijoLinea(dummy, cur);
    cerrarPopup();
    if (debajo) {
        int linea = (int)SendMessageW(ed_, EM_EXLINEFROMCHAR, 0, cur);
        int iniFila = (int)SendMessageW(ed_, EM_LINEINDEX, linea, 0);
        int fin = iniFila + (int)SendMessageW(ed_, EM_LINELENGTH, iniFila, 0);
        CHARRANGE r = {fin, fin};
        SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
        sangriaAutomatica();
    } else {
        CHARRANGE r = {ini, cur};
        SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    }
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)texto.c_str());
    SetFocus(ed_);
}

bool Editor::teclaPopup(WPARAM tecla) {
    int n = cuentaSugerencias(popup_);
    switch (tecla) {
        case VK_DOWN: moverSugerencia(popup_, 1); return true;
        case VK_UP: moverSugerencia(popup_, -1); return true;
        case VK_NEXT: moverSugerencia(popup_, std::min(n, 8)); return true;
        case VK_PRIOR: moverSugerencia(popup_, -std::min(n, 8)); return true;
        case VK_ESCAPE: cerrarPopup(); return true;
        case VK_LEFT:
        case VK_RIGHT:
        case VK_HOME:
        case VK_END: cerrarPopup(); return false;
        default: return false;
    }
}

}  // namespace ui
