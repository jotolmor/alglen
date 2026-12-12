#include "variables.h"
#include "tema_win.h"

namespace ui {

static const wchar_t* kClase = L"AlglenVariables";
static const int kAltoCabecera = 22;

void PanelVariables::registrarClase() {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &PanelVariables::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kClase;
    RegisterClassExW(&wc);
}

HWND PanelVariables::crear(HWND padre, int id) {
    cont_ = CreateWindowExW(WS_EX_CLIENTEDGE, kClase, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 100, 100, padre,
                            (HMENU)(INT_PTR)id, instancia(), this);
    return cont_;
}

LRESULT CALLBACK PanelVariables::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    PanelVariables* p;
    if (m == WM_NCCREATE) {
        p = static_cast<PanelVariables*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        p->cont_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)p);
    } else {
        p = reinterpret_cast<PanelVariables*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return p ? p->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

static std::wstring nombreTipo(const alglen::Valor& v) {
    switch (v.tipo) {
        case alglen::Valor::Tipo::Nulo: return L"sin valor";
        case alglen::Valor::Tipo::Numero: return L"número";
        case alglen::Valor::Tipo::Texto: return L"texto";
        case alglen::Valor::Tipo::Logico: return L"lógico";
        case alglen::Valor::Tipo::Lista: return L"lista";
    }
    return L"";
}

static std::wstring textoValor(const alglen::Valor& v) {
    std::wstring s;
    if (v.tipo == alglen::Valor::Tipo::Texto) s = L"\"" + aAncha(v.txt) + L"\"";
    else s = aAncha(v.aTexto());
    for (auto& c : s)
        if (c == L'\r' || c == L'\n' || c == L'\t') c = L' ';
    if (s.size() > 300) s = s.substr(0, 297) + L"...";
    return s;
}

LRESULT PanelVariables::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE: {
            lv_ = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
                                  LVS_SHOWSELALWAYS | LVS_OWNERDATA, 0, 0, 10, 10, cont_, (HMENU)20, instancia(), nullptr);
            ListView_SetExtendedListViewStyle(lv_, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_GRIDLINES |
                                              LVS_EX_LABELTIP);
            const wchar_t* cab[3] = {L"Nombre", L"Tipo", L"Valor"};
            for (int i = 0; i < 3; ++i) {
                LVCOLUMNW c = {};
                c.mask = LVCF_TEXT | LVCF_WIDTH;
                c.pszText = const_cast<wchar_t*>(cab[i]);
                c.cx = esc(i == 0 ? 110 : i == 1 ? 80 : 200);
                SendMessageW(lv_, LVM_INSERTCOLUMNW, (WPARAM)i, (LPARAM)&c);
            }
            aplicarFuente();
            aplicarTema();
            return 0;
        }
        case WM_SIZE: distribuir(); return 0;
        case WM_SETFOCUS: SetFocus(lv_); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_NCPAINT:
            if (tema().oscuro) {   // borde del panel con los colores del tema (sin 3D claro)
                temaBordeNC(cont_, tema().ventana, tema().borde);
                return 0;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(cont_, &ps);
            RECT r;
            GetClientRect(cont_, &r);
            r.bottom = esc(kAltoCabecera);
            dibujarCabecera(dc, r, L"Variables");
            EndPaint(cont_, &ps);
            return 0;
        }
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (n->hwndFrom != lv_) break;
            if (n->code == LVN_GETDISPINFOW) {
                NMLVDISPINFOW* d = reinterpret_cast<NMLVDISPINFOW*>(l);
                if ((d->item.mask & LVIF_TEXT) && d->item.iItem >= 0 && d->item.iItem < (int)nombres_.size()) {
                    const std::wstring& s = d->item.iSubItem == 0 ? nombres_[(size_t)d->item.iItem]
                                          : d->item.iSubItem == 1 ? tipos_[(size_t)d->item.iItem]
                                                                  : valores_[(size_t)d->item.iItem];
                    wcsncpy(d->item.pszText, s.c_str(), (size_t)d->item.cchTextMax - 1);
                    d->item.pszText[d->item.cchTextMax - 1] = 0;
                }
                return 0;
            }
            if (n->code == NM_CUSTOMDRAW) {
                NMLVCUSTOMDRAW* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(l);
                const Tema& t = tema();
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    size_t i = (size_t)cd->nmcd.dwItemSpec;
                    if (i < cambiada_.size() && cambiada_[i]) {
                        cd->clrTextBk = t.oscuro ? RGB(80, 70, 20) : RGB(255, 243, 176);
                        cd->clrText = t.texto;
                    }
                    return t.oscuro ? CDRF_NOTIFYPOSTPAINT : CDRF_DODEFAULT;   // oscuro: despues se dibuja la cuadricula suave
                }
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPOSTPAINT && t.oscuro) {
                    RECT fila;
                    if (ListView_GetItemRect(lv_, (int)cd->nmcd.dwItemSpec, &fila, LVIR_BOUNDS)) {
                        HBRUSH b = CreateSolidBrush(t.borde);
                        RECT h = {fila.left, fila.bottom - 1, fila.right, fila.bottom};
                        FillRect(cd->nmcd.hdc, &h, b);
                        if (HWND cab = ListView_GetHeader(lv_)) {   // separadores de columna alineados con los de la cabecera
                            int cols = Header_GetItemCount(cab);
                            for (int c = 0; c < cols; ++c) {
                                RECT rc;
                                if (!Header_GetItemRect(cab, c, &rc)) continue;
                                RECT v = {rc.right - 1, fila.top, rc.right, fila.bottom};
                                FillRect(cd->nmcd.hdc, &v, b);
                            }
                        }
                        DeleteObject(b);
                    }
                }
                return CDRF_DODEFAULT;
            }
            break;
        }
    }
    return DefWindowProcW(cont_, m, w, l);
}

void PanelVariables::distribuir() {
    RECT r;
    GetClientRect(cont_, &r);
    int top = esc(kAltoCabecera);
    MoveWindow(lv_, 0, top, r.right, std::max(0, (int)r.bottom - top), TRUE);
    int total = r.right - GetSystemMetrics(SM_CXVSCROLL);
    int c0 = total * 28 / 100, c1 = total * 16 / 100;
    ListView_SetColumnWidth(lv_, 0, c0);
    ListView_SetColumnWidth(lv_, 1, c1);
    ListView_SetColumnWidth(lv_, 2, std::max(40, total - c0 - c1));
}

void PanelVariables::aplicarFuente() {
    SendMessageW(lv_, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
    distribuir();
}

void PanelVariables::aplicarTema() {
    const Tema& t = tema();
    DWORD ex = LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP | (t.oscuro ? 0 : LVS_EX_GRIDLINES);
    ListView_SetExtendedListViewStyle(lv_, ex);
    temaLista(lv_, true);   // colores, cabecera oscura, barras de desplazamiento y cuadricula segun el tema
    InvalidateRect(cont_, nullptr, TRUE);
}

void PanelVariables::limpiar() {
    nombres_.clear();
    tipos_.clear();
    valores_.clear();
    cambiada_.clear();
    anteriores_.clear();
    ListView_SetItemCount(lv_, 0);
    InvalidateRect(lv_, nullptr, TRUE);
}

void PanelVariables::actualizar(const std::vector<Fila>& vars) {
    std::vector<std::wstring> n, t, v;
    std::vector<bool> c;
    std::map<std::wstring, std::wstring> nuevo;
    for (const auto& f : vars) {
        std::wstring nom = aAncha(f.first), val = textoValor(f.second);
        n.push_back(nom);
        t.push_back(nombreTipo(f.second));
        v.push_back(val);
        auto it = anteriores_.find(nom);
        c.push_back(!anteriores_.empty() ? (it == anteriores_.end() || it->second != val) : false);
        nuevo[nom] = val;
    }
    bool igual = n == nombres_ && t == tipos_ && v == valores_ && c == cambiada_;
    nombres_.swap(n);
    tipos_.swap(t);
    valores_.swap(v);
    cambiada_.swap(c);
    anteriores_.swap(nuevo);
    if (igual) return;
    ListView_SetItemCount(lv_, (int)nombres_.size());
    InvalidateRect(lv_, nullptr, FALSE);
}

}  // namespace ui
