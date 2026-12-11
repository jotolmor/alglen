// Alglen UI - lista emergente de autocompletado (frases del catalogo)
#include <windowsx.h>

#include "../motor/catalogo.h"
#include "editor.h"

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

    std::vector<std::wstring> mostrar, insertar;
    auto agregar = [&](const alglen::Plantilla& p) {
        std::wstring ej = aAncha(p.ejemplo);
        for (const auto& x : insertar)
            if (x == ej) return;
        insertar.push_back(ej);
        std::wstring linea = ej;
        if (!p.descripcion.empty()) linea += L"   —   " + aAncha(p.descripcion);
        mostrar.push_back(linea);
    };
    const auto& cat = alglen::catalogo();
    for (const auto& p : cat)
        if (np.empty() || normalizar(aAncha(p.ejemplo)).compare(0, np.size(), np) == 0) agregar(p);
    if (insertar.empty() && !np.empty())
        for (const auto& p : cat)
            if (normalizar(aAncha(p.ejemplo)).find(np) != std::wstring::npos) agregar(p);
    if (insertar.empty()) {
        cerrarPopup();
        if (forzar) MessageBeep(MB_ICONASTERISK);
        return;
    }
    itemsInsertar_ = insertar;
    popupIniLinea_ = ini;

    if (!popup_) {
        popup_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, L"LISTBOX", L"",
                                 WS_POPUP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS,
                                 0, 0, 100, 100, GetAncestor(cont_, GA_ROOT), nullptr, instancia(), nullptr);
        SendMessageW(popup_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
        SetWindowSubclass(popup_, &Editor::subLista, 1, (DWORD_PTR)this);
    }
    SendMessageW(popup_, WM_SETREDRAW, FALSE, 0);
    SendMessageW(popup_, LB_RESETCONTENT, 0, 0);
    for (const auto& s : mostrar) SendMessageW(popup_, LB_ADDSTRING, 0, (LPARAM)s.c_str());
    SendMessageW(popup_, LB_SETCURSEL, 0, 0);
    SendMessageW(popup_, WM_SETREDRAW, TRUE, 0);

    // posicion: bajo el cursor
    POINTL pt = {0, 0};
    SendMessageW(ed_, EM_POSFROMCHAR, (WPARAM)&pt, cur);
    POINT p = {pt.x, pt.y};
    ClientToScreen(ed_, &p);
    int itemH = (int)SendMessageW(popup_, LB_GETITEMHEIGHT, 0, 0);
    int filas = std::min((int)mostrar.size(), 10);
    int alto = itemH * filas + 4;
    int ancho = esc(640);
    HMONITOR mon = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(mon, &mi);
    ancho = std::min(ancho, (int)(mi.rcWork.right - mi.rcWork.left) - 20);
    int x = std::min((int)p.x, (int)mi.rcWork.right - ancho - 4);
    int y = p.y + esc(20);
    if (y + alto > mi.rcWork.bottom) y = p.y - alto - 4;
    SetWindowPos(popup_, HWND_TOPMOST, x, y, ancho, alto, SWP_NOACTIVATE | SWP_SHOWWINDOW);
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
    int sel = (int)SendMessageW(popup_, LB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= (int)itemsInsertar_.size()) {
        cerrarPopup();
        return;
    }
    std::wstring texto = itemsInsertar_[(size_t)sel];
    int ini = popupIniLinea_, cur, dummy;
    prefijoLinea(dummy, cur);
    cerrarPopup();
    CHARRANGE r = {ini, cur};
    SendMessageW(ed_, EM_EXSETSEL, 0, (LPARAM)&r);
    SendMessageW(ed_, EM_REPLACESEL, TRUE, (LPARAM)texto.c_str());
    SetFocus(ed_);
}

bool Editor::teclaPopup(WPARAM tecla) {
    int n = (int)SendMessageW(popup_, LB_GETCOUNT, 0, 0);
    int sel = (int)SendMessageW(popup_, LB_GETCURSEL, 0, 0);
    switch (tecla) {
        case VK_DOWN: sel = std::min(n - 1, sel + 1); break;
        case VK_UP: sel = std::max(0, sel - 1); break;
        case VK_NEXT: sel = std::min(n - 1, sel + 8); break;
        case VK_PRIOR: sel = std::max(0, sel - 8); break;
        case VK_ESCAPE: cerrarPopup(); return true;
        case VK_LEFT:
        case VK_RIGHT:
        case VK_HOME:
        case VK_END: cerrarPopup(); return false;
        default: return false;
    }
    SendMessageW(popup_, LB_SETCURSEL, sel, 0);
    return true;
}

LRESULT CALLBACK Editor::subLista(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR dato) {
    Editor* e = reinterpret_cast<Editor*>(dato);
    if (m == WM_LBUTTONDOWN) {
        LRESULT r = DefSubclassProc(h, m, w, l);
        return r;
    }
    if (m == WM_LBUTTONDBLCLK) {
        e->aceptarPopup();
        return 0;
    }
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, &Editor::subLista, 1);
    return DefSubclassProc(h, m, w, l);
}

}  // namespace ui
