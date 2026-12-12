#include "dibujo_diagrama.h"

#include <cmath>

namespace ui {

using namespace Gdiplus;
using alglen::Diagrama;
using alglen::Figura;
using alglen::Flecha;

static const double kMargen = 24;
static const double kTitulo = 30;

Compuesto componer(const Diagrama& principal, const std::vector<Diagrama>& subs) {
    Compuesto c;
    c.items.push_back(principal);
    for (const auto& s : subs) c.items.push_back(s);
    bool conTitulos = c.items.size() > 1;
    double anchoMax = 0;
    for (const auto& d : c.items) anchoMax = std::max(anchoMax, d.ancho);
    double y = kMargen;
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Diagrama& d = c.items[i];
        bool titulo = conTitulos || !d.titulo.empty();
        if (titulo) y += kTitulo;
        c.ox.push_back(kMargen + (anchoMax - d.ancho) / 2);
        c.oy.push_back(y);
        y += d.alto + kMargen;
    }
    c.ancho = anchoMax + 2 * kMargen;
    c.alto = y;
    return c;
}

Paleta paletaClara() {
    return {Color(255, 255, 255), Color(255, 70, 80, 100), Color(255, 30, 36, 50), Color(255, 70, 80, 100),
            Color(255, 255, 213, 79), Color(255, 230, 120, 0),
            Color(255, 200, 235, 205), Color(255, 205, 225, 250), Color(255, 255, 232, 190),
            Color(255, 255, 248, 200), Color(255, 225, 215, 245), Color(255, 240, 240, 240),
            Color(255, 20, 110, 230), Color(150, 90, 150, 230)};
}

Paleta paletaOscura() {
    return {Color(255, 37, 37, 38), Color(255, 150, 160, 180), Color(255, 235, 235, 235), Color(255, 160, 170, 190),
            Color(255, 214, 160, 30), Color(255, 255, 214, 80),
            Color(255, 40, 90, 60), Color(255, 40, 70, 115), Color(255, 120, 80, 30),
            Color(255, 110, 100, 40), Color(255, 80, 60, 120), Color(255, 70, 70, 75),
            Color(255, 90, 170, 255), Color(150, 110, 160, 230)};
}

static std::wstring a16(const std::string& s) { return aAncha(s); }

static GraphicsPath* rutaFigura(const Figura& f) {
    auto* r = new GraphicsPath();
    double x0 = f.x - f.w / 2, y0 = f.y - f.h / 2;
    switch (f.tipo) {
        case Figura::Tipo::Inicio:
        case Figura::Tipo::Fin: {
            double d = f.h;
            r->AddArc((REAL)x0, (REAL)y0, (REAL)d, (REAL)d, 90, 180);
            r->AddArc((REAL)(x0 + f.w - d), (REAL)y0, (REAL)d, (REAL)d, 270, 180);
            r->CloseFigure();
            break;
        }
        case Figura::Tipo::EntradaSalida: {
            double s = std::min(f.w * 0.18, 22.0);
            PointF p[4] = {PointF((REAL)(x0 + s), (REAL)y0), PointF((REAL)(x0 + f.w), (REAL)y0),
                           PointF((REAL)(x0 + f.w - s), (REAL)(y0 + f.h)), PointF((REAL)x0, (REAL)(y0 + f.h))};
            r->AddPolygon(p, 4);
            break;
        }
        case Figura::Tipo::Decision: {
            PointF p[4] = {PointF((REAL)f.x, (REAL)y0), PointF((REAL)(x0 + f.w), (REAL)f.y),
                           PointF((REAL)f.x, (REAL)(y0 + f.h)), PointF((REAL)x0, (REAL)f.y)};
            r->AddPolygon(p, 4);
            break;
        }
        case Figura::Tipo::Conector:
            r->AddEllipse((REAL)x0, (REAL)y0, (REAL)f.w, (REAL)f.h);
            break;
        case Figura::Tipo::Proceso:
        case Figura::Tipo::Subproceso:
        default:
            r->AddRectangle(RectF((REAL)x0, (REAL)y0, (REAL)f.w, (REAL)f.h));
            break;
    }
    return r;
}

static Color colorFigura(const Figura& f, const Paleta& p) {
    switch (f.tipo) {
        case Figura::Tipo::Inicio:
        case Figura::Tipo::Fin: return p.inicio;
        case Figura::Tipo::Proceso: return p.proceso;
        case Figura::Tipo::EntradaSalida: return p.entradaSalida;
        case Figura::Tipo::Decision: return p.decision;
        case Figura::Tipo::Subproceso: return p.subproceso;
        case Figura::Tipo::Conector: return p.conector;
    }
    return p.proceso;
}

static void dibujarFlecha(Graphics& g, const Flecha& fl, const Paleta& p, const Font& fuente,
                          const StringFormat& centro) {
    if (fl.puntos.size() < 2) return;
    Pen lapiz(p.flecha, 1.6f);
    lapiz.SetLineJoin(LineJoinRound);
    std::vector<PointF> pts;
    for (const auto& q : fl.puntos) pts.push_back(PointF((REAL)q.first, (REAL)q.second));
    // La ultima porcion se acorta unos px para que la punta no se tape con el trazo.
    PointF a = pts[pts.size() - 2], b = pts.back();
    double dx = b.X - a.X, dy = b.Y - a.Y, len = std::sqrt(dx * dx + dy * dy);
    double ux = len > 0 ? dx / len : 0, uy = len > 0 ? dy / len : 1;
    std::vector<PointF> trazo = pts;
    trazo.back() = PointF((REAL)(b.X - ux * 6), (REAL)(b.Y - uy * 6));
    g.DrawLines(&lapiz, trazo.data(), (INT)trazo.size());
    SolidBrush punta(p.flecha);
    PointF tri[3] = {b, PointF((REAL)(b.X - ux * 10 - uy * 4.5), (REAL)(b.Y - uy * 10 + ux * 4.5)),
                     PointF((REAL)(b.X - ux * 10 + uy * 4.5), (REAL)(b.Y - uy * 10 - ux * 4.5))};
    g.FillPolygon(&punta, tri, 3);
    if (!fl.etiqueta.empty()) {
        PointF p0 = pts[0], p1 = pts[1];
        double ex = p1.X - p0.X, ey = p1.Y - p0.Y, el = std::sqrt(ex * ex + ey * ey);
        double t = el > 0 ? std::min(18.0, el * 0.5) / el : 0;
        // desplazada hacia un lado para no quedar sobre el trazo
        double lx = p0.X + ex * t + (std::fabs(ex) > std::fabs(ey) ? 0 : 11);
        double ly = p0.Y + ey * t - (std::fabs(ex) > std::fabs(ey) ? 9 : 0);
        std::wstring et = a16(fl.etiqueta);
        SolidBrush fondo(p.fondo);
        g.FillRectangle(&fondo, RectF((REAL)(lx - 11), (REAL)(ly - 8), 22, 16));
        SolidBrush txt(p.texto);
        g.DrawString(et.c_str(), (INT)et.size(), &fuente, RectF((REAL)(lx - 14), (REAL)(ly - 8), 28, 16), &centro,
                     &txt);
    }
}

static void dibujarFigura(Graphics& g, const Figura& f, const Paleta& p, bool resaltada, int marca, const Font& fuente) {
    std::unique_ptr<GraphicsPath> ruta(rutaFigura(f));
    SolidBrush relleno(resaltada ? p.resalte : colorFigura(f, p));
    Pen borde(resaltada ? p.resalteBorde : p.borde, resaltada ? 3.0f : 1.5f);
    borde.SetLineJoin(LineJoinRound);
    g.FillPath(&relleno, ruta.get());
    g.DrawPath(&borde, ruta.get());
    if (marca == 1) {   // linea del cursor del editor: contorno suave
        Pen suave(p.suave, 2.5f);
        suave.SetLineJoin(LineJoinRound);
        g.DrawPath(&suave, ruta.get());
    } else if (marca == 2) {   // seleccionada: contorno azul grueso
        Pen sel(p.seleccion, 4.0f);
        sel.SetLineJoin(LineJoinRound);
        g.DrawPath(&sel, ruta.get());
    }
    if (f.tipo == Figura::Tipo::EntradaSalida) {
        // flecha azul en la esquina superior derecha: entra un dato (Leer) o sale un dato (Mostrar)
        const bool entrada = f.texto.rfind("Leer", 0) == 0;
        const double cx = f.x + f.w / 2, cy = f.y - f.h / 2;   // esquina superior derecha
        double ax = cx - 15, ay = cy + 12, bx = cx + 6, by = cy - 7;   // cola -> punta (hacia afuera)
        if (entrada) { std::swap(ax, bx); std::swap(ay, by); }          // hacia dentro
        double dx = bx - ax, dy = by - ay, len = std::sqrt(dx * dx + dy * dy), ux = dx / len, uy = dy / len;
        Color azul(255, 59, 130, 246);
        Pen fle(azul, 2.2f);
        g.DrawLine(&fle, (REAL)ax, (REAL)ay, (REAL)(bx - ux * 5), (REAL)(by - uy * 5));
        SolidBrush ab(azul);
        PointF tri[3] = {PointF((REAL)bx, (REAL)by),
                         PointF((REAL)(bx - ux * 9 - uy * 4.5), (REAL)(by - uy * 9 + ux * 4.5)),
                         PointF((REAL)(bx - ux * 9 + uy * 4.5), (REAL)(by - uy * 9 - ux * 4.5))};
        g.FillPolygon(&ab, tri, 3);
    }
    if (f.tipo == Figura::Tipo::Subproceso) {
        double x0 = f.x - f.w / 2, y0 = f.y - f.h / 2;
        Pen fino(resaltada ? p.resalteBorde : p.borde, 1.2f);
        g.DrawLine(&fino, (REAL)(x0 + 8), (REAL)y0, (REAL)(x0 + 8), (REAL)(y0 + f.h));
        g.DrawLine(&fino, (REAL)(x0 + f.w - 8), (REAL)y0, (REAL)(x0 + f.w - 8), (REAL)(y0 + f.h));
    }
    if (f.texto.empty()) return;
    // Area de texto interior segun la forma
    double tw = f.w, th = f.h;
    switch (f.tipo) {
        case Figura::Tipo::Decision: tw = f.w * 0.62; th = f.h * 0.62; break;
        case Figura::Tipo::EntradaSalida: tw = f.w * 0.78; break;
        case Figura::Tipo::Subproceso: tw = f.w - 24; break;
        case Figura::Tipo::Inicio:
        case Figura::Tipo::Fin: tw = f.w - f.h * 0.5; break;
        default: tw = f.w - 8; break;
    }
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    SolidBrush txt(resaltada ? Color(255, 30, 30, 30) : p.texto);
    std::wstring t = a16(f.texto);
    g.DrawString(t.c_str(), (INT)t.size(), &fuente,
                 RectF((REAL)(f.x - tw / 2), (REAL)(f.y - th / 2), (REAL)tw, (REAL)th), &sf, &txt);
}

void dibujarCompuesto(Graphics& g, const Compuesto& c, const Paleta& p, int lineaResaltada, int lineaSeleccion, int lineaSuave) {
    FontFamily fam(L"Segoe UI");
    Font fuente(&fam, 13.0f, FontStyleRegular, UnitPixel);
    Font fuenteEt(&fam, 12.0f, FontStyleBold, UnitPixel);
    Font fuenteTit(&fam, 16.0f, FontStyleBold, UnitPixel);
    StringFormat centro;
    centro.SetAlignment(StringAlignmentCenter);
    centro.SetLineAlignment(StringAlignmentCenter);
    bool conTitulos = c.items.size() > 1;
    for (size_t i = 0; i < c.items.size(); ++i) {
        const Diagrama& d = c.items[i];
        GraphicsState estado = g.Save();
        g.TranslateTransform((REAL)c.ox[i], (REAL)c.oy[i]);
        if (conTitulos || !d.titulo.empty()) {
            std::wstring t = a16(d.titulo.empty() ? "Programa principal" : d.titulo);
            if (conTitulos && i > 0) t = L"Función: " + t;
            SolidBrush tb(p.texto);
            g.DrawString(t.c_str(), (INT)t.size(), &fuenteTit, PointF(0, (REAL)-kTitulo + 2), &tb);
        }
        for (const auto& fl : d.flechas) dibujarFlecha(g, fl, p, fuenteEt, centro);
        for (const auto& f : d.figuras)
            dibujarFigura(g, f, p, lineaResaltada > 0 && f.linea == lineaResaltada,
                          f.linea > 0 && f.linea == lineaSeleccion ? 2 : (f.linea > 0 && f.linea == lineaSuave ? 1 : 0), fuente);
        g.Restore(estado);
    }
}

bool centroDeLinea(const Compuesto& c, int linea, double& x, double& y, double& w, double& h) {
    if (linea <= 0) return false;
    for (size_t i = 0; i < c.items.size(); ++i)
        for (const auto& f : c.items[i].figuras)
            if (f.linea == linea) {
                x = c.ox[i] + f.x;
                y = c.oy[i] + f.y;
                w = f.w;
                h = f.h;
                return true;
            }
    return false;
}

static bool codificadorPNG(CLSID* clsid) {
    UINT n = 0, tam = 0;
    if (GetImageEncodersSize(&n, &tam) != Ok || tam == 0) return false;
    std::vector<char> buf(tam);
    auto* info = reinterpret_cast<ImageCodecInfo*>(buf.data());
    if (GetImageEncoders(n, tam, info) != Ok) return false;
    for (UINT i = 0; i < n; ++i)
        if (wcscmp(info[i].MimeType, L"image/png") == 0) {
            *clsid = info[i].Clsid;
            return true;
        }
    return false;
}

bool guardarPNG(const Compuesto& c, const std::wstring& ruta, double escala) {
    if (c.vacio()) return false;
    int w = (int)std::ceil(c.ancho * escala), h = (int)std::ceil(c.alto * escala);
    if (w < 1 || h < 1 || w > 16000 || h > 16000) return false;
    Bitmap bmp(w, h, PixelFormat32bppARGB);
    {
        Graphics g(&bmp);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        g.Clear(Color(255, 255, 255, 255));
        g.ScaleTransform((REAL)escala, (REAL)escala);
        dibujarCompuesto(g, c, paletaClara(), 0);
    }
    CLSID png;
    if (!codificadorPNG(&png)) return false;
    return bmp.Save(ruta.c_str(), &png, nullptr) == Ok;
}

}  // namespace ui
