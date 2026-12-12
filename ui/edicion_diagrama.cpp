#include "edicion_diagrama.h"
#include "tema_win.h"

namespace ui {

namespace {

const wchar_t* kClaseFrase = L"AlglenEditarFrase";

struct DatosFrase {
    std::wstring titulo, original;
    const ValidarFrase* validar = nullptr;
    std::string resultado;
    bool aceptado = false, terminado = false, hayError = false;
    HWND etiqueta = nullptr, texto = nullptr, error = nullptr, bAceptar = nullptr, bCancelar = nullptr, bForzar = nullptr;
    HBRUSH fondo = nullptr;
};

std::wstring leerCampo(HWND e) {
    int n = GetWindowTextLengthW(e);
    std::wstring t((size_t)n + 1, L'\0');
    GetWindowTextW(e, &t[0], n + 1);
    t.resize((size_t)n);
    return t;
}

void distribuir(HWND h, DatosFrase* d) {
    RECT r;
    GetClientRect(h, &r);
    const int m = esc(12), alto = esc(26), bw = esc(110), bwForzar = esc(190);
    MoveWindow(d->etiqueta, m, m, r.right - 2 * m, alto - 6, TRUE);
    MoveWindow(d->texto, m, m + alto, r.right - 2 * m, alto, TRUE);
    MoveWindow(d->error, m, m + 2 * alto + esc(6), r.right - 2 * m, r.bottom - (m + 2 * alto + esc(6)) - alto - 2 * m, TRUE);
    const int y = r.bottom - m - alto;
    MoveWindow(d->bCancelar, r.right - m - bw, y, bw, alto, TRUE);
    MoveWindow(d->bAceptar, r.right - 2 * m - 2 * bw, y, bw, alto, TRUE);
    MoveWindow(d->bForzar, m, y, bwForzar, alto, TRUE);
}

void terminar(HWND h, DatosFrase* d, bool aceptado, const std::wstring& texto) {
    d->aceptado = aceptado;
    if (aceptado) d->resultado = aUtf8(texto);
    d->terminado = true;
    DestroyWindow(h);
}

void aceptar(HWND h, DatosFrase* d, bool forzar) {
    std::wstring t = leerCampo(d->texto);
    if (!forzar && d->validar && *d->validar) {
        std::string sug;
        std::string e = (*d->validar)(aUtf8(t), sug);
        if (!e.empty()) {
            std::wstring m = L"No se puede aplicar: " + aAncha(e);
            if (!sug.empty()) m += L"\n¿Quisiste decir: «" + aAncha(sug) + L"»?";
            SetWindowTextW(d->error, m.c_str());
            ShowWindow(d->bForzar, SW_SHOW);
            d->hayError = true;
            SetFocus(d->texto);
            SendMessageW(d->texto, EM_SETSEL, 0, -1);
            return;
        }
    }
    terminar(h, d, true, t);
}

LRESULT CALLBACK procFrase(HWND h, UINT m, WPARAM w, LPARAM l) {
    DatosFrase* d = reinterpret_cast<DatosFrase*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
        case WM_NCCREATE:
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
            break;
        case WM_CREATE: {
            d = reinterpret_cast<DatosFrase*>(GetWindowLongPtrW(h, GWLP_USERDATA));
            d->fondo = CreateSolidBrush(tema().panelFondo);
            d->etiqueta = CreateWindowExW(0, L"STATIC", L"Frase (se conserva la sangría, el \":\" y el punto final):", WS_CHILD | WS_VISIBLE, 0, 0, 10,
                                          10, h, nullptr, instancia(), nullptr);
            d->texto = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", d->original.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 10,
                                       10, h, (HMENU)(INT_PTR)ID_FRA_TEXTO, instancia(), nullptr);
            d->error = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, h, (HMENU)(INT_PTR)ID_FRA_ERROR,
                                       instancia(), nullptr);
            d->bAceptar = CreateWindowExW(0, L"BUTTON", L"Aceptar", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 10, 10, h,
                                          (HMENU)(INT_PTR)IDOK, instancia(), nullptr);
            d->bCancelar = CreateWindowExW(0, L"BUTTON", L"Cancelar", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, h,
                                           (HMENU)(INT_PTR)IDCANCEL, instancia(), nullptr);
            d->bForzar = CreateWindowExW(0, L"BUTTON", L"Aplicar de todos modos", WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0, 0, 10, 10, h,
                                         (HMENU)(INT_PTR)ID_FRA_FORZAR, instancia(), nullptr);
            for (HWND c : {d->etiqueta, d->texto, d->error, d->bAceptar, d->bCancelar, d->bForzar})
                SendMessageW(c, WM_SETFONT, (WPARAM)fuenteUI(), TRUE);
            distribuir(h, d);
            return 0;
        }
        case WM_SIZE:
            if (d) distribuir(h, d);
            return 0;
        case DM_GETDEFID: return MAKELONG(IDOK, DC_HASDEFID);
        case WM_CTLCOLORSTATIC: {
            {
                LRESULT r;
                if (temaCtlColor(m, w, l, r)) {
                    if (d && (HWND)l == d->error) SetTextColor((HDC)w, tema().error);
                    return r;
                }
            }
            HDC dc = (HDC)w;
            SetBkColor(dc, tema().panelFondo);
            SetTextColor(dc, d && (HWND)l == d->error ? tema().error : tema().texto);
            return (LRESULT)d->fondo;
        }
        case WM_CTLCOLOREDIT: {
            {
                LRESULT r;
                if (temaCtlColor(m, w, l, r)) return r;
            }
            HDC dc = (HDC)w;
            SetBkColor(dc, tema().fondo);
            SetTextColor(dc, tema().texto);
            static HBRUSH b = nullptr;
            if (b) DeleteObject(b);
            b = CreateSolidBrush(tema().fondo);
            return (LRESULT)b;
        }
        case WM_ERASEBKGND: {
            if (temaFondoDialogo(h, (HDC)w)) return 1;
            RECT r;
            GetClientRect(h, &r);
            FillRect((HDC)w, &r, d->fondo);
            return 1;
        }
        case WM_COMMAND:
            switch (LOWORD(w)) {
                case IDOK: aceptar(h, d, false); return 0;
                case ID_FRA_FORZAR: aceptar(h, d, true); return 0;
                case IDCANCEL: terminar(h, d, false, L""); return 0;
                case ID_FRA_TEXTO:
                    if (HIWORD(w) == EN_CHANGE && d->hayError) {   // lo escrito ya no es lo que se valido
                        d->hayError = false;
                        SetWindowTextW(d->error, L"");
                        ShowWindow(d->bForzar, SW_HIDE);
                    }
                    return 0;
            }
            break;
        case WM_CLOSE: terminar(h, d, false, L""); return 0;
        case WM_DESTROY:
            if (d && d->fondo) {
                DeleteObject(d->fondo);
                d->fondo = nullptr;
            }
            return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

}  // namespace

bool dialogoEditarFrase(HWND padre, const std::wstring& titulo, const std::string& original, const ValidarFrase& validar,
                        std::string& resultado) {
    static bool registrada = false;
    if (!registrada) {
        registrada = true;
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof wc;
        wc.lpfnWndProc = procFrase;
        wc.hInstance = instancia();
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = kClaseFrase;
        RegisterClassExW(&wc);
    }
    DatosFrase d;
    d.titulo = titulo;
    d.original = aAncha(original);
    d.validar = &validar;
    RECT pr = {0, 0, 800, 600};
    if (padre) GetWindowRect(padre, &pr);
    const int w = esc(560), h = esc(230);
    int x = pr.left + ((pr.right - pr.left) - w) / 2, y = pr.top + ((pr.bottom - pr.top) - h) / 3;
    HWND dlg = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, kClaseFrase, titulo.c_str(),
                               WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, x, y, w, h, padre, nullptr, instancia(), &d);
    if (!dlg) return false;
    if (padre) EnableWindow(padre, FALSE);
    temaRegistrar(dlg);   // titulo y controles segun el tema (antes de mostrar: sin parpadeo)
    ShowWindow(dlg, SW_SHOW);
    SetFocus(d.texto);
    SendMessageW(d.texto, EM_SETSEL, 0, -1);
    if (g_alMostrarModal) g_alMostrarModal(dlg);
    MSG m;
    while (!d.terminado && GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (IsDialogMessageW(dlg, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    if (padre) {
        EnableWindow(padre, TRUE);
        SetForegroundWindow(padre);
    }
    if (d.aceptado) resultado = d.resultado;
    return d.aceptado;
}

}  // namespace ui
