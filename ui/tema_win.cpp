#include "tema_win.h"

#include <commctrl.h>

#include <map>

namespace ui {

std::function<void(HWND)> g_alMostrarModal;
bool g_temaSeguirWindows = true;

namespace {

// ---------------------------------------------------------------- carga dinamica de dwmapi / uxtheme

using FnSetWindowTheme = HRESULT(WINAPI*)(HWND, LPCWSTR, LPCWSTR);
using FnDwmSet = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
using FnPreferred = int(WINAPI*)(int);
using FnAllowWindow = BOOL(WINAPI*)(HWND, BOOL);
using FnVoid = void(WINAPI*)();
using FnRtlVersion = LONG(WINAPI*)(OSVERSIONINFOW*);

struct Api {
    FnSetWindowTheme setTheme = nullptr;
    FnDwmSet dwmSet = nullptr;
    FnPreferred preferred = nullptr;
    FnAllowWindow allowWindow = nullptr;
    FnVoid flushMenus = nullptr, refreshPolicy = nullptr;
    DWORD build = 0;
};

template <class F>
F procDe(HMODULE m, const char* nombre) {
    return reinterpret_cast<F>(reinterpret_cast<void*>(GetProcAddress(m, nombre)));   // via void*: sin aviso de tipos de funcion
}

Api cargarApi() {
    Api a;
    if (HMODULE nt = GetModuleHandleW(L"ntdll.dll")) {
        if (auto rtl = procDe<FnRtlVersion>(nt, "RtlGetVersion")) {
            OSVERSIONINFOW vi = {};
            vi.dwOSVersionInfoSize = sizeof vi;
            if (rtl(&vi) == 0) a.build = vi.dwBuildNumber;
        }
    }
    if (HMODULE ux = LoadLibraryW(L"uxtheme.dll")) {
        a.setTheme = procDe<FnSetWindowTheme>(ux, "SetWindowTheme");
        // Ordinales sin documentar (estables de Windows 10 1903 a Windows 11); solo se usan si la compilacion es conocida.
        if (a.build >= 18362) {
            a.allowWindow = procDe<FnAllowWindow>(ux, MAKEINTRESOURCEA(133));
            a.preferred = procDe<FnPreferred>(ux, MAKEINTRESOURCEA(135));
            a.flushMenus = procDe<FnVoid>(ux, MAKEINTRESOURCEA(136));
            a.refreshPolicy = procDe<FnVoid>(ux, MAKEINTRESOURCEA(104));
        }
    }
    if (HMODULE dwm = LoadLibraryW(L"dwmapi.dll")) a.dwmSet = procDe<FnDwmSet>(dwm, "DwmSetWindowAttribute");
    return a;
}

const Api& api() {
    static Api a = cargarApi();
    return a;
}

std::vector<HWND> g_registradas;

}  // namespace

HBRUSH temaPincel(COLORREF c) {
    static std::map<COLORREF, HBRUSH> cache;
    auto it = cache.find(c);
    if (it != cache.end()) return it->second;
    HBRUSH b = CreateSolidBrush(c);
    cache[c] = b;
    return b;
}

bool windowsPrefiereOscuro() {
    DWORD v = 1, n = sizeof v;
    LSTATUS r = RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                             L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &v, &n);
    return r == ERROR_SUCCESS && v == 0;
}

// ---------------------------------------------------------------- ventana superior y estilo visual

static void modoAplicacion() {
    const Api& a = api();
    if (!a.preferred) return;
    a.preferred(tema().oscuro ? 2 /*ForceDark*/ : 0 /*Default*/);
    if (a.refreshPolicy) a.refreshPolicy();
    if (a.flushMenus) a.flushMenus();
}

void temaVentanaSuperior(HWND h) {
    const Api& a = api();
    const Tema& t = tema();
    modoAplicacion();
    BOOL oscuro = t.oscuro ? TRUE : FALSE;
    if (a.allowWindow) a.allowWindow(h, oscuro);
    if (a.dwmSet && a.build >= 17763) {
        a.dwmSet(h, a.build >= 18985 ? 20 : 19, &oscuro, sizeof oscuro);   // DWMWA_USE_IMMERSIVE_DARK_MODE
        if (a.build >= 22000) {                                            // Windows 11: colores propios del titulo
            COLORREF por = t.oscuro ? t.superficie : 0xFFFFFFFF;           // DWMWA_COLOR_DEFAULT
            COLORREF txt = t.oscuro ? t.texto : 0xFFFFFFFF;
            COLORREF bor = t.oscuro ? t.borde : 0xFFFFFFFF;
            a.dwmSet(h, 35, &por, sizeof por);   // DWMWA_CAPTION_COLOR
            a.dwmSet(h, 36, &txt, sizeof txt);   // DWMWA_TEXT_COLOR
            a.dwmSet(h, 34, &bor, sizeof bor);   // DWMWA_BORDER_COLOR
        }
    }
    if (IsWindowVisible(h)) RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
}

void temaVisual(HWND h) {
    const Api& a = api();
    if (a.allowWindow) a.allowWindow(h, tema().oscuro ? TRUE : FALSE);
    if (a.setTheme) a.setTheme(h, tema().oscuro ? L"DarkMode_Explorer" : nullptr, nullptr);
}

void temaTooltip(HWND tt) {
    if (!tt) return;
    const Api& a = api();
    const Tema& t = tema();
    if (a.setTheme) a.setTheme(tt, t.oscuro ? L"" : nullptr, t.oscuro ? L"" : nullptr);   // sin estilo visual: aceptan colores
    SendMessageW(tt, TTM_SETTIPBKCOLOR, t.oscuro ? mezclarColor(t.superficie, RGB(255, 255, 255), 6) : GetSysColor(COLOR_INFOBK), 0);
    SendMessageW(tt, TTM_SETTIPTEXTCOLOR, t.oscuro ? t.texto : GetSysColor(COLOR_INFOTEXT), 0);
}

// ---------------------------------------------------------------- borde no cliente

void temaBordeNC(HWND h, COLORREF externo, COLORREF interno) {
    int e = GetSystemMetricsForDpi(SM_CXEDGE, GetDpiForWindow(h));
    if (e < 1) e = 2;
    HDC dc = GetWindowDC(h);
    if (!dc) return;
    RECT w;
    GetWindowRect(h, &w);
    OffsetRect(&w, -w.left, -w.top);
    for (int i = 0; i < e; ++i) {
        HBRUSH b = temaPincel(i == 0 ? externo : interno);
        RECT arriba = {w.left + i, w.top + i, w.right - i, w.top + i + 1};
        RECT abajo = {w.left + i, w.bottom - i - 1, w.right - i, w.bottom - i};
        RECT izq = {w.left + i, w.top + i, w.left + i + 1, w.bottom - i};
        RECT der = {w.right - i - 1, w.top + i, w.right - i, w.bottom - i};
        FillRect(dc, &arriba, b);
        FillRect(dc, &abajo, b);
        FillRect(dc, &izq, b);
        FillRect(dc, &der, b);
    }
    ReleaseDC(h, dc);
}

namespace {

// Subclase generica: repinta el borde 3D (CLIENTEDGE) de edits, listas y richedit con los colores del tema.
LRESULT CALLBACK subBorde(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, subBorde, id);
    if (!tema().oscuro || !(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_CLIENTEDGE)) return DefSubclassProc(h, m, w, l);
    const Tema& t = tema();
    switch (m) {
        case WM_NCPAINT: {
            LRESULT r = DefSubclassProc(h, m, w, l);
            wchar_t clase[32] = {};
            GetClassNameW(h, clase, 32);
            bool campo = _wcsicmp(clase, L"Edit") == 0;
            bool foco = GetFocus() == h;
            temaBordeNC(h, foco && campo ? t.acento : t.borde, campo ? t.campo : t.fondo);
            return r;
        }
        case WM_SETFOCUS:
        case WM_KILLFOCUS: {
            LRESULT r = DefSubclassProc(h, m, w, l);
            RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
            return r;
        }
    }
    return DefSubclassProc(h, m, w, l);
}

constexpr UINT_PTR kIdBorde = 0xA101, kIdBoton = 0xA102, kIdCabecera = 0xA103, kIdEstado = 0xA104;

void instalarBorde(HWND h) {
    DWORD_PTR ref;
    if (!GetWindowSubclass(h, subBorde, kIdBorde, &ref)) SetWindowSubclass(h, subBorde, kIdBorde, 0);
}

// ---------------------------------------------------------------- botones y casillas

struct DatosBoton {
    bool sobre = false;
};

void rectRedondo(Gdiplus::GraphicsPath& p, float x, float y, float w, float h, float r) {
    float d = r * 2;
    p.AddArc(x, y, d, d, 180, 90);
    p.AddArc(x + w - d, y, d, d, 270, 90);
    p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    p.AddArc(x, y + h - d, d, d, 90, 90);
    p.CloseFigure();
}

inline Gdiplus::Color gc(COLORREF c, BYTE a = 255) { return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c)); }

void pintarBoton(HWND h, HDC dc, const DatosBoton* d) {
    const Tema& t = tema();
    RECT rc;
    GetClientRect(h, &rc);
    if (rc.right <= 0 || rc.bottom <= 0) return;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    HGDIOBJ vb = SelectObject(mem, bmp);
    FillRect(mem, &rc, temaPincel(t.superficie));

    LONG estilo = GetWindowLongW(h, GWL_STYLE);
    int tipo = estilo & BS_TYPEMASK;
    LRESULT st = SendMessageW(h, BM_GETSTATE, 0, 0);
    bool pulsado = (st & BST_PUSHED) != 0, marcado = (st & BST_CHECKED) != 0, indet = (st & BST_INDETERMINATE) != 0;
    bool deshab = !IsWindowEnabled(h), foco = GetFocus() == h, sobre = d && d->sobre && !deshab;
    DWORD ui = (DWORD)SendMessageW(h, WM_QUERYUISTATE, 0, 0);
    bool mostrarFoco = foco && !(ui & UISF_HIDEFOCUS);
    wchar_t texto[256] = {};
    GetWindowTextW(h, texto, 255);
    HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    if (!f) f = fuenteUI();
    UINT fl = DT_SINGLELINE | DT_VCENTER | ((ui & UISF_HIDEACCEL) ? DT_HIDEPREFIX : 0);
    const COLORREF blanco = RGB(255, 255, 255);

    bool casilla = tipo == BS_CHECKBOX || tipo == BS_AUTOCHECKBOX || tipo == BS_3STATE || tipo == BS_AUTO3STATE;
    bool radio = tipo == BS_RADIOBUTTON || tipo == BS_AUTORADIOBUTTON;
    HGDIOBJ vf = SelectObject(mem, f);
    SetBkMode(mem, TRANSPARENT);
    if (casilla || radio) {
        int caja = esc(15), y = (rc.bottom - caja) / 2;
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            float lw = (float)std::max(1, esc(1));
            COLORREF borde = deshab ? t.borde : marcado ? t.acento : (sobre ? t.acento : mezclarColor(t.borde, blanco, 35));
            COLORREF relleno = deshab ? mezclarColor(t.superficie, t.campo, 50) : marcado ? t.acento : t.campo;
            Gdiplus::SolidBrush br(gc(relleno));
            Gdiplus::Pen lp(gc(borde), lw);
            if (radio) {
                g.FillEllipse(&br, 1.f, (float)y, (float)caja - 1, (float)caja - 1);
                g.DrawEllipse(&lp, 1.f, (float)y, (float)caja - 1, (float)caja - 1);
                if (marcado) {
                    Gdiplus::SolidBrush punto(gc(deshab ? t.deshab : t.sobreAcento));
                    float c = caja * 0.3f;
                    g.FillEllipse(&punto, 1.f + (caja - 1 - c) / 2, (float)y + (caja - 1 - c) / 2, c, c);
                }
            } else {
                Gdiplus::GraphicsPath p;
                rectRedondo(p, 1.f, (float)y, (float)caja - 1, (float)caja - 1, (float)esc(3));
                g.FillPath(&br, &p);
                g.DrawPath(&lp, &p);
                if (marcado || indet) {
                    Gdiplus::Pen marca(gc(deshab ? t.deshab : t.sobreAcento), std::max(1.6f, (float)esc(2) * 0.9f));
                    marca.SetLineJoin(Gdiplus::LineJoinRound);
                    marca.SetStartCap(Gdiplus::LineCapRound);
                    marca.SetEndCap(Gdiplus::LineCapRound);
                    float k = caja / 15.0f;
                    if (indet && !marcado) {
                        g.DrawLine(&marca, 4 * k, (float)y + 7.5f * k, 11 * k, (float)y + 7.5f * k);
                    } else {
                        Gdiplus::PointF pts[3] = {{3.6f * k, (float)y + 7.8f * k}, {6.3f * k, (float)y + 10.6f * k}, {11.4f * k, (float)y + 4.6f * k}};
                        g.DrawLines(&marca, pts, 3);
                    }
                }
            }
        }
        RECT rt = {caja + esc(8), 0, rc.right, rc.bottom};
        SetTextColor(mem, deshab ? t.deshab : t.texto);
        DrawTextW(mem, texto, -1, &rt, fl | DT_LEFT | DT_END_ELLIPSIS);
        if (mostrarFoco) {   // contorno del texto
            RECT medida = rt;
            DrawTextW(mem, texto, -1, &medida, fl | DT_LEFT | DT_CALCRECT);
            RECT fr = {rt.left - esc(3), (rc.bottom - (medida.bottom - medida.top)) / 2 - esc(2), std::min((int)rc.right, (int)medida.right + esc(3)),
                       (rc.bottom + (medida.bottom - medida.top)) / 2 + esc(2)};
            HBRUSH bf = temaPincel(t.acento);
            FrameRect(mem, &fr, bf);
        }
    } else {
        bool predet = tipo == BS_DEFPUSHBUTTON;
        {
            Gdiplus::Graphics g(mem);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            COLORREF relleno = deshab ? mezclarColor(t.superficie, blanco, 4)
                                      : pulsado ? t.pulsado : sobre ? mezclarColor(t.superficie, blanco, 20) : mezclarColor(t.superficie, blanco, 11);
            COLORREF borde = deshab ? t.borde : (predet || mostrarFoco) ? t.acento : sobre ? mezclarColor(t.borde, blanco, 30) : mezclarColor(t.borde, blanco, 14);
            float lw = (float)std::max(1, esc(1));
            Gdiplus::GraphicsPath p;
            rectRedondo(p, lw / 2, lw / 2, (float)rc.right - lw - 1, (float)rc.bottom - lw - 1, (float)esc(4));
            Gdiplus::SolidBrush br(gc(relleno));
            Gdiplus::Pen lp(gc(borde), (predet || mostrarFoco) ? lw * 1.4f : lw);
            g.FillPath(&br, &p);
            g.DrawPath(&lp, &p);
        }
        RECT rt = rc;
        InflateRect(&rt, -esc(6), 0);
        SetTextColor(mem, deshab ? t.deshab : pulsado ? t.sobreAcento : t.texto);
        DrawTextW(mem, texto, -1, &rt, fl | DT_CENTER | DT_END_ELLIPSIS);
    }
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
}

LRESULT CALLBACK subBoton(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref) {
    DatosBoton* d = reinterpret_cast<DatosBoton*>(ref);
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, subBoton, id);
        delete d;
        return DefSubclassProc(h, m, w, l);
    }
    if (!tema().oscuro) {
        if (d) d->sobre = false;
        return DefSubclassProc(h, m, w, l);
    }
    // grupos (BS_GROUPBOX) y botones dibujados por el dueno: los sigue pintando el sistema
    int tipo = GetWindowLongW(h, GWL_STYLE) & BS_TYPEMASK;
    if (tipo == BS_GROUPBOX || tipo == BS_OWNERDRAW) return DefSubclassProc(h, m, w, l);
    switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            pintarBoton(h, dc, d);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_PRINTCLIENT: pintarBoton(h, (HDC)w, d); return 0;
        case WM_MOUSEMOVE:
            if (d && !d->sobre) {
                d->sobre = true;
                TRACKMOUSEEVENT te = {sizeof te, TME_LEAVE, h, 0};
                TrackMouseEvent(&te);
                InvalidateRect(h, nullptr, FALSE);
            }
            break;
        case WM_MOUSELEAVE:
            if (d) d->sobre = false;
            InvalidateRect(h, nullptr, FALSE);
            break;
        case WM_SETFOCUS:
        case WM_KILLFOCUS:
        case WM_ENABLE:
        case WM_UPDATEUISTATE:
        case WM_SETTEXT:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case BM_SETCHECK:
        case BM_SETSTATE:
        case BM_CLICK: {
            LRESULT r = DefSubclassProc(h, m, w, l);
            InvalidateRect(h, nullptr, FALSE);
            return r;
        }
    }
    return DefSubclassProc(h, m, w, l);
}

void instalarBoton(HWND h) {
    DWORD_PTR ref;
    if (!GetWindowSubclass(h, subBoton, kIdBoton, &ref)) SetWindowSubclass(h, subBoton, kIdBoton, (DWORD_PTR) new DatosBoton());
    InvalidateRect(h, nullptr, TRUE);
}

// ---------------------------------------------------------------- cabecera de ListView

void pintarCabecera(HWND h, HDC dc) {
    const Tema& t = tema();
    RECT rc;
    GetClientRect(h, &rc);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1, (int)rc.right), std::max(1, (int)rc.bottom));
    HGDIOBJ vb = SelectObject(mem, bmp);
    FillRect(mem, &rc, temaPincel(t.superficie));
    HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    HGDIOBJ vf = SelectObject(mem, f ? f : fuenteUI());
    SetBkMode(mem, TRANSPARENT);
    int n = Header_GetItemCount(h);
    for (int i = 0; i < n; ++i) {
        RECT ri;
        if (!Header_GetItemRect(h, i, &ri)) continue;
        wchar_t buf[128] = {};
        HDITEMW it = {};
        it.mask = HDI_TEXT | HDI_FORMAT;
        it.pszText = buf;
        it.cchTextMax = 127;
        Header_GetItem(h, i, &it);
        RECT rt = ri;
        rt.left += esc(8);
        rt.right -= esc(6);
        SetTextColor(mem, t.texto);
        UINT al = (it.fmt & HDF_RIGHT) ? DT_RIGHT : (it.fmt & HDF_CENTER) ? DT_CENTER : DT_LEFT;
        DrawTextW(mem, buf, -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | al);
        RECT sep = {ri.right - 1, ri.top + esc(4), ri.right, ri.bottom - esc(5)};
        FillRect(mem, &sep, temaPincel(t.borde));
    }
    RECT base = {0, rc.bottom - 1, rc.right, rc.bottom};
    FillRect(mem, &base, temaPincel(t.borde));
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
}

LRESULT CALLBACK subCabecera(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, subCabecera, id);
    if (!tema().oscuro) return DefSubclassProc(h, m, w, l);
    switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            pintarCabecera(h, dc);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_PRINTCLIENT: pintarCabecera(h, (HDC)w); return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

// ---------------------------------------------------------------- barra de estado

void pintarEstado(HWND h, HDC dc) {
    const Tema& t = tema();
    RECT rc;
    GetClientRect(h, &rc);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1, (int)rc.right), std::max(1, (int)rc.bottom));
    HGDIOBJ vb = SelectObject(mem, bmp);
    FillRect(mem, &rc, temaPincel(t.superficie));
    RECT arriba = {0, 0, rc.right, 1};
    FillRect(mem, &arriba, temaPincel(t.borde));
    HFONT f = (HFONT)SendMessageW(h, WM_GETFONT, 0, 0);
    HGDIOBJ vf = SelectObject(mem, f ? f : fuenteUI());
    SetBkMode(mem, TRANSPARENT);
    int n = (int)SendMessageW(h, SB_GETPARTS, 0, 0);
    for (int i = 0; i < n; ++i) {
        RECT ri = {};
        if (!SendMessageW(h, SB_GETRECT, (WPARAM)i, (LPARAM)&ri)) continue;
        int len = (int)LOWORD(SendMessageW(h, SB_GETTEXTLENGTHW, (WPARAM)i, 0));
        std::wstring s((size_t)len + 1, L'\0');
        SendMessageW(h, SB_GETTEXTW, (WPARAM)i, (LPARAM)&s[0]);
        s.resize((size_t)len);
        RECT rt = ri;
        rt.left += esc(10);
        rt.right -= esc(6);
        rt.top += 1;
        SetTextColor(mem, i == 0 ? t.texto : t.tenue);
        DrawTextW(mem, s.c_str(), -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        if (i > 0) {   // separador vertical entre partes
            RECT sep = {ri.left, ri.top + esc(5), ri.left + 1, ri.bottom - esc(4)};
            FillRect(mem, &sep, temaPincel(t.borde));
        }
    }
    if ((GetWindowLongW(h, GWL_STYLE) & SBARS_SIZEGRIP) && !IsZoomed(GetParent(h))) {   // agarrador: puntos en diagonal
        int p = std::max(2, esc(2)), paso = esc(4);
        for (int fila = 0; fila < 3; ++fila)
            for (int col = 0; col <= fila; ++col) {
                int x = rc.right - esc(4) - p - col * paso, y = rc.bottom - esc(4) - p - (2 - fila) * paso;
                RECT pt = {x, y, x + p, y + p};
                FillRect(mem, &pt, temaPincel(mezclarColor(t.borde, t.tenue, 55)));
            }
    }
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
}

LRESULT CALLBACK subEstado(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) RemoveWindowSubclass(h, subEstado, id);
    if (!tema().oscuro) return DefSubclassProc(h, m, w, l);
    switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC dc = BeginPaint(h, &ps);
            pintarEstado(h, dc);
            EndPaint(h, &ps);
            return 0;
        }
        case WM_PRINTCLIENT: pintarEstado(h, (HDC)w); return 0;
    }
    return DefSubclassProc(h, m, w, l);
}

BOOL CALLBACK enumHijos(HWND h, LPARAM) {
    wchar_t clase[64] = {};
    GetClassNameW(h, clase, 64);
    if (_wcsicmp(clase, L"Button") == 0) {
        instalarBoton(h);
    } else if (_wcsicmp(clase, L"Edit") == 0) {
        instalarBorde(h);
        RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
    } else if (_wcsicmp(clase, WC_LISTVIEWW) == 0) {
        temaLista(h, false);
    } else if (_wcsnicmp(clase, L"RichEdit", 8) == 0) {
        temaVisual(h);
        instalarBorde(h);
        RedrawWindow(h, nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE);
    }
    return TRUE;
}

}  // namespace

void temaLista(HWND lv, bool propio) {
    const Tema& t = tema();
    temaVisual(lv);
    if (t.oscuro) {
        ListView_SetExtendedListViewStyleEx(lv, LVS_EX_GRIDLINES, 0);
        ListView_SetBkColor(lv, t.fondo);
        ListView_SetTextBkColor(lv, t.fondo);
        ListView_SetTextColor(lv, t.texto);
    } else {
        ListView_SetExtendedListViewStyleEx(lv, LVS_EX_GRIDLINES, LVS_EX_GRIDLINES);
        ListView_SetBkColor(lv, propio ? t.fondo : GetSysColor(COLOR_WINDOW));
        ListView_SetTextBkColor(lv, propio ? t.fondo : GetSysColor(COLOR_WINDOW));
        ListView_SetTextColor(lv, propio ? t.texto : GetSysColor(COLOR_WINDOWTEXT));
    }
    if (HWND cab = ListView_GetHeader(lv)) {
        DWORD_PTR ref;
        if (!GetWindowSubclass(cab, subCabecera, kIdCabecera, &ref)) SetWindowSubclass(cab, subCabecera, kIdCabecera, 0);
        if (GetWindowLongW(lv, GWL_EXSTYLE) & WS_EX_CLIENTEDGE) instalarBorde(lv);
        InvalidateRect(cab, nullptr, TRUE);
    }
    InvalidateRect(lv, nullptr, TRUE);
}

void temaBarraEstado(HWND estado) {
    DWORD_PTR ref;
    if (!GetWindowSubclass(estado, subEstado, kIdEstado, &ref)) SetWindowSubclass(estado, subEstado, kIdEstado, 0);
    InvalidateRect(estado, nullptr, TRUE);
}

void temaHijos(HWND raiz) { EnumChildWindows(raiz, enumHijos, 0); }

bool temaCtlColor(UINT m, WPARAM w, LPARAM, LRESULT& res) {
    const Tema& t = tema();
    if (!t.oscuro) return false;
    HDC dc = (HDC)w;
    switch (m) {
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORBTN:
            SetTextColor(dc, t.texto);
            SetBkColor(dc, t.superficie);
            res = (LRESULT)temaPincel(t.superficie);
            return true;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            SetTextColor(dc, t.texto);
            SetBkColor(dc, t.campo);
            res = (LRESULT)temaPincel(t.campo);
            return true;
    }
    return false;
}

bool temaFondoDialogo(HWND h, HDC dc) {
    if (!tema().oscuro) return false;
    RECT r;
    GetClientRect(h, &r);
    FillRect(dc, &r, temaPincel(tema().superficie));
    return true;
}

void temaRegistrar(HWND h) {
    g_registradas.push_back(h);
    temaVentanaSuperior(h);
    temaHijos(h);
}

void temaReaplicarTodas() {
    std::vector<HWND> vivas;
    for (HWND h : g_registradas)
        if (IsWindow(h)) vivas.push_back(h);
    g_registradas = vivas;
    for (HWND h : vivas) {
        temaVentanaSuperior(h);
        temaHijos(h);
        SendMessageW(h, WM_APP_TEMA, 0, 0);
        RedrawWindow(h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }
}

}  // namespace ui
