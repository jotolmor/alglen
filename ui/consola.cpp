#include "consola.h"
#include "tema_win.h"

#include <richedit.h>
#include <shellapi.h>
#include <windowsx.h>

namespace ui {

static const wchar_t* kClase = L"AlglenConsola";
static const int kMaxLineas = 5000;

void Consola::registrarClase() {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = &Consola::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = kClase;
    RegisterClassExW(&wc);
}

HWND Consola::crear(HWND padre, int id) {
    cont_ = CreateWindowExW(WS_EX_CLIENTEDGE, kClase, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, 100, 100, padre,
                            (HMENU)(INT_PTR)id, instancia(), this);
    return cont_;
}

LRESULT CALLBACK Consola::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Consola* c;
    if (m == WM_NCCREATE) {
        c = static_cast<Consola*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        c->cont_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)c);
    } else {
        c = reinterpret_cast<Consola*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return c ? c->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

LRESULT CALLBACK Consola::subCampo(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR dato) {
    Consola* c = reinterpret_cast<Consola*>(dato);
    if (m == WM_CHAR && w == L'\r') {
        int n = GetWindowTextLengthW(h);
        std::wstring t((size_t)n + 1, L'\0');
        GetWindowTextW(h, &t[0], n + 1);
        t.resize((size_t)n);
        SetWindowTextW(h, L"");
        if (c->alEnviar) c->alEnviar(aUtf8(t));
        return 0;
    }
    if (m == WM_CHAR && w == 0x1B) return 0;
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, &Consola::subCampo, 1);
    return DefSubclassProc(h, m, w, l);
}

static const int kAltoCabecera = 22;

LRESULT Consola::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE:
            rich_ = CreateWindowExW(0, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY |
                                    ES_AUTOVSCROLL | ES_NOHIDESEL, 0, 0, 10, 10, cont_, (HMENU)10, instancia(), nullptr);
            etiqueta_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_LEFTNOWORDWRAP | SS_CENTERIMAGE, 0, 0, 10, 10, cont_,
                                        nullptr, instancia(), nullptr);
            edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, cont_,
                                    (HMENU)11, instancia(), nullptr);
            SetWindowSubclass(edit_, &Consola::subCampo, 1, (DWORD_PTR)this);
            SendMessageW(rich_, EM_SETEVENTMASK, 0, ENM_DROPFILES);
            DragAcceptFiles(rich_, TRUE);   // soltar un archivo sobre la consola tambien lo abre
            SendMessageW(etiqueta_, WM_SETFONT, (WPARAM)fuenteNegrita(), TRUE);
            aplicarFuente();
            aplicarTema();
            return 0;
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (n->hwndFrom == rich_ && n->code == EN_DROPFILES) {
                ENDROPFILES* d = reinterpret_cast<ENDROPFILES*>(l);
                wchar_t ruta[MAX_PATH * 4];
                UINT cuantos = DragQueryFileW((HDROP)d->hDrop, 0xFFFFFFFF, nullptr, 0);
                for (UINT k = 0; k < cuantos; ++k)
                    if (DragQueryFileW((HDROP)d->hDrop, k, ruta, (UINT)(sizeof ruta / sizeof ruta[0])) > 0)
                        PostMessageW(GetParent(cont_), WM_APP_ABRIR, 0, (LPARAM) new std::wstring(ruta));
                return 1;
            }
            return 0;
        }
        case WM_SIZE: distribuir(); return 0;
        case WM_SETFOCUS: SetFocus(entradaVisible_ ? edit_ : rich_); return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(cont_, &ps);
            RECT r;
            GetClientRect(cont_, &r);
            r.bottom = esc(kAltoCabecera);
            dibujarCabecera(dc, r, L"Consola");
            EndPaint(cont_, &ps);
            return 0;
        }
        case WM_ERASEBKGND: return 1;
        case WM_NCPAINT:
            if (tema().oscuro) {   // borde del panel con los colores del tema (sin 3D claro)
                temaBordeNC(cont_, tema().ventana, tema().borde);
                return 0;
            }
            break;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC dc = (HDC)w;
            const Tema& t = tema();
            SetTextColor(dc, m == WM_CTLCOLORSTATIC ? t.entrada : t.texto);
            SetBkColor(dc, t.fondo);
            static HBRUSH b = nullptr;
            static COLORREF ultimo = 0xFFFFFFFF;
            if (!b || ultimo != t.fondo) {
                if (b) DeleteObject(b);
                b = CreateSolidBrush(t.fondo);
                ultimo = t.fondo;
            }
            return (LRESULT)b;
        }
    }
    return DefWindowProcW(cont_, m, w, l);
}

void Consola::distribuir() {
    RECT r;
    GetClientRect(cont_, &r);
    int top = esc(kAltoCabecera);
    int altoEntrada = entradaVisible_ ? esc(30) : 0;
    MoveWindow(rich_, 0, top, r.right, std::max(0, (int)r.bottom - top - altoEntrada), TRUE);
    if (entradaVisible_) {
        int ancho = esc(190);
        MoveWindow(etiqueta_, esc(6), r.bottom - altoEntrada, ancho, altoEntrada, TRUE);
        MoveWindow(edit_, esc(6) + ancho, r.bottom - altoEntrada + esc(3), std::max(10, (int)r.right - ancho - esc(12)),
                   altoEntrada - esc(6), TRUE);
    }
}

void Consola::aplicarFuente() {
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof cf;
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_CHARSET;
    cf.yHeight = 10 * 20;
    wcscpy(cf.szFaceName, L"Consolas");
    SendMessageW(rich_, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
    SendMessageW(rich_, EM_SETCHARFORMAT, SCF_DEFAULT, (LPARAM)&cf);
    SendMessageW(edit_, WM_SETFONT, (WPARAM)fuenteMono(10), TRUE);
    SendMessageW(etiqueta_, WM_SETFONT, (WPARAM)fuenteNegrita(), TRUE);
    distribuir();
}

void Consola::aplicarTema() {
    temaHijos(cont_);   // barras de desplazamiento y borde del campo de entrada segun el tema
    SendMessageW(rich_, EM_SETBKGNDCOLOR, 0, tema().fondo);
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof cf;
    cf.dwMask = CFM_COLOR;
    cf.crTextColor = tema().texto;
    SendMessageW(rich_, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
    InvalidateRect(cont_, nullptr, TRUE);
    InvalidateRect(edit_, nullptr, TRUE);
}

void Consola::limpiar() {
    SendMessageW(rich_, EM_SETREADONLY, FALSE, 0);
    SetWindowTextW(rich_, L"");
    SendMessageW(rich_, EM_SETREADONLY, TRUE, 0);
    lineas_ = 0;
}

std::wstring Consola::textoPlano() const {
    int n = GetWindowTextLengthW(rich_);
    std::wstring t((size_t)n + 1, L'\0');
    GetWindowTextW(rich_, &t[0], n + 1);
    t.resize(wcslen(t.c_str()));
    return t;
}

void Consola::agregar(const std::wstring& texto, Tipo tipo) {
    const Tema& t = tema();
    CHARFORMAT2W cf = {};
    cf.cbSize = sizeof cf;
    cf.dwMask = CFM_COLOR | CFM_BOLD;
    switch (tipo) {
        case Tipo::Normal: cf.crTextColor = t.texto; break;
        case Tipo::Error: cf.crTextColor = t.error; cf.dwEffects = CFE_BOLD; break;
        case Tipo::Aviso: cf.crTextColor = t.aviso; break;
        case Tipo::Entrada: cf.crTextColor = t.entrada; break;
        case Tipo::Info: cf.crTextColor = t.info; break;
    }
    SendMessageW(rich_, EM_SETSEL, (WPARAM)-1, -1);
    SendMessageW(rich_, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    SendMessageW(rich_, EM_REPLACESEL, FALSE, (LPARAM)texto.c_str());
}

void Consola::recortar() {
    if (lineas_ <= kMaxLineas) return;
    int sobran = lineas_ - kMaxLineas;
    int fin = (int)SendMessageW(rich_, EM_LINEINDEX, sobran, 0);
    if (fin > 0) {
        SendMessageW(rich_, EM_SETSEL, 0, fin);
        SendMessageW(rich_, EM_REPLACESEL, FALSE, (LPARAM)L"");
        lineas_ = kMaxLineas;
    }
}

void Consola::escribir(const std::wstring& texto, Tipo tipo) { escribir(std::vector<Linea>{{texto, tipo}}); }

void Consola::escribir(const std::vector<Linea>& lineas) {
    if (lineas.empty()) return;
    SendMessageW(rich_, EM_SETREADONLY, FALSE, 0);
    SendMessageW(rich_, WM_SETREDRAW, FALSE, 0);
    // agrupa lineas consecutivas del mismo tipo para reducir llamadas
    size_t i = 0;
    while (i < lineas.size()) {
        Tipo tp = lineas[i].tipo;
        std::wstring bloque;
        while (i < lineas.size() && lineas[i].tipo == tp) {
            bloque += saltosARichEdit(lineas[i].texto);
            bloque += L"\r";
            ++lineas_;
            ++i;
        }
        agregar(bloque, tp);
    }
    recortar();
    SendMessageW(rich_, EM_SETSEL, (WPARAM)-1, -1);
    SendMessageW(rich_, EM_SCROLLCARET, 0, 0);
    SendMessageW(rich_, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(rich_, nullptr, TRUE);
    SendMessageW(rich_, EM_SETREADONLY, TRUE, 0);
}

void Consola::pedirEntrada(const std::wstring& pregunta) {
    pregunta_ = pregunta;
    entradaVisible_ = true;
    SetWindowTextW(etiqueta_, L"Escribe el dato y pulsa Enter:");
    ShowWindow(etiqueta_, SW_SHOW);
    ShowWindow(edit_, SW_SHOW);
    distribuir();
    SetWindowTextW(edit_, L"");
    SetFocus(edit_);
}

void Consola::ocultarEntrada() {
    if (!entradaVisible_) return;
    entradaVisible_ = false;
    if (GetFocus() == edit_) SetFocus(GetParent(cont_));   // la ventana principal devuelve el foco al editor
    ShowWindow(etiqueta_, SW_HIDE);
    ShowWindow(edit_, SW_HIDE);
    distribuir();
}

}  // namespace ui
