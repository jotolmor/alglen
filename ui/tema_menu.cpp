// Menus con el tema oscuro: desplegables dibujados por el programa (owner-draw) y barra de menu pintada con los mensajes UAH.
#include "tema_win.h"

namespace ui {

namespace {

// Mensajes sin documentar que Windows envia a la ventana para pintar la barra de menu (estables desde Windows Vista).
constexpr UINT kUahDrawMenu = 0x0091, kUahDrawMenuItem = 0x0092;
struct UahMenu {
    HMENU hmenu;
    HDC hdc;
    DWORD flags;
};
struct UahMenuItemMetrics {
    DWORD v[4];   // union de 2 o 4 pares cx/cy
    DWORD w[4];
};
struct UahPopupMetrics {
    DWORD cx[4];
    DWORD flags;
};
struct UahMenuItem {
    int posicion;
    UahMenuItemMetrics m;
    UahPopupMetrics p;
};
struct UahDrawMenuItem {
    DRAWITEMSTRUCT dis;
    UahMenu um;
    UahMenuItem umi;
};

// Datos de un elemento dibujado por el programa (se guardan en dwItemData; menuTemaDestruir los libera).
struct ItemMenu {
    std::wstring texto, atajo;   // el texto conserva los '&' (DrawText subraya el atajo de teclado)
    wchar_t mnemonico = 0;
    bool separador = false, submenu = false;
};

wchar_t mnemonicoDe(const std::wstring& t) {
    for (size_t i = 0; i + 1 < t.size(); ++i)
        if (t[i] == L'&') {
            if (t[i + 1] == L'&') {
                ++i;
                continue;
            }
            return t[i + 1];
        }
    return 0;
}

ItemMenu* datosDe(HMENU m, int pos) {
    MENUITEMINFOW mi = {};
    mi.cbSize = sizeof mi;
    mi.fMask = MIIM_FTYPE | MIIM_DATA;
    if (!GetMenuItemInfoW(m, (UINT)pos, TRUE, &mi) || !(mi.fType & MFT_OWNERDRAW)) return nullptr;
    return reinterpret_cast<ItemMenu*>(mi.dwItemData);
}

inline Gdiplus::Color gc(COLORREF c) { return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c)); }

void medir(HWND h, MEASUREITEMSTRUCT* mi) {
    const ItemMenu* d = reinterpret_cast<const ItemMenu*>(mi->itemData);
    if (!d) return;
    if (d->separador) {
        mi->itemWidth = (UINT)esc(20);
        mi->itemHeight = (UINT)esc(9);
        return;
    }
    HDC dc = GetDC(h);
    HGDIOBJ vf = SelectObject(dc, fuenteUI());
    RECT r1 = {0, 0, 0, 0}, r2 = {0, 0, 0, 0};
    DrawTextW(dc, d->texto.c_str(), -1, &r1, DT_SINGLELINE | DT_CALCRECT | DT_LEFT);
    if (!d->atajo.empty()) DrawTextW(dc, d->atajo.c_str(), -1, &r2, DT_SINGLELINE | DT_CALCRECT | DT_LEFT | DT_NOPREFIX);
    SelectObject(dc, vf);
    ReleaseDC(h, dc);
    int ancho = esc(34) + (r1.right - r1.left) + (d->atajo.empty() ? 0 : esc(34) + (r2.right - r2.left)) + (d->submenu ? esc(28) : esc(18));
    mi->itemWidth = (UINT)ancho;
    mi->itemHeight = (UINT)std::max(esc(26), (int)(r1.bottom - r1.top) + esc(10));
}

void dibujar(const DRAWITEMSTRUCT* dis) {
    const ItemMenu* d = reinterpret_cast<const ItemMenu*>(dis->itemData);
    const Tema& t = tema();
    if (!d) return;
    HDC dc = dis->hDC;
    RECT rc = dis->rcItem;
    FillRect(dc, &rc, temaPincel(t.menuFondo));
    if (d->separador) {
        int y = (rc.top + rc.bottom) / 2;
        RECT l = {rc.left + esc(12), y, rc.right - esc(12), y + 1};
        FillRect(dc, &l, temaPincel(t.borde));
        return;
    }
    bool deshab = (dis->itemState & (ODS_GRAYED | ODS_DISABLED)) != 0;
    bool sel = (dis->itemState & ODS_SELECTED) != 0 && !deshab;
    bool marcado = (dis->itemState & ODS_CHECKED) != 0;
    if (sel) {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::SolidBrush b(gc(t.menuSel));
        float x = (float)rc.left + esc(4), y = (float)rc.top + esc(1), w = (float)(rc.right - rc.left) - esc(8), h = (float)(rc.bottom - rc.top) - esc(2), r = (float)esc(4), dd = r * 2;
        Gdiplus::GraphicsPath p;
        p.AddArc(x, y, dd, dd, 180, 90);
        p.AddArc(x + w - dd, y, dd, dd, 270, 90);
        p.AddArc(x + w - dd, y + h - dd, dd, dd, 0, 90);
        p.AddArc(x, y + h - dd, dd, dd, 90, 90);
        p.CloseFigure();
        g.FillPath(&b, &p);
    }
    COLORREF colTexto = deshab ? t.deshab : sel ? t.sobreAcento : t.texto;
    COLORREF colAtajo = deshab ? t.deshab : sel ? mezclarColor(t.sobreAcento, t.menuSel, 22) : t.tenue;
    int centroY = (rc.top + rc.bottom) / 2;
    if (marcado) {   // marca de verificacion en la columna izquierda
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen p(gc(colTexto), std::max(1.6f, (float)esc(2) * 0.85f));
        p.SetLineJoin(Gdiplus::LineJoinRound);
        p.SetStartCap(Gdiplus::LineCapRound);
        p.SetEndCap(Gdiplus::LineCapRound);
        float cx = (float)rc.left + esc(17), cy = (float)centroY, k = (float)esc(1);
        Gdiplus::PointF pts[3] = {{cx - 4.5f * k, cy + 0.3f * k}, {cx - 1.5f * k, cy + 3.6f * k}, {cx + 4.8f * k, cy - 3.4f * k}};
        g.DrawLines(&p, pts, 3);
    }
    HGDIOBJ vf = SelectObject(dc, fuenteUI());
    SetBkMode(dc, TRANSPARENT);
    UINT oculta = (dis->itemState & ODS_NOACCEL) ? DT_HIDEPREFIX : 0;
    int derecha = rc.right - (d->submenu ? esc(28) : esc(18));
    if (!d->atajo.empty()) {
        RECT ra = {rc.left, rc.top, derecha, rc.bottom};
        SetTextColor(dc, colAtajo);
        DrawTextW(dc, d->atajo.c_str(), -1, &ra, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
    }
    RECT rt = {rc.left + esc(34), rc.top, derecha, rc.bottom};
    SetTextColor(dc, colTexto);
    DrawTextW(dc, d->texto.c_str(), -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | oculta);
    SelectObject(dc, vf);
}

bool rectBarra(HWND h, RECT& r) {
    MENUBARINFO mbi = {};
    mbi.cbSize = sizeof mbi;
    if (!GetMenuBarInfo(h, OBJID_MENU, 0, &mbi)) return false;
    RECT w;
    GetWindowRect(h, &w);
    r = mbi.rcBar;
    OffsetRect(&r, -w.left, -w.top);
    return true;
}

}  // namespace

void menuTemaPreparar(HMENU m, bool esBarra) {
    const Tema& t = tema();
    if (!t.oscuro || !m) return;
    if (!esBarra) {
        MENUINFO info = {};
        info.cbSize = sizeof info;
        info.fMask = MIM_BACKGROUND;
        info.hbrBack = temaPincel(t.menuFondo);
        SetMenuInfo(m, &info);
    }
    int n = GetMenuItemCount(m);
    for (int i = 0; i < n; ++i) {
        wchar_t buf[512] = {};
        MENUITEMINFOW mi = {};
        mi.cbSize = sizeof mi;
        mi.fMask = MIIM_FTYPE | MIIM_STRING | MIIM_SUBMENU;
        mi.dwTypeData = buf;
        mi.cch = 511;
        if (!GetMenuItemInfoW(m, (UINT)i, TRUE, &mi)) continue;
        if (mi.hSubMenu) menuTemaPreparar(mi.hSubMenu, false);
        if (esBarra || (mi.fType & MFT_OWNERDRAW)) continue;   // los titulos de la barra los pinta UAH con su texto
        auto* d = new ItemMenu();
        d->separador = (mi.fType & MFT_SEPARATOR) != 0;
        d->submenu = mi.hSubMenu != nullptr;
        std::wstring s = d->separador ? L"" : buf;
        size_t tab = s.find(L'\t');
        if (tab != std::wstring::npos) {
            d->atajo = s.substr(tab + 1);
            s.resize(tab);
        }
        if (d->submenu && s.size() > 2 && s.compare(s.size() - 2, 2, L" \u25B8") == 0) s.resize(s.size() - 2);   // la flecha ya la dibuja el sistema
        d->texto = s;
        d->mnemonico = mnemonicoDe(s);
        MENUITEMINFOW set = {};
        set.cbSize = sizeof set;
        set.fMask = MIIM_FTYPE | MIIM_DATA;
        set.fType = mi.fType | MFT_OWNERDRAW;
        set.dwItemData = reinterpret_cast<ULONG_PTR>(d);
        SetMenuItemInfoW(m, (UINT)i, TRUE, &set);
    }
}

static void liberarDatos(HMENU m) {
    int n = GetMenuItemCount(m);
    for (int i = 0; i < n; ++i) {
        MENUITEMINFOW mi = {};
        mi.cbSize = sizeof mi;
        mi.fMask = MIIM_FTYPE | MIIM_DATA | MIIM_SUBMENU;
        if (!GetMenuItemInfoW(m, (UINT)i, TRUE, &mi)) continue;
        if (mi.hSubMenu) liberarDatos(mi.hSubMenu);
        if ((mi.fType & MFT_OWNERDRAW) && mi.dwItemData) {
            delete reinterpret_cast<ItemMenu*>(mi.dwItemData);
            MENUITEMINFOW set = {};
            set.cbSize = sizeof set;
            set.fMask = MIIM_DATA;
            set.dwItemData = 0;
            SetMenuItemInfoW(m, (UINT)i, TRUE, &set);
        }
    }
}

void menuTemaDestruir(HMENU m) {
    if (!m) return;
    liberarDatos(m);
    DestroyMenu(m);
}

bool menuTemaMensaje(HWND h, UINT m, WPARAM w, LPARAM l, LRESULT& res) {
    const Tema& t = tema();
    switch (m) {
        case WM_MEASUREITEM: {
            auto* mi = reinterpret_cast<MEASUREITEMSTRUCT*>(l);
            if (mi->CtlType != ODT_MENU) return false;
            medir(h, mi);
            res = TRUE;
            return true;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(l);
            if (dis->CtlType != ODT_MENU) return false;
            dibujar(dis);
            res = TRUE;
            return true;
        }
        case WM_MENUCHAR: {
            if (!t.oscuro) return false;
            HMENU hm = reinterpret_cast<HMENU>(l);
            wchar_t c = (wchar_t)(UINT_PTR)CharUpperW(reinterpret_cast<LPWSTR>((UINT_PTR)LOWORD(w)));
            int n = GetMenuItemCount(hm), primero = -1, cuantos = 0;
            for (int i = 0; i < n; ++i) {
                ItemMenu* d = datosDe(hm, i);
                if (!d || !d->mnemonico) continue;
                if ((wchar_t)(UINT_PTR)CharUpperW(reinterpret_cast<LPWSTR>((UINT_PTR)d->mnemonico)) == c) {
                    if (primero < 0) primero = i;
                    ++cuantos;
                }
            }
            if (primero < 0) return false;
            res = MAKELRESULT(primero, cuantos == 1 ? MNC_EXECUTE : MNC_SELECT);
            return true;
        }
        case kUahDrawMenu: {
            if (!t.oscuro) return false;
            auto* um = reinterpret_cast<UahMenu*>(l);
            RECT r;
            if (!rectBarra(h, r)) return false;
            FillRect(um->hdc, &r, temaPincel(t.superficie));
            res = TRUE;
            return true;
        }
        case kUahDrawMenuItem: {
            if (!t.oscuro) return false;
            auto* u = reinterpret_cast<UahDrawMenuItem*>(l);
            wchar_t buf[256] = {};
            MENUITEMINFOW mi = {};
            mi.cbSize = sizeof mi;
            mi.fMask = MIIM_STRING;
            mi.dwTypeData = buf;
            mi.cch = 255;
            GetMenuItemInfoW(u->um.hmenu, (UINT)u->umi.posicion, TRUE, &mi);
            UINT est = u->dis.itemState;
            bool deshab = (est & (ODS_GRAYED | ODS_DISABLED | ODS_INACTIVE)) != 0;
            bool activo = (est & (ODS_HOTLIGHT | ODS_SELECTED)) != 0 && !deshab;
            FillRect(u->um.hdc, &u->dis.rcItem, temaPincel(t.superficie));
            if (activo) {
                Gdiplus::Graphics g(u->um.hdc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                Gdiplus::SolidBrush b(gc(t.hover));
                RECT r = u->dis.rcItem;
                float x = (float)r.left + 1, y = (float)r.top + esc(3), w2 = (float)(r.right - r.left) - 2, h2 = (float)(r.bottom - r.top) - esc(6), rr = (float)esc(4), dd = rr * 2;
                Gdiplus::GraphicsPath p;
                p.AddArc(x, y, dd, dd, 180, 90);
                p.AddArc(x + w2 - dd, y, dd, dd, 270, 90);
                p.AddArc(x + w2 - dd, y + h2 - dd, dd, dd, 0, 90);
                p.AddArc(x, y + h2 - dd, dd, dd, 90, 90);
                p.CloseFigure();
                g.FillPath(&b, &p);
            }
            HGDIOBJ vf = SelectObject(u->um.hdc, fuenteUI());
            SetBkMode(u->um.hdc, TRANSPARENT);
            SetTextColor(u->um.hdc, deshab ? t.deshab : t.texto);
            UINT fl = DT_CENTER | DT_SINGLELINE | DT_VCENTER;
            if (est & ODS_NOACCEL) fl |= DT_HIDEPREFIX;
            RECT rt = u->dis.rcItem;
            DrawTextW(u->um.hdc, buf, -1, &rt, fl);
            SelectObject(u->um.hdc, vf);
            res = TRUE;
            return true;
        }
    }
    return false;
}

void menuTemaLineaBarra(HWND h) {
    const Tema& t = tema();
    if (!t.oscuro) return;
    RECT cl, w;
    GetClientRect(h, &cl);
    MapWindowPoints(h, nullptr, reinterpret_cast<POINT*>(&cl), 2);
    GetWindowRect(h, &w);
    OffsetRect(&cl, -w.left, -w.top);
    RECT linea = cl;
    linea.bottom = linea.top;
    linea.top--;
    HDC dc = GetWindowDC(h);
    FillRect(dc, &linea, temaPincel(t.borde));
    ReleaseDC(h, dc);
}

}  // namespace ui
