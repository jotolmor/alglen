// Alglen UI - ventana emergente de sugerencias
#include "lista_sugerencias.h"

#include <windowsx.h>

#include <algorithm>

#include "resaltado.h"

namespace ui {
namespace {

const wchar_t* const kClase = L"AlglenSugerencias";
const int kFilas = 8;   // filas visibles como maximo

struct Estado {
    std::vector<Sugerencia> items;
    int sel = 0, primero = 0, marcados = 0;
    HWND avisar = nullptr;
    UINT mensaje = 0;
};

Estado* estado(HWND h) { return reinterpret_cast<Estado*>(GetWindowLongPtrW(h, GWLP_USERDATA)); }

int altoFila() { return esc(28); }
int margen() { return esc(4); }
int altoPie() { return esc(46); }
int filasVisibles(const Estado& e) { return std::min((int)e.items.size(), kFilas); }
int altoTotal(const Estado& e) { return margen() * 2 + altoFila() * filasVisibles(e) + altoPie(); }

void verSeleccion(Estado& e) {
    if (e.sel < e.primero) e.primero = e.sel;
    if (e.sel >= e.primero + kFilas) e.primero = e.sel - kFilas + 1;
    e.primero = std::max(0, std::min(e.primero, (int)e.items.size() - filasVisibles(e)));
}

void rellenar(HDC dc, const RECT& r, COLORREF c) {
    SetDCBrushColor(dc, c);
    FillRect(dc, &r, (HBRUSH)GetStockObject(DC_BRUSH));
}

void redondeado(HDC dc, const RECT& r, COLORREF c, int radio) {
    SetDCBrushColor(dc, c);
    SetDCPenColor(dc, c);
    HGDIOBJ vb = SelectObject(dc, GetStockObject(DC_BRUSH)), vp = SelectObject(dc, GetStockObject(DC_PEN));
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radio, radio);
    SelectObject(dc, vb);
    SelectObject(dc, vp);
}

// La frase, con los mismos colores que en el editor. Devuelve nada: recorta en "derecha".
void pintarFrase(HDC dc, const std::wstring& frase, int x, const RECT& fila, int derecha, int marcados) {
    const Tema& t = tema();
    std::vector<COLORREF> color(frase.size(), t.texto);
    std::vector<Tramo> tramos;
    tokenizar(frase, tramos);
    for (const Tramo& tr : tramos) {
        COLORREF c = t.texto;
        switch (tr.tipo) {
            case Tramo::Verbo: c = t.verbo; break;
            case Tramo::Clave: c = t.clave; break;
            case Tramo::Literal: c = t.literal; break;
            case Tramo::Cadena: c = t.cadena; break;
            case Tramo::Numero: c = t.numero; break;
            case Tramo::Comentario: c = t.comentario; break;
        }
        for (int i = std::max(0, tr.ini); i < std::min((int)frase.size(), tr.fin); ++i) color[(size_t)i] = c;
    }
    SelectObject(dc, fuenteMono(10));
    TEXTMETRICW tm;
    GetTextMetricsW(dc, &tm);
    int y = fila.top + (fila.bottom - fila.top - tm.tmHeight) / 2;
    RECT recorte = {x, fila.top, derecha, fila.bottom};
    int px = x;
    for (size_t i = 0; i < frase.size() && px < derecha;) {
        size_t j = i + 1;
        while (j < frase.size() && color[j] == color[i]) ++j;
        SetTextColor(dc, color[i]);
        ExtTextOutW(dc, px, y, ETO_CLIPPED, &recorte, frase.c_str() + i, (UINT)(j - i), nullptr);
        SIZE s;
        GetTextExtentPoint32W(dc, frase.c_str() + i, (int)(j - i), &s);
        px += s.cx;
        i = j;
    }
    // subraya lo que ya esta escrito
    int n = std::min(marcados, (int)frase.size());
    if (n > 0) {
        SIZE s;
        GetTextExtentPoint32W(dc, frase.c_str(), n, &s);
        RECT raya = {x, y + tm.tmHeight, std::min(derecha, x + (int)s.cx), y + tm.tmHeight + esc(2)};
        rellenar(dc, raya, t.acento);
    }
}

void pintar(HWND h, HDC destino) {
    Estado* e = estado(h);
    if (!e) return;
    const Tema& t = tema();
    RECT rc;
    GetClientRect(h, &rc);
    HDC dc = CreateCompatibleDC(destino);
    HBITMAP bmp = CreateCompatibleBitmap(destino, std::max(1, (int)rc.right), std::max(1, (int)rc.bottom));
    HGDIOBJ vb = SelectObject(dc, bmp);
    HGDIOBJ vf = SelectObject(dc, fuenteUI());
    SetBkMode(dc, TRANSPARENT);
    rellenar(dc, rc, t.menuFondo);

    int total = (int)e->items.size(), filas = filasVisibles(*e);
    bool hayBarra = total > filas;
    for (int k = 0; k < filas; ++k) {
        int i = e->primero + k;
        const Sugerencia& s = e->items[(size_t)i];
        RECT fila = {margen(), margen() + k * altoFila(), rc.right - margen() - (hayBarra ? esc(6) : 0), 0};
        fila.bottom = fila.top + altoFila();
        if (i == e->sel) {
            redondeado(dc, fila, mezclarColor(t.menuFondo, t.acento, t.oscuro ? 28 : 16), esc(8));
            RECT barra = {fila.left, fila.top + esc(6), fila.left + esc(3), fila.bottom - esc(6)};
            redondeado(dc, barra, t.acento, esc(3));
        }
        SelectObject(dc, fuenteUI());
        SIZE et;
        GetTextExtentPoint32W(dc, s.categoria.c_str(), (int)s.categoria.size(), &et);
        RECT rcat = {fila.right - esc(10) - et.cx, fila.top, fila.right - esc(10), fila.bottom};
        SetTextColor(dc, t.tenue);
        DrawTextW(dc, s.categoria.c_str(), -1, &rcat, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        pintarFrase(dc, s.frase, fila.left + esc(12), fila, rcat.left - esc(12), e->marcados);
    }
    if (hayBarra) {   // barra de desplazamiento fina
        int altura = filas * altoFila();
        int pulgar = std::max(esc(16), MulDiv(altura, filas, total));
        int y = margen() + MulDiv(altura - pulgar, e->primero, total - filas);
        RECT r = {rc.right - margen() - esc(3), y, rc.right - margen(), y + pulgar};
        redondeado(dc, r, t.borde, esc(3));
    }

    // pie: descripcion de la frase elegida y teclas
    RECT pie = {0, rc.bottom - altoPie(), rc.right, rc.bottom};
    rellenar(dc, pie, t.superficie);
    RECT linea = {0, pie.top, rc.right, pie.top + 1};
    rellenar(dc, linea, t.borde);
    SelectObject(dc, fuenteUI());
    if (e->sel >= 0 && e->sel < total) {
        RECT rd = {esc(14), pie.top + esc(5), rc.right - esc(14), pie.top + esc(24)};
        SetTextColor(dc, t.texto);
        DrawTextW(dc, e->items[(size_t)e->sel].descripcion.c_str(), -1, &rd,
                  DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    RECT rk = {esc(14), pie.top + esc(24), rc.right - esc(14), pie.bottom - esc(3)};
    SetTextColor(dc, t.tenue);
    DrawTextW(dc, L"↑ ↓ elegir    Intro o Tab insertar    Esc cerrar", -1, &rk, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    std::wstring cuenta = std::to_wstring(e->sel + 1) + L" de " + std::to_wstring(total);
    DrawTextW(dc, cuenta.c_str(), -1, &rk, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);

    HBRUSH marco = CreateSolidBrush(t.borde);
    FrameRect(dc, &rc, marco);
    DeleteObject(marco);

    BitBlt(destino, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, vf);
    SelectObject(dc, vb);
    DeleteObject(bmp);
    DeleteDC(dc);
}

void refrescar(HWND h) { InvalidateRect(h, nullptr, FALSE); }

int filaEn(const Estado& e, int y) {
    if (y < margen()) return -1;
    int k = (y - margen()) / altoFila();
    return k < filasVisibles(e) ? e.primero + k : -1;
}

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    Estado* e = estado(h);
    switch (m) {
        case WM_NCCREATE:
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams);
            break;
        case WM_NCDESTROY:
            delete e;
            SetWindowLongPtrW(h, GWLP_USERDATA, 0);
            break;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            pintar(h, dc);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_PRINTCLIENT:
            pintar(h, (HDC)w);
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            int i = e ? filaEn(*e, GET_Y_LPARAM(l)) : -1;
            if (i < 0) return 0;
            e->sel = i;
            refrescar(h);
            if (m == WM_LBUTTONDBLCLK) PostMessageW(e->avisar, e->mensaje, 0, 0);
            return 0;
        }
        case WM_MOUSEWHEEL:
            if (e) {
                int paso = GET_WHEEL_DELTA_WPARAM(w) > 0 ? -3 : 3;
                e->primero = std::max(0, std::min(e->primero + paso, (int)e->items.size() - filasVisibles(*e)));
                refrescar(h);
            }
            return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

// Esquinas redondeadas de Windows 11 (en versiones anteriores no existe y se ignora).
void redondearEsquinas(HWND h) {
    typedef HRESULT(WINAPI * Fn)(HWND, DWORD, LPCVOID, DWORD);
    static Fn fn = [] {
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        return dwm ? reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute"))) : nullptr;
    }();
    if (!fn) return;
    DWORD redondo = 2;                          // DWMWCP_ROUND
    fn(h, 33, &redondo, sizeof redondo);        // DWMWA_WINDOW_CORNER_PREFERENCE
    COLORREF borde = tema().borde;
    fn(h, 34, &borde, sizeof borde);            // DWMWA_BORDER_COLOR
}

}  // namespace

HWND crearListaSugerencias(HWND duena, HWND avisar, UINT mensajeAceptar) {
    static bool registrada = false;
    if (!registrada) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof wc;
        wc.style = CS_DBLCLKS | CS_DROPSHADOW;
        wc.lpfnWndProc = proc;
        wc.hInstance = instancia();
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClase;
        registrada = RegisterClassExW(&wc) != 0;
    }
    Estado* e = new Estado;
    e->avisar = avisar;
    e->mensaje = mensajeAceptar;
    HWND h = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, kClase, L"", WS_POPUP, 0, 0, 10, 10, duena,
                             nullptr, instancia(), e);
    if (h) redondearEsquinas(h);
    return h;
}

void ponerSugerencias(HWND h, std::vector<Sugerencia> items, int marcados) {
    Estado* e = estado(h);
    if (!e) return;
    e->items = std::move(items);
    e->sel = e->primero = 0;
    e->marcados = marcados;
    refrescar(h);
}

void colocarSugerencias(HWND h, POINT cursor, int altoLinea) {
    Estado* e = estado(h);
    if (!e) return;
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    GetMonitorInfoW(MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST), &mi);
    int ancho = std::min(esc(600), (int)(mi.rcWork.right - mi.rcWork.left) - 20);
    int alto = altoTotal(*e);
    int x = std::max((int)mi.rcWork.left + 4, std::min((int)cursor.x, (int)mi.rcWork.right - ancho - 4));
    int y = cursor.y + altoLinea;
    if (y + alto > mi.rcWork.bottom) y = cursor.y - alto - 4;
    SetWindowPos(h, HWND_TOPMOST, x, y, ancho, alto, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

int cuentaSugerencias(HWND h) {
    Estado* e = estado(h);
    return e ? (int)e->items.size() : 0;
}

int seleccionSugerencia(HWND h) {
    Estado* e = estado(h);
    return e && !e->items.empty() ? e->sel : -1;
}

void moverSugerencia(HWND h, int delta) {
    Estado* e = estado(h);
    if (!e || e->items.empty()) return;
    e->sel = std::max(0, std::min(e->sel + delta, (int)e->items.size() - 1));
    verSeleccion(*e);
    refrescar(h);
}

}  // namespace ui
