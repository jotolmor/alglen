#include "panel_diagrama.h"

#include <windowsx.h>

#include <cmath>
#include <cstdlib>
#include <memory>

#include "../motor/edicion.h"
#include "tema_win.h"

namespace ui {

using namespace Gdiplus;

static const wchar_t* kClase = L"AlglenDiagrama";

void PanelDiagrama::registrarClase() {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = &PanelDiagrama::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClase;
    RegisterClassExW(&wc);
}

HWND PanelDiagrama::crear(HWND padre, int id) {
    hwnd_ = CreateWindowExW(WS_EX_CLIENTEDGE, kClase, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 100, 100,
                            padre, (HMENU)(INT_PTR)id, instancia(), this);
    return hwnd_;
}

LRESULT CALLBACK PanelDiagrama::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    PanelDiagrama* p;
    if (m == WM_NCCREATE) {
        p = static_cast<PanelDiagrama*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        p->hwnd_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)p);
    } else {
        p = reinterpret_cast<PanelDiagrama*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return p ? p->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

void PanelDiagrama::poner(const alglen::Diagrama& principal, const std::vector<alglen::Diagrama>& subs) {
    comp_ = componer(principal, subs);
    if (comp_.items.size() == 1 && comp_.items[0].figuras.empty()) comp_ = Compuesto();
    if (sel_ > 0 && !hayFiguraDeLinea(sel_)) sel_ = 0;   // la linea seleccionada ya no existe
    if (autoAjuste_) ajustar();
    else {
        limitar();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void PanelDiagrama::avisarZoom() {
    HWND p = GetParent(hwnd_);
    if (p) PostMessageW(p, WM_APP_ZOOM, 0, 0);
}

void PanelDiagrama::ajustar() {
    autoAjuste_ = true;
    RECT r;
    GetClientRect(hwnd_, &r);
    int w = r.right, h = r.bottom;
    if (comp_.vacio() || w < 10 || h < 10) {
        zoom_ = 1.0;
        offX_ = offY_ = 0;
    } else {
        // Ajusta todo el diagrama (sin ampliar de 1x); si queda ilegible (< 0,7x) se prioriza el ancho y se desplaza.
        double zx = (w - 4.0) / comp_.ancho;
        double zy = (h - 4.0) / comp_.alto;
        zoom_ = std::min(std::min(zx, zy), 1.0);
        if (zoom_ < 0.7) zoom_ = std::min(zx, 0.7);
        zoom_ = std::max(zoom_, 0.1);
        offX_ = (w - comp_.ancho * zoom_) / 2;
        offY_ = comp_.alto * zoom_ < h ? (h - comp_.alto * zoom_) / 2 : 0;
    }
    avisarZoom();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void PanelDiagrama::limitar() {
    if (comp_.vacio()) return;
    RECT r;
    GetClientRect(hwnd_, &r);
    double cw = comp_.ancho * zoom_, ch = comp_.alto * zoom_;
    double margen = 40;
    if (cw + 2 * margen <= r.right) offX_ = (r.right - cw) / 2;
    else offX_ = std::min(margen, std::max(offX_, r.right - cw - margen));
    if (ch + 2 * margen <= r.bottom) offY_ = std::max(0.0, std::min(offY_, r.bottom - ch));
    else offY_ = std::min(margen, std::max(offY_, r.bottom - ch - margen));
}

void PanelDiagrama::zoomEn(double nuevo, int cx, int cy) {
    nuevo = std::max(0.1, std::min(nuevo, 4.0));
    if (std::fabs(nuevo - zoom_) < 1e-9) return;
    autoAjuste_ = false;
    double px = (cx - offX_) / zoom_, py = (cy - offY_) / zoom_;
    zoom_ = nuevo;
    offX_ = cx - px * zoom_;
    offY_ = cy - py * zoom_;
    limitar();
    avisarZoom();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void PanelDiagrama::acercar() {
    RECT r;
    GetClientRect(hwnd_, &r);
    zoomEn(zoom_ * 1.2, r.right / 2, r.bottom / 2);
}

void PanelDiagrama::alejar() {
    RECT r;
    GetClientRect(hwnd_, &r);
    zoomEn(zoom_ / 1.2, r.right / 2, r.bottom / 2);
}

void PanelDiagrama::resaltarLinea(int linea) {
    linea_ = linea;
    double x, y, w, h;
    if (linea > 0 && centroDeLinea(comp_, linea, x, y, w, h)) {
        RECT r;
        GetClientRect(hwnd_, &r);
        double sx = offX_ + x * zoom_, sy = offY_ + y * zoom_;
        double mh = h * zoom_ / 2 + 20;
        if (sy - mh < 0 || sy + mh > r.bottom) {
            offY_ += r.bottom / 2.0 - sy;
            limitar();
        }
        if (sx < 20 || sx > r.right - 20) {
            offX_ += r.right / 2.0 - sx;
            limitar();
        }
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void PanelDiagrama::aplicarTema() { InvalidateRect(hwnd_, nullptr, FALSE); }

bool PanelDiagrama::exportarPNG(const std::wstring& ruta) const { return guardarPNG(comp_, ruta, 2.0); }

void PanelDiagrama::pintar() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd_, &ps);
    RECT r;
    GetClientRect(hwnd_, &r);
    int w = r.right, h = r.bottom;
    if (w > 0 && h > 0) {
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, w, h);
        HGDIOBJ vieja = SelectObject(mem, bmp);
        {
            const Tema& t = tema();
            HBRUSH fondo = CreateSolidBrush(t.panelFondo);
            FillRect(mem, &r, fondo);
            DeleteObject(fondo);
            Graphics g(mem);
            if (comp_.vacio()) {
                g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
                FontFamily fam(L"Segoe UI");
                Font f(&fam, 14.0f, FontStyleItalic, UnitPixel);
                SolidBrush b(Color(255, GetRValue(t.gutterTexto), GetGValue(t.gutterTexto), GetBValue(t.gutterTexto)));
                StringFormat sf;
                sf.SetAlignment(StringAlignmentCenter);
                sf.SetLineAlignment(StringAlignmentCenter);
                const wchar_t* txt = L"El diagrama de flujo aparecerá aquí cuando escribas un algoritmo.";
                g.DrawString(txt, -1, &f, RectF(0, 0, (REAL)w, (REAL)h), &sf, &b);
            } else {
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.SetTextRenderingHint(TextRenderingHintAntiAlias);
                g.TranslateTransform((REAL)offX_, (REAL)offY_);
                g.ScaleTransform((REAL)zoom_, (REAL)zoom_);
                dibujarCompuesto(g, comp_, tema().oscuro ? paletaOscura() : paletaClara(), linea_, sel_, suave_);
            }
        }
        BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
        SelectObject(mem, vieja);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    EndPaint(hwnd_, &ps);
}

LRESULT PanelDiagrama::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_ERASEBKGND: return 1;
        case WM_NCPAINT:
            if (tema().oscuro) {   // borde del panel con los colores del tema (sin 3D claro)
                temaBordeNC(hwnd_, tema().ventana, tema().borde);
                return 0;
            }
            break;
        case WM_PAINT: pintar(); return 0;
        case WM_SIZE:
            if (autoAjuste_) ajustar();
            else limitar();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(w);
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            ScreenToClient(hwnd_, &p);
            if (GET_KEYSTATE_WPARAM(w) & MK_CONTROL) {
                zoomEn(zoom_ * std::pow(1.15, delta / 120.0), p.x, p.y);
            } else {
                autoAjuste_ = false;
                if (GET_KEYSTATE_WPARAM(w) & MK_SHIFT) offX_ += delta / 120.0 * 60;
                else offY_ += delta / 120.0 * 60;
                limitar();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN:
        case WM_MBUTTONDOWN:
            SetFocus(hwnd_);
            SetCapture(hwnd_);
            arrastrando_ = true;
            movido_ = false;
            botonIzq_ = (m == WM_LBUTTONDOWN);
            ultimo_ = inicio_ = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            return 0;
        case WM_RBUTTONDOWN:
            SetFocus(hwnd_);
            return 0;
        case WM_MOUSEMOVE:
            if (arrastrando_) {
                POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
                if (!movido_) {
                    if (std::abs(p.x - inicio_.x) <= 3 && std::abs(p.y - inicio_.y) <= 3) return 0;   // un clic, no un arrastre
                    movido_ = true;
                }
                offX_ += p.x - ultimo_.x;
                offY_ += p.y - ultimo_.y;
                ultimo_ = p;
                autoAjuste_ = false;
                limitar();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONUP:
        case WM_MBUTTONUP:
        case WM_CAPTURECHANGED:
            if (arrastrando_) {
                const bool clic = !movido_ && botonIzq_ && m == WM_LBUTTONUP;
                arrastrando_ = false;
                if (m != WM_CAPTURECHANGED) ReleaseCapture();
                if (clic && alClic) alClic(golpe(GET_X_LPARAM(l), GET_Y_LPARAM(l)));
            }
            return 0;
        case WM_LBUTTONDBLCLK: {
            GolpeDiagrama g = golpe(GET_X_LPARAM(l), GET_Y_LPARAM(l));
            if (g.tipo == GolpeDiagrama::Tipo::Figura && g.linea > 0 && alDobleClic) alDobleClic(g);
            else ajustar();
            return 0;
        }
        case WM_CONTEXTMENU: {
            POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            GolpeDiagrama g;
            if (p.x == -1 && p.y == -1) {   // menu desde el teclado: sobre la figura seleccionada
                int x, y;
                if (!puntoDeFigura(sel_, x, y)) return 0;
                p = {x, y};
                g = golpe(x, y);
                ClientToScreen(hwnd_, &p);
            } else {
                POINT c = p;
                ScreenToClient(hwnd_, &c);
                g = golpe(c.x, c.y);
            }
            if (alMenu) alMenu(g, p);
            return 0;
        }
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT) {
                POINT c;
                GetCursorPos(&c);
                ScreenToClient(hwnd_, &c);
                GolpeDiagrama g = golpe(c.x, c.y);
                const bool sobreFigura = g.tipo == GolpeDiagrama::Tipo::Figura && g.linea > 0;
                SetCursor(LoadCursor(nullptr, arrastrando_ && movido_ ? IDC_SIZEALL : sobreFigura ? IDC_HAND : IDC_ARROW));
                return TRUE;
            }
            break;
        case WM_KEYDOWN:
            if (alTecla && alTecla((UINT)w)) return 0;
            if (w == VK_ADD || w == VK_OEM_PLUS) acercar();
            else if (w == VK_SUBTRACT || w == VK_OEM_MINUS) alejar();
            else if (w == VK_UP || w == VK_DOWN || w == VK_PRIOR || w == VK_NEXT) {
                autoAjuste_ = false;
                offY_ += (w == VK_UP ? 40 : w == VK_DOWN ? -40 : w == VK_PRIOR ? 300 : -300);
                limitar();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return 0;
        case WM_GETDLGCODE: return DLGC_WANTARROWS;
        case WM_DESTROY:
            return 0;
    }
    return DefWindowProcW(hwnd_, m, w, l);
}

// ---------------------------------------------------------------- seleccion y hit-test (v0.4)

bool PanelDiagrama::hayFiguraDeLinea(int linea) const {
    if (linea <= 0) return false;
    for (const auto& d : comp_.items)
        for (const auto& f : d.figuras)
            if (f.linea == linea) return true;
    return false;
}

bool PanelDiagrama::seleccionarLinea(int linea) {
    int nueva = (linea > 0 && hayFiguraDeLinea(linea)) ? linea : 0;
    if (nueva != sel_) {
        sel_ = nueva;
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
    return nueva == linea;
}

void PanelDiagrama::ponerLineaSuave(int linea) {
    if (linea == suave_) return;
    suave_ = linea;
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void PanelDiagrama::desplazarA(double ox, double oy) {
    autoAjuste_ = false;
    offX_ = ox;
    offY_ = oy;
    limitar();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

GolpeDiagrama PanelDiagrama::golpe(int px, int py) const {
    GolpeDiagrama g;
    if (comp_.vacio() || zoom_ <= 0) return g;
    const double cx = (px - offX_) / zoom_, cy = (py - offY_) / zoom_;   // coordenadas del compuesto
    for (size_t i = 0; i < comp_.items.size(); ++i) {
        const double x = cx - comp_.ox[i], y = cy - comp_.oy[i];
        int f = alglen::figuraEn(comp_.items[i], x, y);
        if (f >= 0) {
            g.tipo = GolpeDiagrama::Tipo::Figura;
            g.diagrama = (int)i;
            g.indice = f;
            g.linea = comp_.items[i].figuras[(size_t)f].linea;
            return g;
        }
    }
    for (size_t i = 0; i < comp_.items.size(); ++i) {
        const double x = cx - comp_.ox[i], y = cy - comp_.oy[i];
        int a = alglen::flechaEn(comp_.items[i], x, y, 6.0 / zoom_);   // 6 px de pantalla
        if (a >= 0) {
            g.tipo = GolpeDiagrama::Tipo::Flecha;
            g.diagrama = (int)i;
            g.indice = a;
            return g;
        }
    }
    return g;
}

bool PanelDiagrama::puntoDeFigura(int linea, int& x, int& y) const {
    double cx, cy, w, h;
    if (!centroDeLinea(comp_, linea, cx, cy, w, h)) return false;
    x = (int)(offX_ + cx * zoom_);
    y = (int)(offY_ + cy * zoom_);
    return true;
}

}  // namespace ui
