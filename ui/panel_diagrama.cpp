#include "panel_diagrama.h"

#include <windowsx.h>

#include <cmath>
#include <memory>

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
                dibujarCompuesto(g, comp_, tema().oscuro ? paletaOscura() : paletaClara(), linea_);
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
            ultimo_ = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
            return 0;
        case WM_MOUSEMOVE:
            if (arrastrando_) {
                POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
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
                arrastrando_ = false;
                if (m != WM_CAPTURECHANGED) ReleaseCapture();
            }
            return 0;
        case WM_LBUTTONDBLCLK: ajustar(); return 0;
        case WM_SETCURSOR:
            if (LOWORD(l) == HTCLIENT) {
                SetCursor(LoadCursor(nullptr, arrastrando_ ? IDC_SIZEALL : IDC_HAND));
                return TRUE;
            }
            break;
        case WM_KEYDOWN:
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

}  // namespace ui
