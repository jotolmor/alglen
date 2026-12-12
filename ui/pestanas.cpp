#include "pestanas.h"

#include <windowsx.h>

#include "tema_win.h"

namespace ui {

static const wchar_t* kClasePestanas = L"AlglenPestanas";
static const int kIdTipNueva = 100000;   // identificador de la ayuda del boton "+"

static COLORREF mezclar(COLORREF a, COLORREF b, int pctB) {
    auto m = [&](int x, int y) { return (x * (100 - pctB) + y * pctB) / 100; };
    return RGB(m(GetRValue(a), GetRValue(b)), m(GetGValue(a), GetGValue(b)), m(GetBValue(a), GetBValue(b)));
}

void BarraPestanas::registrarClase() {
    static bool hecho = false;
    if (hecho) return;
    hecho = true;
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof wc;
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = &BarraPestanas::proc;
    wc.hInstance = instancia();
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClasePestanas;
    RegisterClassExW(&wc);
}

HWND BarraPestanas::crear(HWND padre, int idControl) {
    registrarClase();
    padre_ = padre;
    return CreateWindowExW(0, kClasePestanas, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 100, altoIdeal(), padre,
                           (HMENU)(INT_PTR)idControl, instancia(), this);
}

LRESULT CALLBACK BarraPestanas::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    BarraPestanas* b;
    if (m == WM_NCCREATE) {
        b = static_cast<BarraPestanas*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);
        b->h_ = h;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)b);
    } else {
        b = reinterpret_cast<BarraPestanas*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    }
    return b ? b->msg(m, w, l) : DefWindowProcW(h, m, w, l);
}

// ---------------------------------------------------------------- modelo

int BarraPestanas::anchoDe(const std::wstring& t) const {
    HDC dc = GetDC(h_);
    HGDIOBJ vieja = SelectObject(dc, fuenteUI());
    SIZE sz = {0, 0};
    GetTextExtentPoint32W(dc, t.c_str(), (int)t.size(), &sz);
    SelectObject(dc, vieja);
    ReleaseDC(h_, dc);
    int w = esc(12) + sz.cx + esc(8) + esc(16) + esc(6);
    return std::max(esc(90), std::min(esc(220), w));
}

void BarraPestanas::agregar(int id, const std::wstring& titulo, const std::wstring& tooltip, bool modificado) {
    Item it;
    it.id = id;
    it.titulo = titulo;
    it.tooltip = tooltip;
    it.modificado = modificado;
    it.ancho = anchoDe(titulo);
    items_.push_back(it);
    if (sel_ < 0) sel_ = 0;
    recalcular();
}

void BarraPestanas::quitar(int i) {
    if (i < 0 || i >= (int)items_.size()) return;
    items_.erase(items_.begin() + i);
    if (sel_ > i) --sel_;
    else if (sel_ == i) sel_ = items_.empty() ? -1 : std::min(i, (int)items_.size() - 1);
    sobre_ = -1;
    sobreZona_ = Nada;
    recalcular();
}

void BarraPestanas::limpiar() {
    items_.clear();
    sel_ = -1;
    sobre_ = -1;
    sobreZona_ = Nada;
    desp_ = 0;
    recalcular();
}

void BarraPestanas::seleccionar(int i) {
    if (i < 0 || i >= (int)items_.size()) return;
    sel_ = i;
    hacerVisible(i);
    InvalidateRect(h_, nullptr, FALSE);
}

void BarraPestanas::ponerTitulo(int i, const std::wstring& titulo, const std::wstring& tooltip, bool modificado) {
    if (i < 0 || i >= (int)items_.size()) return;
    Item& it = items_[i];
    bool cambio = it.titulo != titulo || it.tooltip != tooltip || it.modificado != modificado;
    if (!cambio) return;
    it.titulo = titulo;
    it.tooltip = tooltip;
    it.modificado = modificado;
    it.ancho = anchoDe(titulo);
    recalcular();
}

void BarraPestanas::mover(int desde, int hasta) {
    int n = (int)items_.size();
    if (desde < 0 || desde >= n || hasta < 0 || hasta >= n || desde == hasta) return;
    Item it = items_[desde];
    items_.erase(items_.begin() + desde);
    items_.insert(items_.begin() + hasta, it);
    if (sel_ == desde) sel_ = hasta;
    else if (desde < sel_ && hasta >= sel_) --sel_;
    else if (desde > sel_ && hasta <= sel_) ++sel_;
    recalcular();
}

int BarraPestanas::indiceDeId(int id) const {
    for (size_t i = 0; i < items_.size(); ++i)
        if (items_[i].id == id) return (int)i;
    return -1;
}

void BarraPestanas::aplicarTema() {
    if (tips_) temaTooltip(tips_);
    InvalidateRect(h_, nullptr, FALSE);
}

void BarraPestanas::aplicarFuente() {
    for (Item& it : items_) it.ancho = anchoDe(it.titulo);
    recalcular();
}

// ---------------------------------------------------------------- geometria

RECT BarraPestanas::rectNueva() const {
    RECT c;
    GetClientRect(h_, &c);
    int s = esc(24);
    int x = c.right - esc(4) - s;
    int y = (c.bottom - s) / 2 + esc(1);
    return {x, y, x + s, y + s};
}

RECT BarraPestanas::rectFlecha(bool izq) const {
    RECT n = rectNueva();
    int s = esc(22);
    int xd = n.left - esc(2) - s;
    int x = izq ? xd - s : xd;
    return {x, n.top, x + s, n.bottom};
}

RECT BarraPestanas::zonaPestanas() const {
    RECT c;
    GetClientRect(h_, &c);
    RECT n = rectNueva();
    int der = n.left - esc(4);
    if (desborda_) der = rectFlecha(true).left - esc(2);
    return {esc(4), esc(4), std::max((int)esc(4), der), c.bottom};
}

RECT BarraPestanas::rectPestana(int i) const {
    RECT z = zonaPestanas();
    int x = z.left - desp_;
    for (int k = 0; k < i && k < (int)items_.size(); ++k) x += items_[k].ancho;
    int w = i >= 0 && i < (int)items_.size() ? items_[i].ancho : 0;
    return {x, z.top, x + w, z.bottom};
}

RECT BarraPestanas::rectCerrar(int i) const {
    RECT r = rectPestana(i);
    int s = esc(16);
    int x = r.right - esc(6) - esc(1) - s;
    int y = r.top + (r.bottom - r.top - s) / 2 + esc(1);
    return {x, y, x + s, y + s};
}

void BarraPestanas::recalcular() {
    if (!h_) return;
    RECT c;
    GetClientRect(h_, &c);
    total_ = 0;
    for (const Item& it : items_) total_ += it.ancho;
    int sinFlechas = c.right - esc(4) - esc(24) - esc(4) - esc(4);
    desborda_ = total_ > sinFlechas;
    RECT z = zonaPestanas();
    int visible = z.right - z.left;
    int maxDesp = std::max(0, (int)(total_ - visible));
    desp_ = std::max(0, std::min(desp_, maxDesp));
    if (sel_ >= 0) hacerVisible(sel_);
    reconstruirTips();
    InvalidateRect(h_, nullptr, FALSE);
}

void BarraPestanas::hacerVisible(int i) {
    if (i < 0 || i >= (int)items_.size()) return;
    RECT z = zonaPestanas();
    RECT r = rectPestana(i);
    int antes = desp_;
    if (r.left < z.left) desp_ -= z.left - r.left;
    else if (r.right > z.right) desp_ += r.right - z.right;
    int maxDesp = std::max(0, (int)(total_ - (z.right - z.left)));
    desp_ = std::max(0, std::min(desp_, maxDesp));
    if (desp_ != antes) {
        reconstruirTips();
        InvalidateRect(h_, nullptr, FALSE);
    }
}

void BarraPestanas::desplazar(int delta) {
    RECT z = zonaPestanas();
    int maxDesp = std::max(0, (int)(total_ - (z.right - z.left)));
    int nuevo = std::max(0, std::min(desp_ + delta, maxDesp));
    if (nuevo == desp_) return;
    desp_ = nuevo;
    reconstruirTips();
    InvalidateRect(h_, nullptr, FALSE);
}

BarraPestanas::Zona BarraPestanas::golpe(int x, int y, int* indice) const {
    POINT p = {x, y};
    if (indice) *indice = -1;
    RECT n = rectNueva();
    if (PtInRect(&n, p)) return Nueva;
    if (desborda_) {
        RECT a = rectFlecha(true), b = rectFlecha(false);
        if (PtInRect(&a, p)) return FlechaIzq;
        if (PtInRect(&b, p)) return FlechaDer;
    }
    RECT z = zonaPestanas();
    if (!PtInRect(&z, p)) return Nada;
    for (int i = 0; i < (int)items_.size(); ++i) {
        RECT r = rectPestana(i);
        if (r.right <= z.left) continue;
        if (r.left >= z.right) break;
        if (PtInRect(&r, p)) {
            if (indice) *indice = i;
            RECT cr = rectCerrar(i);
            InflateRect(&cr, esc(2), esc(2));
            return PtInRect(&cr, p) ? Cerrar : Pestana;
        }
    }
    return Nada;
}

int BarraPestanas::pestanaEnX(int x) const {
    if (items_.empty()) return -1;
    for (int i = 0; i < (int)items_.size(); ++i) {
        RECT r = rectPestana(i);
        if (x < r.right) return i;
    }
    return (int)items_.size() - 1;
}

// ---------------------------------------------------------------- ayudas (tooltips)

void BarraPestanas::reconstruirTips() {
    if (!tips_) return;
    TOOLINFOW ti = {};
    ti.cbSize = sizeof ti;
    ti.hwnd = h_;
    for (int i = 0; i < nTips_; ++i) {
        ti.uId = (UINT_PTR)i;
        SendMessageW(tips_, TTM_DELTOOLW, 0, (LPARAM)&ti);
    }
    ti.uId = (UINT_PTR)kIdTipNueva;
    SendMessageW(tips_, TTM_DELTOOLW, 0, (LPARAM)&ti);
    nTips_ = 0;
    RECT z = zonaPestanas();
    for (int i = 0; i < (int)items_.size(); ++i) {
        RECT r = rectPestana(i);
        RECT v;
        if (!IntersectRect(&v, &r, &z)) continue;
        TOOLINFOW t = {};
        t.cbSize = sizeof t;
        t.uFlags = TTF_SUBCLASS;
        t.hwnd = h_;
        t.uId = (UINT_PTR)i;
        t.rect = v;
        t.lpszText = LPSTR_TEXTCALLBACKW;
        SendMessageW(tips_, TTM_ADDTOOLW, 0, (LPARAM)&t);
        nTips_ = i + 1;   // los identificadores son 0..i (los saltados no existen; DELTOOL los ignora)
    }
    TOOLINFOW t = {};
    t.cbSize = sizeof t;
    t.uFlags = TTF_SUBCLASS;
    t.hwnd = h_;
    t.uId = (UINT_PTR)kIdTipNueva;
    t.rect = rectNueva();
    t.lpszText = const_cast<wchar_t*>(L"Nueva pestaña (Ctrl+N)");
    SendMessageW(tips_, TTM_ADDTOOLW, 0, (LPARAM)&t);
}

// ---------------------------------------------------------------- pintado

void BarraPestanas::pintar() {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h_, &ps);
    RECT c;
    GetClientRect(h_, &c);
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP bmp = CreateCompatibleBitmap(dc, std::max(1, (int)c.right), std::max(1, (int)c.bottom));
    HGDIOBJ vb = SelectObject(mem, bmp);
    const Tema& t = tema();
    COLORREF fondoBarra = t.cabecera;
    COLORREF fondoActiva = t.fondo;
    COLORREF fondoInactiva = mezclar(fondoBarra, fondoActiva, t.oscuro ? 25 : 40);
    COLORREF fondoHover = mezclar(fondoBarra, fondoActiva, 70);
    COLORREF textoActivo = t.texto, textoInactivo = t.oscuro ? t.tenue : t.cabeceraTexto;
    HBRUSH bf = CreateSolidBrush(fondoBarra);
    FillRect(mem, &c, bf);
    DeleteObject(bf);
    SetBkMode(mem, TRANSPARENT);
    HGDIOBJ vf = SelectObject(mem, fuenteUI());

    // linea inferior (la pestana activa la tapa y se funde con el editor)
    HPEN lp = CreatePen(PS_SOLID, 1, t.oscuro ? t.borde : RGB(205, 208, 215));
    HGDIOBJ vl = SelectObject(mem, lp);
    MoveToEx(mem, 0, c.bottom - 1, nullptr);
    LineTo(mem, c.right, c.bottom - 1);
    SelectObject(mem, vl);
    DeleteObject(lp);

    RECT z = zonaPestanas();
    int guardada = SaveDC(mem);
    IntersectClipRect(mem, z.left, 0, z.right, c.bottom);
    for (int i = 0; i < (int)items_.size(); ++i) {
        RECT r = rectPestana(i);
        if (r.right <= z.left) continue;
        if (r.left >= z.right) break;
        bool activa = i == sel_;
        bool hover = i == sobre_ && sobreZona_ != Nada;
        RECT cuerpo = r;
        cuerpo.right -= esc(1);
        HBRUSH b = CreateSolidBrush(activa ? fondoActiva : hover ? fondoHover : fondoInactiva);
        FillRect(mem, &cuerpo, b);
        DeleteObject(b);
        if (activa) {
            RECT ac = {cuerpo.left, cuerpo.top, cuerpo.right, cuerpo.top + esc(2)};
            HBRUSH ba = CreateSolidBrush(t.oscuro ? t.acento : t.verbo);
            FillRect(mem, &ac, ba);
            DeleteObject(ba);
            RECT tapa = {cuerpo.left, c.bottom - 1, cuerpo.right, c.bottom};   // cubre la linea inferior
            HBRUSH bt = CreateSolidBrush(fondoActiva);
            FillRect(mem, &tapa, bt);
            DeleteObject(bt);
        }
        // texto
        const Item& it = items_[i];
        RECT cr = rectCerrar(i);
        RECT rt = {cuerpo.left + esc(12), cuerpo.top, cr.left - esc(4), cuerpo.bottom};
        SetTextColor(mem, activa ? textoActivo : textoInactivo);
        DrawTextW(mem, it.titulo.c_str(), -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
        // boton de cerrar
        bool sobreCerrar = i == sobre_ && sobreZona_ == Cerrar;
        if (sobreCerrar) {
            HBRUSH bh = CreateSolidBrush(mezclar(fondoBarra, t.error, 35));
            HGDIOBJ vb2 = SelectObject(mem, bh);
            HGDIOBJ vp2 = SelectObject(mem, GetStockObject(NULL_PEN));
            RoundRect(mem, cr.left, cr.top, cr.right + 1, cr.bottom + 1, esc(5), esc(5));
            SelectObject(mem, vp2);
            SelectObject(mem, vb2);
            DeleteObject(bh);
        }
        HPEN lx = CreatePen(PS_SOLID, std::max(1, esc(1)), sobreCerrar ? t.error : (activa || hover ? textoActivo : textoInactivo));
        HGDIOBJ vlx = SelectObject(mem, lx);
        int m = esc(4);
        MoveToEx(mem, cr.left + m, cr.top + m, nullptr);
        LineTo(mem, cr.right - m, cr.bottom - m);
        MoveToEx(mem, cr.right - m - 1, cr.top + m, nullptr);
        LineTo(mem, cr.left + m - 1, cr.bottom - m + 1);
        SelectObject(mem, vlx);
        DeleteObject(lx);
    }
    RestoreDC(mem, guardada);

    // flechas de desplazamiento
    auto flecha = [&](bool izq) {
        RECT r = rectFlecha(izq);
        bool activa = izq ? desp_ > 0 : desp_ < std::max(0, (int)(total_ - (z.right - z.left)));
        bool hover = sobreZona_ == (izq ? FlechaIzq : FlechaDer);
        if (hover && activa) {
            HBRUSH b = CreateSolidBrush(fondoHover);
            FillRect(mem, &r, b);
            DeleteObject(b);
        }
        COLORREF col = activa ? textoActivo : mezclar(fondoBarra, textoActivo, 30);
        HBRUSH bp = CreateSolidBrush(col);
        HGDIOBJ vb2 = SelectObject(mem, bp);
        HGDIOBJ vp2 = SelectObject(mem, GetStockObject(NULL_PEN));
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2, a = esc(4);
        POINT tri[3];
        if (izq) { tri[0] = {cx + a / 2, cy - a}; tri[1] = {cx + a / 2, cy + a}; tri[2] = {cx - a / 2 - 1, cy}; }
        else     { tri[0] = {cx - a / 2, cy - a}; tri[1] = {cx - a / 2, cy + a}; tri[2] = {cx + a / 2 + 1, cy}; }
        Polygon(mem, tri, 3);
        SelectObject(mem, vp2);
        SelectObject(mem, vb2);
        DeleteObject(bp);
    };
    if (desborda_) {
        flecha(true);
        flecha(false);
    }
    // boton "+"
    {
        RECT r = rectNueva();
        bool hover = sobreZona_ == Nueva;
        if (hover) {
            HBRUSH b = CreateSolidBrush(fondoHover);
            HGDIOBJ vb2 = SelectObject(mem, b);
            HGDIOBJ vp2 = SelectObject(mem, GetStockObject(NULL_PEN));
            RoundRect(mem, r.left, r.top, r.right + 1, r.bottom + 1, esc(6), esc(6));
            SelectObject(mem, vp2);
            SelectObject(mem, vb2);
            DeleteObject(b);
        }
        HPEN lp2 = CreatePen(PS_SOLID, std::max(1, esc(1)) + (dpi() >= 144 ? 1 : 0), textoActivo);
        HGDIOBJ vl2 = SelectObject(mem, lp2);
        int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2, a = esc(6);
        MoveToEx(mem, cx - a, cy, nullptr);
        LineTo(mem, cx + a + 1, cy);
        MoveToEx(mem, cx, cy - a, nullptr);
        LineTo(mem, cx, cy + a + 1);
        SelectObject(mem, vl2);
        DeleteObject(lp2);
    }
    SelectObject(mem, vf);
    BitBlt(dc, 0, 0, c.right, c.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, vb);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(h_, &ps);
}

// ---------------------------------------------------------------- raton

void BarraPestanas::avisar(WPARAM codigo, LPARAM dato, bool enviar) {
    if (!padre_) return;
    if (enviar) SendMessageW(padre_, WM_APP_PESTANA, codigo, dato);
    else PostMessageW(padre_, WM_APP_PESTANA, codigo, dato);
}

LRESULT BarraPestanas::msg(UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CREATE:
            tips_ = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0,
                                    h_, nullptr, instancia(), nullptr);
            if (tips_) SendMessageW(tips_, TTM_SETMAXTIPWIDTH, 0, esc(600));
            if (tips_ && tema().oscuro) temaTooltip(tips_);
            return 0;
        case WM_DESTROY:
            // el control de ayuda es hijo de esta ventana y se destruye con ella
            tips_ = nullptr;
            return 0;
        case WM_SIZE:
            recalcular();
            return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: pintar(); return 0;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;   // la barra nunca roba el foco al editor
        case WM_NOTIFY: {
            NMHDR* n = reinterpret_cast<NMHDR*>(l);
            if (n->hwndFrom == tips_ && n->code == TTN_GETDISPINFOW) {
                NMTTDISPINFOW* d = reinterpret_cast<NMTTDISPINFOW*>(l);
                int i = (int)n->idFrom;
                if (i >= 0 && i < (int)items_.size()) d->lpszText = const_cast<wchar_t*>(items_[i].tooltip.c_str());
                return 0;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
            if (!siguiendo_) {
                TRACKMOUSEEVENT te = {sizeof te, TME_LEAVE, h_, 0};
                TrackMouseEvent(&te);
                siguiendo_ = true;
            }
            int i = -1;
            Zona z = golpe(x, y, &i);
            if (z != sobreZona_ || i != sobre_) {
                sobreZona_ = z;
                sobre_ = i;
                InvalidateRect(h_, nullptr, FALSE);
            }
            if (presionada_ >= 0 && presionadaZona_ == Pestana && (w & MK_LBUTTON)) {
                if (!arrastrando_ && abs(x - xInicio_) > esc(6)) arrastrando_ = true;
                if (arrastrando_ && (int)items_.size() > 1) {
                    int destino = pestanaEnX(x);
                    if (destino >= 0 && destino != presionada_) {
                        // el padre reordena sus datos y llama a mover()
                        avisar(PEST_MOVER, MAKELPARAM(presionada_, destino), true);
                        presionada_ = destino;
                    }
                }
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            siguiendo_ = false;
            if (sobreZona_ != Nada || sobre_ >= 0) {
                sobreZona_ = Nada;
                sobre_ = -1;
                InvalidateRect(h_, nullptr, FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l), i = -1;
            Zona z = golpe(x, y, &i);
            presionada_ = i;
            presionadaZona_ = z;
            arrastrando_ = false;
            xInicio_ = x;
            if (z == Nada && m == WM_LBUTTONDBLCLK) {
                avisar(PEST_NUEVA, 0, false);
                return 0;
            }
            if (z == Pestana || z == Cerrar || z == Nueva || z == FlechaIzq || z == FlechaDer) SetCapture(h_);
            if (z == Pestana && i != sel_) avisar(PEST_SELECCIONAR, i, true);
            if (z == FlechaIzq) desplazar(-esc(120));
            if (z == FlechaDer) desplazar(esc(120));
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l), i = -1;
            Zona z = golpe(x, y, &i);
            if (!arrastrando_) {
                if (z == Cerrar && presionadaZona_ == Cerrar && i == presionada_ && i >= 0) avisar(PEST_CERRAR, items_[i].id, false);
                else if (z == Nueva && presionadaZona_ == Nueva) avisar(PEST_NUEVA, 0, false);
            }
            presionada_ = -1;
            presionadaZona_ = Nada;
            arrastrando_ = false;
            if (GetCapture() == h_) ReleaseCapture();   // al final: WM_CAPTURECHANGED reinicia el estado del raton
            return 0;
        }
        case WM_CAPTURECHANGED:
            presionada_ = -1;
            presionadaZona_ = Nada;
            arrastrando_ = false;
            return 0;
        case WM_MBUTTONUP: {
            int i = -1;
            Zona z = golpe(GET_X_LPARAM(l), GET_Y_LPARAM(l), &i);
            if ((z == Pestana || z == Cerrar) && i >= 0) avisar(PEST_CERRAR, items_[i].id, false);
            return 0;
        }
        case WM_RBUTTONUP: {
            int i = -1;
            Zona z = golpe(GET_X_LPARAM(l), GET_Y_LPARAM(l), &i);
            if ((z == Pestana || z == Cerrar) && i >= 0) avisar(PEST_MENU, items_[i].id, false);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            int d = GET_WHEEL_DELTA_WPARAM(w);
            desplazar(d > 0 ? -esc(90) : esc(90));
            return 0;
        }
    }
    return DefWindowProcW(h_, m, w, l);
}

}  // namespace ui
