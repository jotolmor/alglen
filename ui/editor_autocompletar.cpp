// Alglen UI - lista emergente de autocompletado (frases del catalogo)
#include <windowsx.h>

#include "../motor/catalogo.h"
#include "editor.h"
#include "tema_win.h"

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
    if (insertar.empty() && forzar)   // Ctrl+Espacio sin coincidencias: ensena todas las frases
        for (const auto& p : cat) agregar(p);
    if (insertar.empty()) {
        cerrarPopup();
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
    temaVisual(popup_);   // barra de desplazamiento oscura (si el tema es oscuro)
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

// Lista de autocompletado con el tema oscuro (en claro la dibuja el sistema).
static void pintarListaOscura(HWND h, HDC dc) {
    const Tema& t = tema();
    RECT rc;
    GetClientRect(h, &rc);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1, (int)rc.right), std::max(1, (int)rc.bottom));
    HGDIOBJ vb = SelectObject(mem, bmp);
    FillRect(mem, &rc, temaPincel(t.menuFondo));
    HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    HGDIOBJ vf = SelectObject(mem, f ? f : fuenteUI());
    SetBkMode(mem, TRANSPARENT);
    int n = (int)SendMessageW(h, LB_GETCOUNT, 0, 0), sel = (int)SendMessageW(h, LB_GETCURSEL, 0, 0);
    int primero = (int)SendMessageW(h, LB_GETTOPINDEX, 0, 0);
    for (int i = primero; i < n; ++i) {
        RECT ri;
        if (SendMessageW(h, LB_GETITEMRECT, (WPARAM)i, (LPARAM)&ri) == LB_ERR || ri.top >= rc.bottom) break;
        bool activo = i == sel;
        if (activo) FillRect(mem, &ri, temaPincel(t.menuSel));
        int len = (int)SendMessageW(h, LB_GETTEXTLEN, (WPARAM)i, 0);
        if (len <= 0) continue;
        std::wstring s((size_t)len + 1, L'\0');
        SendMessageW(h, LB_GETTEXT, (WPARAM)i, (LPARAM)&s[0]);
        s.resize((size_t)len);
        size_t sep = s.find(L"   —   ");   // "ejemplo   —   descripcion"
        RECT rt = ri;
        rt.left += esc(8);
        rt.right -= esc(8);
        RECT medida = rt;
        std::wstring ej = sep == std::wstring::npos ? s : s.substr(0, sep);
        DrawTextW(mem, ej.c_str(), -1, &medida, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_CALCRECT);
        SetTextColor(mem, activo ? t.sobreAcento : t.texto);
        DrawTextW(mem, ej.c_str(), -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (sep != std::wstring::npos) {
            RECT rd = ri;
            rd.left = std::min((int)rd.right, (int)medida.right + esc(14));
            rd.right -= esc(8);
            SetTextColor(mem, activo ? mezclarColor(t.sobreAcento, t.menuSel, 22) : t.tenue);
            DrawTextW(mem, s.c_str() + sep + 7, -1, &rd, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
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
    if (tema().oscuro) {
        if (m == WM_ERASEBKGND) return 1;
        if (m == WM_PAINT) {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            pintarListaOscura(h, dc);
            EndPaint(h, &ps);
            return 0;
        }
        if (m == WM_PRINTCLIENT) {
            pintarListaOscura(h, (HDC)w);
            return 0;
        }
    }
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, &Editor::subLista, 1);
    return DefSubclassProc(h, m, w, l);
}

}  // namespace ui
