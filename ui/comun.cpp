#include "comun.h"

namespace ui {

namespace {
Tema g_claro = {false,
                RGB(255, 255, 255), RGB(32, 32, 32),
                RGB(243, 243, 243), RGB(140, 140, 140),
                RGB(11, 92, 173), RGB(123, 63, 160), RGB(10, 123, 131), RGB(179, 90, 0),
                RGB(9, 134, 88), RGB(106, 115, 125),
                RGB(200, 30, 30), RGB(176, 110, 0), RGB(30, 80, 190), RGB(110, 110, 110),
                RGB(255, 243, 176),
                RGB(250, 250, 252),
                RGB(228, 232, 240), RGB(50, 60, 80),
                RGB(228, 232, 240), RGB(240, 240, 240), RGB(229, 241, 251), RGB(204, 228, 247),
                RGB(205, 208, 215), RGB(0, 120, 215), RGB(255, 255, 255), RGB(96, 96, 96),
                RGB(109, 109, 109), RGB(255, 255, 255), RGB(255, 255, 255), RGB(145, 201, 247)};
Tema g_oscuro = {true,
                 RGB(30, 30, 30), RGB(212, 212, 212),
                 RGB(37, 37, 38), RGB(133, 133, 133),
                 RGB(86, 156, 214), RGB(197, 134, 192), RGB(78, 201, 176), RGB(206, 145, 120),
                 RGB(181, 206, 168), RGB(106, 153, 85),
                 RGB(244, 100, 100), RGB(230, 180, 80), RGB(120, 170, 255), RGB(150, 150, 150),
                 RGB(90, 74, 0),
                 RGB(37, 37, 38),
                 RGB(45, 45, 48), RGB(204, 204, 204),
                 RGB(37, 37, 38), RGB(45, 45, 48), RGB(62, 62, 66), RGB(9, 71, 113),
                 RGB(63, 63, 70), RGB(55, 148, 255), RGB(255, 255, 255), RGB(170, 170, 170),
                 RGB(150, 150, 155), RGB(30, 30, 30), RGB(37, 37, 38), RGB(9, 71, 113)};
const Tema* g_tema = &g_claro;
int g_dpi = 96;
HINSTANCE g_inst = nullptr;
HFONT g_fUI = nullptr;
HFONT g_fNeg = nullptr;
HFONT g_fMono[32] = {};
}  // namespace

const Tema& tema() { return *g_tema; }
void ponerTemaOscuro(bool oscuro) { g_tema = oscuro ? &g_oscuro : &g_claro; }

COLORREF mezclarColor(COLORREF a, COLORREF b, int pctB) {
    auto m = [&](int x, int y) { return (x * (100 - pctB) + y * pctB) / 100; };
    return RGB(m(GetRValue(a), GetRValue(b)), m(GetGValue(a), GetGValue(b)), m(GetBValue(a), GetBValue(b)));
}

int dpi() { return g_dpi; }
void ponerDpi(int d) { g_dpi = d > 0 ? d : 96; }
HINSTANCE instancia() { return g_inst; }
void ponerInstancia(HINSTANCE h) { g_inst = h; }

static HFONT crearFuente(const wchar_t* cara, int pt, bool negrita) {
    return CreateFontW(-MulDiv(pt, g_dpi, 72), 0, 0, 0, negrita ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, cara);
}

void recrearFuentes() {
    // Las fuentes anteriores no se destruyen: los controles pueden seguir usandolas
    // hasta que reciban WM_SETFONT; son pocas y de vida corta (solo al cambiar el DPI).
    g_fUI = crearFuente(L"Segoe UI", 9, false);
    g_fNeg = crearFuente(L"Segoe UI", 9, true);
    for (auto& f : g_fMono) f = nullptr;
}

HFONT fuenteUI() {
    if (!g_fUI) recrearFuentes();
    return g_fUI;
}
HFONT fuenteNegrita() {
    if (!g_fNeg) recrearFuentes();
    return g_fNeg;
}
HFONT fuenteMono(int pt) {
    if (pt < 6) pt = 6;
    if (pt > 31) pt = 31;
    if (!g_fMono[pt]) g_fMono[pt] = crearFuente(L"Consolas", pt, false);
    return g_fMono[pt];
}

HICON crearIcono(int tam) {
    // Icono incrustado en el .exe (recurso 100); si no esta, se dibuja en codigo.
    if (HICON r = (HICON)LoadImageW(instancia(), MAKEINTRESOURCEW(100), IMAGE_ICON, tam, tam, LR_DEFAULTCOLOR)) return r;
    using namespace Gdiplus;
    Bitmap bmp(tam, tam, PixelFormat32bppARGB);
    {
        Graphics g(&bmp);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.Clear(Color(0, 0, 0, 0));
        float u = tam / 32.0f;
        SolidBrush fondo(Color(255, 30, 90, 170));
        g.FillEllipse(&fondo, 1 * u, 1 * u, 30 * u, 30 * u);
        Pen lapiz(Color(255, 255, 255, 255), 1.6f * u);
        SolidBrush blanco(Color(255, 255, 255, 255));
        g.FillRectangle(&blanco, 10 * u, 6 * u, 12 * u, 6 * u);
        PointF rombo[4] = {PointF(16 * u, 15 * u), PointF(23 * u, 20 * u), PointF(16 * u, 25 * u),
                           PointF(9 * u, 20 * u)};
        g.FillPolygon(&blanco, rombo, 4);
        g.DrawLine(&lapiz, 16 * u, 12 * u, 16 * u, 15 * u);
    }
    HICON h = nullptr;
    bmp.GetHICON(&h);
    return h;
}

void dibujarCabecera(HDC dc, const RECT& r, const wchar_t* texto) {
    const Tema& t = tema();
    HBRUSH b = CreateSolidBrush(t.cabecera);
    FillRect(dc, &r, b);
    DeleteObject(b);
    HGDIOBJ vieja = SelectObject(dc, fuenteNegrita());
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, t.cabeceraTexto);
    RECT rt = r;
    rt.left += esc(8);
    DrawTextW(dc, texto, -1, &rt, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
    SelectObject(dc, vieja);
    if (t.oscuro) {   // linea fina inferior (separa la franja del contenido)
        RECT l = {r.left, r.bottom - 1, r.right, r.bottom};
        HBRUSH bl = CreateSolidBrush(t.borde);
        FillRect(dc, &l, bl);
        DeleteObject(bl);
    }
}

}  // namespace ui
