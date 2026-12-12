// Alglen - diagrama de flujo (Task 4)
//
// Texto de las figuras (decision de diseno: SIEMPRE se genera desde el AST, no se usa
// Nodo::textoOriginal, para que el diagrama sea identico venga de donde venga el Programa):
//   Leer X                  EntradaSalida  "Leer X"
//   Escribir a, b           EntradaSalida  "Mostrar a, b"
//   Asignar                 Proceso        "suma ← suma + nota"
//   AsignarElemento         Proceso        "L[i] ← v"
//   CrearLista / Agregar / Quitar   Proceso  "L ← [1, 2]" / "Agregar v a L" / "Quitar elemento i de L"
//   Si / Mientras / RepetirHasta    Decision "¿cond?"  (flechas "Sí" / "No")
//   Para                    Proceso "i ← desde" + Decision "¿i ≤ hasta?" (o ≥ si el paso es negativo)
//                           + Proceso "i ← i + paso" al final del cuerpo (flecha de retorno)
//   RepetirVeces            Proceso "contador ← 1" + Decision "¿contador ≤ N?" + "contador ← contador + 1"
//   Segun                   cadena de Decision "¿valor = caso?"
//   Llamar                  Subproceso "R ← f(a, b)" o "Llamar f(a, b)"
//   Devolver                Proceso "Devolver v"   (el flujo continua; ver limitaciones)
//   Detener                 Fin "Detener" (termina esa rama; no tiene flecha de salida)
// Operadores: * → ×, / → ÷, % → mod, == → =, != → ≠, <= → ≤, >= → ≥, & → "unido con".
#include "diagrama.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace alglen {
namespace {

using Pt = std::pair<double, double>;

constexpr double MARGEN = 30;
constexpr double GAP = 34;        // separacion vertical entre figuras consecutivas
constexpr double CONN = 22;       // diametro del conector
constexpr double CHAR_W = 7.2;    // ancho medio de un caracter (13 px sans-serif)
constexpr double LINEA_H = 16;    // alto de una linea de texto

// ---------------------------------------------------------------- texto
size_t cps(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) if ((c & 0xC0) != 0x80) ++n;
    return n;
}

// Extrae (y quita de s) los primeros n codepoints.
std::string cortar(std::string& s, size_t n) {
    size_t i = 0, cnt = 0;
    while (i < s.size()) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
            if (cnt == n) break;
            ++cnt;
        }
        ++i;
    }
    std::string r = s.substr(0, i);
    s.erase(0, i);
    return r;
}

// Indice (en bytes) tras avanzar hasta n codepoints desde pos, sin pasar de fin.
size_t avanzarCps(const std::string& s, size_t pos, size_t fin, size_t n) {
    size_t cnt = 0;
    while (pos < fin) {
        if ((static_cast<unsigned char>(s[pos]) & 0xC0) != 0x80) {
            if (cnt == n) break;
            ++cnt;
        }
        ++pos;
    }
    return pos;
}

// Parte el texto en lineas de a lo sumo maxc caracteres. Deja de trabajar en cuanto hay mas de
// maxLineas lineas (el resto se descarta), asi el coste es lineal y acotado aunque el texto sea enorme.
std::vector<std::string> ajustar(const std::string& t, size_t maxc, size_t maxLineas) {
    std::vector<std::string> lineas;
    std::string cur;
    size_t curN = 0;
    const size_t n = t.size();
    auto esEsp = [](char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; };
    size_t i = 0;
    while (i < n && lineas.size() <= maxLineas) {
        while (i < n && esEsp(t[i])) ++i;
        if (i >= n) break;
        size_t fin = i;
        while (fin < n && !esEsp(t[fin])) ++fin;
        size_t pos = i;
        i = fin;
        // palabra mas larga que una linea: se corta por indice (corte==fin: el resto cabe en una linea)
        for (;;) {
            const size_t corte = avanzarCps(t, pos, fin, maxc + 1);
            if (corte == fin) break;
            if (!cur.empty()) { lineas.push_back(cur); cur.clear(); curN = 0; }
            const size_t e = avanzarCps(t, pos, fin, maxc);
            lineas.push_back(t.substr(pos, e - pos));
            pos = e;
            if (lineas.size() > maxLineas) break;
        }
        if (lineas.size() > maxLineas) break;
        if (pos >= fin) continue;
        const size_t wN = cps(t.substr(pos, fin - pos));
        const std::string p = t.substr(pos, fin - pos);
        if (cur.empty()) { cur = p; curN = wN; }
        else if (curN + 1 + wN <= maxc) { cur += " "; cur += p; curN += 1 + wN; }
        else { lineas.push_back(cur); cur = p; curN = wN; }
    }
    if (!cur.empty() && lineas.size() <= maxLineas) lineas.push_back(cur);
    if (lineas.size() > maxLineas) {
        lineas.resize(maxLineas);
        std::string tmp = lineas.back();
        std::string base = cortar(tmp, maxc - 1);
        lineas.back() = base + "\xE2\x80\xA6";  // …
    }
    return lineas;
}

size_t anchoMax(Figura::Tipo t) {
    switch (t) {
        case Figura::Tipo::Inicio: case Figura::Tipo::Fin: return 30;
        case Figura::Tipo::Decision: return 18;
        case Figura::Tipo::EntradaSalida: return 24;
        default: return 26;
    }
}

struct Medida { double w, h; std::vector<std::string> lineas; };

double par(double v) { return 2 * std::ceil(v / 2); }

Medida medir(Figura::Tipo t, const std::string& texto) {
    Medida m;
    if (t == Figura::Tipo::Conector) { m.w = m.h = CONN; return m; }
    m.lineas = ajustar(texto, anchoMax(t), 4);
    size_t mc = 0;
    for (auto& l : m.lineas) mc = std::max(mc, cps(l));
    double tw = mc * CHAR_W, th = m.lineas.size() * LINEA_H;
    switch (t) {
        case Figura::Tipo::Inicio: case Figura::Tipo::Fin:
            m.w = std::max(100.0, tw + 44); m.h = std::max(40.0, th + 18); break;
        case Figura::Tipo::EntradaSalida:
            m.w = std::max(140.0, tw + 60); m.h = std::max(44.0, th + 22); break;
        case Figura::Tipo::Decision:
            m.w = std::max(150.0, 1.8 * tw + 10); m.h = std::max(76.0, 2.4 * th + 4); break;
        case Figura::Tipo::Subproceso:
            m.w = std::max(130.0, tw + 48); m.h = std::max(44.0, th + 22); break;
        default:
            m.w = std::max(120.0, tw + 28); m.h = std::max(44.0, th + 22); break;
    }
    m.w = par(m.w);
    m.h = par(m.h);
    return m;
}

// ---------------------------------------------------------------- expresiones
int prec(const std::string& op) {
    if (op == "o") return 1;
    if (op == "y") return 2;
    if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") return 3;
    if (op == "&") return 4;
    if (op == "+" || op == "-") return 5;
    if (op == "*" || op == "/" || op == "%") return 6;
    if (op == "^") return 7;
    return 5;
}

std::string opTxt(const std::string& op) {
    if (op == "*") return "\xC3\x97";         // ×
    if (op == "/") return "\xC3\xB7";         // ÷
    if (op == "%") return "mod";
    if (op == "==") return "=";
    if (op == "!=") return "\xE2\x89\xA0";    // ≠
    if (op == "<=") return "\xE2\x89\xA4";    // ≤
    if (op == ">=") return "\xE2\x89\xA5";    // ≥
    if (op == "&") return "unido con";
    return op;
}

std::string numTxt(double v) {
    char b[64];
    if (v == std::floor(v) && std::fabs(v) < 1e15) std::snprintf(b, sizeof b, "%.0f", v);
    else std::snprintf(b, sizeof b, "%.10g", v);
    return b;
}

std::string exprT(const ExprPtr& e, int pp = 0, bool der = false) {
    if (!e) return "?";
    switch (e->op) {
        case Expr::Op::Num: return numTxt(e->num);
        case Expr::Op::Txt: return "\"" + e->txt + "\"";
        case Expr::Op::Log: return e->log ? "verdadero" : "falso";
        case Expr::Op::Var: return e->nombre;
        case Expr::Op::Bin: {
            if (e->args.size() < 2) return "?";
            int p = prec(e->nombre);
            std::string s = exprT(e->args[0], p, false) + " " + opTxt(e->nombre) + " " +
                            exprT(e->args[1], p, true);
            if (p < pp || (p == pp && der)) s = "(" + s + ")";
            return s;
        }
        case Expr::Op::Un: {
            if (e->args.empty()) return "?";
            if (e->nombre == "no") return "no " + exprT(e->args[0], 4, false);
            return "-" + exprT(e->args[0], 8, false);
        }
        case Expr::Op::Llamada: {
            std::string s = e->nombre + "(";
            for (size_t i = 0; i < e->args.size(); ++i) s += (i ? ", " : "") + exprT(e->args[i]);
            return s + ")";
        }
        case Expr::Op::Elemento:
            if (e->args.size() < 2) return "?";
            return exprT(e->args[0], 8) + "[" + exprT(e->args[1]) + "]";
        case Expr::Op::Longitud:
            return "longitud(" + (e->args.empty() ? std::string("?") : exprT(e->args[0])) + ")";
    }
    return "?";
}

std::string ex(const Nodo& n, size_t i) { return i < n.exprs.size() ? exprT(n.exprs[i]) : "?"; }

std::string unir(const std::vector<ExprPtr>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + exprT(v[i]);
    return s;
}

// ---------------------------------------------------------------- bloques de layout
// Coordenadas locales: eje del flujo en x = 0, borde superior del bloque en y = 0.
struct Bloque {
    std::vector<Figura> figs;
    std::vector<Flecha> fl;
    double L = 0, R = 0, H = 0;     // extension a la izquierda/derecha del eje y alto
    int entrada = -1;               // figura de entrada (su centro esta en x=0, borde superior en y=0)
    int salida = -1;                // figura de la que sale la flecha hacia lo siguiente
    std::string etSalida;
    std::vector<Pt> ptsSalida;      // polilinea de salida; termina en (0, H)
    bool terminal = false;          // true: el flujo no continua (Detener)
    bool vacio() const { return figs.empty(); }
};

void limpiar(std::vector<Pt>& p) {
    std::vector<Pt> r;
    for (auto& q : p) {
        if (!r.empty() && std::fabs(r.back().first - q.first) < 1e-6 &&
            std::fabs(r.back().second - q.second) < 1e-6) continue;
        r.push_back(q);
    }
    bool cambio = true;
    while (cambio) {
        cambio = false;
        for (size_t i = 1; i + 1 < r.size(); ++i) {
            bool h = std::fabs(r[i - 1].second - r[i].second) < 1e-6 &&
                     std::fabs(r[i].second - r[i + 1].second) < 1e-6;
            bool v = std::fabs(r[i - 1].first - r[i].first) < 1e-6 &&
                     std::fabs(r[i].first - r[i + 1].first) < 1e-6;
            if (h || v) { r.erase(r.begin() + static_cast<long>(i)); cambio = true; break; }
        }
    }
    p = r;
}

Flecha mkFlecha(int d, int h, const std::string& et, std::vector<Pt> pts) {
    limpiar(pts);
    Flecha f;
    f.desde = d; f.hasta = h; f.etiqueta = et; f.puntos = pts;
    return f;
}

std::vector<Pt> trasl(std::vector<Pt> p, double dx, double dy) {
    for (auto& q : p) { q.first += dx; q.second += dy; }
    return p;
}

int absorber(Bloque& d, const Bloque& s, double dx, double dy) {
    int off = static_cast<int>(d.figs.size());
    for (Figura f : s.figs) { f.x += dx; f.y += dy; d.figs.push_back(f); }
    for (Flecha f : s.fl) {
        f.desde += off; f.hasta += off;
        for (auto& p : f.puntos) { p.first += dx; p.second += dy; }
        d.fl.push_back(f);
    }
    return off;
}

Bloque simple(Figura::Tipo t, const std::string& texto, int linea, bool terminal = false) {
    Bloque b;
    Figura f;
    f.tipo = t; f.texto = texto; f.linea = linea;
    Medida m = medir(t, texto);
    f.w = m.w; f.h = m.h; f.x = 0; f.y = m.h / 2;
    b.figs.push_back(f);
    b.L = b.R = m.w / 2;
    b.H = m.h;
    b.entrada = b.salida = 0;
    b.ptsSalida = {{0, m.h}};
    b.terminal = terminal;
    return b;
}

Bloque secuencia(const std::vector<Bloque>& items) {
    Bloque r;
    bool primero = true, pTerm = false;
    double y = 0;
    int pSal = -1;
    std::string pEt;
    std::vector<Pt> pPts;
    for (const Bloque& b : items) {
        if (b.vacio()) continue;
        if (!primero && pTerm) break;  // lo que sigue a Detener es inalcanzable
        double dy = primero ? 0 : y + GAP;
        int off = absorber(r, b, 0, dy);
        if (primero) {
            r.entrada = b.entrada + off;
        } else {
            auto pts = pPts;
            pts.push_back({0, dy});
            r.fl.push_back(mkFlecha(pSal, b.entrada + off, pEt, pts));
        }
        r.L = std::max(r.L, b.L);
        r.R = std::max(r.R, b.R);
        pSal = b.salida + off;
        pEt = b.etSalida;
        pPts = trasl(b.ptsSalida, 0, dy);
        pTerm = b.terminal;
        y = dy + b.H;
        primero = false;
    }
    if (primero) return r;
    r.H = y;
    r.salida = pSal;
    r.etSalida = pEt;
    r.ptsSalida = pPts;
    r.terminal = pTerm;
    return r;
}

// Si/Si no: decision con ramas lado a lado que reconvergen en un conector.
Bloque bloqueSi(const std::string& cond, int linea, const Bloque& T, const Bloque& E) {
    Bloque r;
    Bloque d = simple(Figura::Tipo::Decision, "\xC2\xBF" + cond + "?", linea);
    const double Dw = d.figs[0].w, Dh = d.figs[0].h;
    r.figs.push_back(d.figs[0]);
    r.entrada = 0;
    const double yb = Dh + 40;
    double xt = -(Dw / 2 + 30), xe = Dw / 2 + 30;
    double necesario = T.R + E.L + 40;
    if (xe - xt < necesario) {
        double extra = necesario - (xe - xt);
        xt -= extra / 2;
        xe += extra / 2;
    }
    const double Hb = std::max(T.H, E.H);
    const bool ambasTerminales = (!T.vacio() && T.terminal) && (!E.vacio() && E.terminal);
    const double Cy = yb + Hb + 30;
    const std::string SI = "S\xC3\xAD";

    int offT = -1, offE = -1;
    if (!T.vacio()) offT = absorber(r, T, xt, yb);
    if (!E.vacio()) offE = absorber(r, E, xe, yb);
    int conn = -1;
    if (!ambasTerminales) {
        Figura c;
        c.tipo = Figura::Tipo::Conector; c.w = c.h = CONN; c.x = 0; c.y = Cy;
        conn = static_cast<int>(r.figs.size());
        r.figs.push_back(c);
    }
    // rama "Si" (izquierda)
    if (!T.vacio()) {
        r.fl.push_back(mkFlecha(0, T.entrada + offT, SI,
                                {{-Dw / 2, Dh / 2}, {xt, Dh / 2}, {xt, yb}}));
        if (!T.terminal) {
            auto pts = trasl(T.ptsSalida, xt, yb);
            pts.push_back({xt, Cy});
            pts.push_back({-CONN / 2, Cy});
            r.fl.push_back(mkFlecha(T.salida + offT, conn, T.etSalida, pts));
        }
    } else {
        r.fl.push_back(mkFlecha(0, conn, SI,
                                {{-Dw / 2, Dh / 2}, {xt, Dh / 2}, {xt, Cy}, {-CONN / 2, Cy}}));
    }
    // rama "No" (derecha)
    if (!E.vacio()) {
        r.fl.push_back(mkFlecha(0, E.entrada + offE, "No",
                                {{Dw / 2, Dh / 2}, {xe, Dh / 2}, {xe, yb}}));
        if (!E.terminal) {
            auto pts = trasl(E.ptsSalida, xe, yb);
            pts.push_back({xe, Cy});
            pts.push_back({CONN / 2, Cy});
            r.fl.push_back(mkFlecha(E.salida + offE, conn, E.etSalida, pts));
        }
    } else {
        r.fl.push_back(mkFlecha(0, conn, "No",
                                {{Dw / 2, Dh / 2}, {xe, Dh / 2}, {xe, Cy}, {CONN / 2, Cy}}));
    }
    r.L = std::max(Dw / 2, -xt + T.L);
    r.R = std::max(Dw / 2, xe + E.R);
    if (ambasTerminales) {
        r.H = yb + Hb;
        r.terminal = true;
        r.salida = 0;
        r.ptsSalida = {{0, r.H}};
    } else {
        r.H = Cy + CONN / 2;
        r.salida = conn;
        r.ptsSalida = {{0, r.H}};
    }
    return r;
}

// Mientras: decision arriba, cuerpo abajo ("Si"), retorno por el carril izquierdo,
// salida ("No") por el carril derecho.
Bloque bloqueMientras(const std::string& cond, int linea, const Bloque& B) {
    Bloque r;
    Bloque d = simple(Figura::Tipo::Decision, "\xC2\xBF" + cond + "?", linea);
    const double Dw = d.figs[0].w, Dh = d.figs[0].h;
    r.figs.push_back(d.figs[0]);
    r.entrada = 0;
    const double yb = Dh + 36;
    const std::string SI = "S\xC3\xAD";
    const double xr = std::max(B.L, Dw / 2) + 30;
    const double xn = std::max(B.R, Dw / 2) + 30;
    double retY;
    if (B.vacio()) {
        retY = Dh + 30;
        r.fl.push_back(mkFlecha(0, 0, SI, {{0, Dh}, {0, retY}, {-xr, retY}, {-xr, Dh / 2}, {-Dw / 2, Dh / 2}}));
    } else {
        int off = absorber(r, B, 0, yb);
        r.fl.push_back(mkFlecha(0, B.entrada + off, SI, {{0, Dh}, {0, yb}}));
        retY = yb + B.H + 30;
        if (!B.terminal) {
            auto pts = trasl(B.ptsSalida, 0, yb);
            pts.push_back({0, retY});
            pts.push_back({-xr, retY});
            pts.push_back({-xr, Dh / 2});
            pts.push_back({-Dw / 2, Dh / 2});
            r.fl.push_back(mkFlecha(B.salida + off, 0, B.etSalida, pts));
        }
    }
    const double Hl = retY + 24;
    r.L = xr;
    r.R = xn;
    r.H = Hl;
    r.salida = 0;
    r.etSalida = "No";
    r.ptsSalida = {{Dw / 2, Dh / 2}, {xn, Dh / 2}, {xn, Hl}, {0, Hl}};
    return r;
}

// Repetir ... Hasta que: conector arriba, cuerpo, decision de salida abajo; "No" vuelve al conector.
Bloque bloqueRepetirHasta(const std::string& cond, int linea, const Bloque& B) {
    Bloque r;
    Bloque c = simple(Figura::Tipo::Conector, "", 0);
    r.figs.push_back(c.figs[0]);
    r.entrada = 0;
    Bloque d = simple(Figura::Tipo::Decision, "\xC2\xBF" + cond + "?", linea);
    const double Dw = d.figs[0].w, Dh = d.figs[0].h;
    const double yb = CONN + GAP;
    double yD;
    int off = -1;
    if (!B.vacio()) {
        off = absorber(r, B, 0, yb);
        yD = yb + B.H + GAP;
    } else {
        yD = CONN + GAP;
    }
    Figura df = d.figs[0];
    df.y = yD + Dh / 2;
    const int idD = static_cast<int>(r.figs.size());
    r.figs.push_back(df);
    if (!B.vacio()) {
        r.fl.push_back(mkFlecha(0, B.entrada + off, "", {{0, CONN}, {0, yb}}));
        if (!B.terminal) {
            auto pts = trasl(B.ptsSalida, 0, yb);
            pts.push_back({0, yD});
            r.fl.push_back(mkFlecha(B.salida + off, idD, B.etSalida, pts));
        }
    } else {
        r.fl.push_back(mkFlecha(0, idD, "", {{0, CONN}, {0, yD}}));
    }
    const double xr = std::max({B.L, Dw / 2, CONN / 2}) + 30;
    const double yc = yD + Dh / 2;
    r.fl.push_back(mkFlecha(idD, 0, "No",
                            {{-Dw / 2, yc}, {-xr, yc}, {-xr, CONN / 2}, {-CONN / 2, CONN / 2}}));
    r.L = xr;
    r.R = std::max(B.R, Dw / 2);
    r.H = yD + Dh;
    r.salida = idD;
    r.etSalida = "S\xC3\xAD";
    r.ptsSalida = {{0, r.H}};
    return r;
}

Bloque lista(const std::vector<Nodo>& v);

std::string textoLlamada(const Nodo& n) {
    std::string a = n.nombre + "(" + unir(n.exprs) + ")";
    return n.destino.empty() ? "Llamar " + a : n.destino + " \xE2\x86\x90 " + a;
}

bool pasoNegativo(const Nodo& n) {
    if (n.exprs.size() < 3 || !n.exprs[2]) return false;
    const Expr& e = *n.exprs[2];
    if (e.op == Expr::Op::Num) return e.num < 0;
    return e.op == Expr::Op::Un && e.nombre == "-";
}

Bloque nodo(const Nodo& n) {
    using T = Figura::Tipo;
    const std::string ASIG = " \xE2\x86\x90 ";  // " ← "
    switch (n.clase) {
        case Nodo::Clase::Leer:
            return simple(T::EntradaSalida, "Leer " + n.nombre, n.linea);
        case Nodo::Clase::Escribir:
            return simple(T::EntradaSalida, "Mostrar " + unir(n.exprs), n.linea);
        case Nodo::Clase::Asignar:
            return simple(T::Proceso, n.nombre + ASIG + ex(n, 0), n.linea);
        case Nodo::Clase::AsignarElemento:
            return simple(T::Proceso, n.nombre + "[" + ex(n, 0) + "]" + ASIG + ex(n, 1), n.linea);
        case Nodo::Clase::CrearLista:
            return simple(T::Proceso, n.nombre + ASIG + "[" + unir(n.exprs) + "]", n.linea);
        case Nodo::Clase::AgregarLista:
            return simple(T::Proceso, "Agregar " + ex(n, 0) + " a " + n.nombre, n.linea);
        case Nodo::Clase::QuitarLista:
            return simple(T::Proceso, "Quitar elemento " + ex(n, 0) + " de " + n.nombre, n.linea);
        case Nodo::Clase::InvertirLista:
            return simple(T::Proceso, "Invertir la lista " + n.nombre, n.linea);
        case Nodo::Clase::Llamar:
            return simple(T::Subproceso, textoLlamada(n), n.linea);
        case Nodo::Clase::Devolver:
            return simple(T::Proceso, n.exprs.empty() ? "Devolver" : "Devolver " + ex(n, 0), n.linea);
        case Nodo::Clase::Detener:
            return simple(T::Fin, "Detener", n.linea, true);
        case Nodo::Clase::DefinirFuncion:
            return Bloque();  // las funciones van en subDiagramas()
        case Nodo::Clase::Si:
            return bloqueSi(ex(n, 0), n.linea, lista(n.cuerpo), lista(n.sino));
        case Nodo::Clase::Mientras:
            return bloqueMientras(ex(n, 0), n.linea, lista(n.cuerpo));
        case Nodo::Clase::RepetirHasta:
            return bloqueRepetirHasta(ex(n, 0), n.linea, lista(n.cuerpo));
        case Nodo::Clase::Para: {
            const std::string i = n.nombre;
            Bloque init = simple(T::Proceso, i + ASIG + ex(n, 0), n.linea);
            std::string inc;
            if (n.exprs.size() < 3) {
                inc = i + ASIG + i + " + 1";
            } else if (n.exprs[2] && n.exprs[2]->op == Expr::Op::Num) {
                double p = n.exprs[2]->num;
                inc = i + ASIG + i + (p < 0 ? " - " : " + ") + numTxt(std::fabs(p));
            } else {
                inc = i + ASIG + i + " + " + exprT(n.exprs[2], 6, true);
            }
            const std::string cmp = pasoNegativo(n) ? " \xE2\x89\xA5 " : " \xE2\x89\xA4 ";
            Bloque cuerpo = secuencia({lista(n.cuerpo), simple(T::Proceso, inc, n.linea)});
            Bloque lazo = bloqueMientras(i + cmp + ex(n, 1), n.linea, cuerpo);
            return secuencia({init, lazo});
        }
        case Nodo::Clase::RepetirVeces: {
            const std::string c = "contador";
            Bloque init = simple(T::Proceso, c + ASIG + "1", n.linea);
            Bloque cuerpo = secuencia({lista(n.cuerpo),
                                       simple(T::Proceso, c + ASIG + c + " + 1", n.linea)});
            Bloque lazo = bloqueMientras(c + " \xE2\x89\xA4 " + ex(n, 0), n.linea, cuerpo);
            return secuencia({init, lazo});
        }
        case Nodo::Clase::Segun: {
            // cadena de decisiones: caso1 ? cuerpo1 : (caso2 ? cuerpo2 : ... : sino)
            const std::string v = ex(n, 0);
            Bloque resto = lista(n.sino);
            for (size_t k = n.casos.size(); k-- > 0;) {
                resto = bloqueSi(v + " = " + exprT(n.casos[k].valor), n.linea,
                                 lista(n.casos[k].cuerpo), resto);
            }
            return resto;
        }
    }
    return Bloque();
}

Bloque lista(const std::vector<Nodo>& v) {
    std::vector<Bloque> bs;
    for (const Nodo& n : v) bs.push_back(nodo(n));
    return secuencia(bs);
}

Diagrama ensamblar(const std::string& textoInicio, const std::vector<Nodo>& cuerpo,
                   const std::string& titulo) {
    Bloque todo = secuencia({simple(Figura::Tipo::Inicio, textoInicio, 0), lista(cuerpo),
                             simple(Figura::Tipo::Fin, "Fin", 0)});
    Diagrama d;
    d.titulo = titulo;
    d.figuras = todo.figs;
    d.flechas = todo.fl;
    // orden estable por figura de origen (las flechas salen en orden de lectura)
    std::stable_sort(d.flechas.begin(), d.flechas.end(),
                     [](const Flecha& a, const Flecha& b) { return a.desde < b.desde; });
    // caja contenedora real
    double minx = 1e18, miny = 1e18, maxx = -1e18, maxy = -1e18;
    for (auto& f : d.figuras) {
        minx = std::min(minx, f.x - f.w / 2); maxx = std::max(maxx, f.x + f.w / 2);
        miny = std::min(miny, f.y - f.h / 2); maxy = std::max(maxy, f.y + f.h / 2);
    }
    for (auto& fl : d.flechas)
        for (auto& p : fl.puntos) {
            minx = std::min(minx, p.first); maxx = std::max(maxx, p.first);
            miny = std::min(miny, p.second); maxy = std::max(maxy, p.second);
        }
    const double cabecera = titulo.empty() ? 0 : 34;
    double ancho = maxx - minx + 2 * MARGEN;
    const double anchoTitulo = cps(titulo) * 9.0 + 2 * MARGEN;
    double extraX = 0;
    if (anchoTitulo > ancho) { extraX = (anchoTitulo - ancho) / 2; ancho = anchoTitulo; }
    const double dx = MARGEN - minx + extraX, dy = MARGEN + cabecera - miny;
    for (auto& f : d.figuras) { f.x += dx; f.y += dy; }
    for (auto& fl : d.flechas)
        for (auto& p : fl.puntos) { p.first += dx; p.second += dy; }
    d.ancho = ancho;
    d.alto = maxy - miny + 2 * MARGEN + cabecera;
    return d;
}

// ---------------------------------------------------------------- SVG
std::string esc(const std::string& s) {
    std::string r;
    for (unsigned char c : s) {
        switch (c) {
            case '&': r += "&amp;"; break;
            case '<': r += "&lt;"; break;
            case '>': r += "&gt;"; break;
            case '"': r += "&quot;"; break;
            case '\'': r += "&apos;"; break;
            default:
                if (c < 0x20 && c != '\t' && c != '\n' && c != '\r') break;  // invalido en XML
                r += static_cast<char>(c);
        }
    }
    return r;
}

std::string n1(double v) {
    char b[48];
    std::snprintf(b, sizeof b, "%.1f", v);
    return b;
}

struct Estilo { const char* relleno; const char* borde; };
Estilo estilo(Figura::Tipo t) {
    switch (t) {
        case Figura::Tipo::Inicio: case Figura::Tipo::Fin: return {"#d5ecd9", "#4a8f5d"};
        case Figura::Tipo::Proceso: return {"#dbeafe", "#3b82c4"};
        case Figura::Tipo::EntradaSalida: return {"#fde9c8", "#d08a2a"};
        case Figura::Tipo::Decision: return {"#fff3b0", "#c9a400"};
        case Figura::Tipo::Subproceso: return {"#e6d9f5", "#8a63c0"};
        case Figura::Tipo::Conector: return {"#e5e7eb", "#6b7280"};
    }
    return {"#ffffff", "#000000"};
}

}  // namespace

Diagrama construirDiagrama(const Programa& p) {
    return ensamblar("Inicio", p.instrucciones, p.titulo);
}

std::vector<Diagrama> subDiagramas(const Programa& p) {
    std::vector<Diagrama> r;
    for (const auto& kv : p.funciones) {
        const Nodo& f = kv.second;
        std::string ps;
        for (size_t i = 0; i < f.params.size(); ++i) ps += (i ? ", " : "") + f.params[i];
        const std::string nombre = f.nombre.empty() ? kv.first : f.nombre;
        r.push_back(ensamblar("Funci\xC3\xB3n " + nombre + "(" + ps + ")", f.cuerpo, nombre));
    }
    return r;
}

std::string diagramaASVG(const Diagrama& d) {
    std::string s;
    s += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    s += "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + n1(d.ancho) + "\" height=\"" +
         n1(d.alto) + "\" viewBox=\"0 0 " + n1(d.ancho) + " " + n1(d.alto) + "\">\n";
    s += "<defs><marker id=\"punta\" viewBox=\"0 0 10 10\" refX=\"9\" refY=\"5\" markerWidth=\"8\" "
         "markerHeight=\"8\" orient=\"auto\"><path d=\"M0,0 L10,5 L0,10 z\" fill=\"#374151\"/>"
         "</marker></defs>\n";
    s += "<rect x=\"0\" y=\"0\" width=\"" + n1(d.ancho) + "\" height=\"" + n1(d.alto) +
         "\" fill=\"#ffffff\"/>\n";
    s += "<g font-family=\"'Segoe UI', Arial, Helvetica, sans-serif\" font-size=\"13\">\n";
    if (!d.titulo.empty())
        s += "<text x=\"" + n1(MARGEN) + "\" y=\"" + n1(MARGEN + 4) +
             "\" font-size=\"17\" font-weight=\"bold\" fill=\"#111827\">" + esc(d.titulo) + "</text>\n";

    // flechas primero (quedan debajo de las figuras)
    for (const Flecha& f : d.flechas) {
        if (f.puntos.size() < 2) continue;
        s += "<polyline fill=\"none\" stroke=\"#374151\" stroke-width=\"1.6\" "
             "stroke-linejoin=\"round\" marker-end=\"url(#punta)\" points=\"";
        for (size_t i = 0; i < f.puntos.size(); ++i)
            s += (i ? " " : "") + n1(f.puntos[i].first) + "," + n1(f.puntos[i].second);
        s += "\"/>\n";
        if (!f.etiqueta.empty()) {
            const Pt a = f.puntos[0], b = f.puntos[1];
            double lx, ly;
            const char* anc;
            if (std::fabs(a.second - b.second) < 1e-6) {  // primer tramo horizontal
                double dir = b.first >= a.first ? 1 : -1;
                lx = a.first + dir * std::min(std::fabs(b.first - a.first) / 2, 24.0);
                ly = a.second - 6;
                anc = "middle";
            } else {                                      // primer tramo vertical
                double dir = b.second >= a.second ? 1 : -1;
                lx = a.first + 7;
                ly = a.second + dir * std::min(std::fabs(b.second - a.second) / 2, 16.0) + 4;
                anc = "start";
            }
            s += "<text x=\"" + n1(lx) + "\" y=\"" + n1(ly) + "\" text-anchor=\"" + anc +
                 "\" font-size=\"12\" font-weight=\"bold\" fill=\"#374151\">" + esc(f.etiqueta) +
                 "</text>\n";
        }
    }

    for (const Figura& f : d.figuras) {
        const Estilo e = estilo(f.tipo);
        const double l = f.x - f.w / 2, r = f.x + f.w / 2, t = f.y - f.h / 2, b = f.y + f.h / 2;
        const std::string attrs = std::string(" fill=\"") + e.relleno + "\" stroke=\"" + e.borde +
                                  "\" stroke-width=\"1.6\"";
        switch (f.tipo) {
            case Figura::Tipo::Inicio: case Figura::Tipo::Fin:
                s += "<rect x=\"" + n1(l) + "\" y=\"" + n1(t) + "\" width=\"" + n1(f.w) +
                     "\" height=\"" + n1(f.h) + "\" rx=\"" + n1(f.h / 2) + "\" ry=\"" +
                     n1(f.h / 2) + "\"" + attrs + "/>\n";
                break;
            case Figura::Tipo::Proceso:
                s += "<rect x=\"" + n1(l) + "\" y=\"" + n1(t) + "\" width=\"" + n1(f.w) +
                     "\" height=\"" + n1(f.h) + "\" rx=\"3\"" + attrs + "/>\n";
                break;
            case Figura::Tipo::Subproceso:
                s += "<rect x=\"" + n1(l) + "\" y=\"" + n1(t) + "\" width=\"" + n1(f.w) +
                     "\" height=\"" + n1(f.h) + "\" rx=\"3\"" + attrs + "/>\n";
                s += "<path d=\"M" + n1(l + 10) + "," + n1(t) + " V" + n1(b) + " M" + n1(r - 10) +
                     "," + n1(t) + " V" + n1(b) + "\" fill=\"none\" stroke=\"" + e.borde +
                     "\" stroke-width=\"1.6\"/>\n";
                break;
            case Figura::Tipo::EntradaSalida: {
                const double k = 18;
                s += "<path d=\"M" + n1(l + k) + "," + n1(t) + " L" + n1(r) + "," + n1(t) + " L" +
                     n1(r - k) + "," + n1(b) + " L" + n1(l) + "," + n1(b) + " Z\"" + attrs + "/>\n";
                break;
            }
            case Figura::Tipo::Decision:
                s += "<polygon points=\"" + n1(f.x) + "," + n1(t) + " " + n1(r) + "," + n1(f.y) +
                     " " + n1(f.x) + "," + n1(b) + " " + n1(l) + "," + n1(f.y) + "\"" + attrs +
                     "/>\n";
                break;
            case Figura::Tipo::Conector:
                s += "<circle cx=\"" + n1(f.x) + "\" cy=\"" + n1(f.y) + "\" r=\"" + n1(f.w / 2) +
                     "\"" + attrs + "/>\n";
                break;
        }
        if (f.tipo == Figura::Tipo::EntradaSalida) {
            // flecha azul en la esquina superior derecha: entra un dato (Leer) o sale un dato (Mostrar)
            const bool entrada = f.texto.compare(0, 4, "Leer") == 0;
            double ax = r - 15, ay = t + 12, bx = r + 6, by = t - 7;
            if (entrada) { std::swap(ax, bx); std::swap(ay, by); }
            const double dx = bx - ax, dy = by - ay, len = std::sqrt(dx * dx + dy * dy), ux = dx / len, uy = dy / len;
            s += "<path fill=\"none\" stroke=\"#3b82f6\" stroke-width=\"2.2\" d=\"M" + n1(ax) + "," + n1(ay) + " L" +
                 n1(bx - ux * 5) + "," + n1(by - uy * 5) + "\"/>\n";
            s += "<path fill=\"#3b82f6\" d=\"M" + n1(bx) + "," + n1(by) + " L" + n1(bx - ux * 9 - uy * 4.5) + "," +
                 n1(by - uy * 9 + ux * 4.5) + " L" + n1(bx - ux * 9 + uy * 4.5) + "," + n1(by - uy * 9 - ux * 4.5) +
                 " z\"/>\n";
        }
        if (f.tipo != Figura::Tipo::Conector) {
            const Medida m = medir(f.tipo, f.texto);
            const double y0 = f.y - (m.lineas.size() - 1) * LINEA_H / 2;
            s += "<text text-anchor=\"middle\" fill=\"#111827\">";
            for (size_t i = 0; i < m.lineas.size(); ++i)
                s += "<tspan x=\"" + n1(f.x) + "\" y=\"" + n1(y0 + i * LINEA_H + 4.5) + "\">" +
                     esc(m.lineas[i]) + "</tspan>";
            s += "</text>\n";
        }
    }
    s += "</g>\n</svg>\n";
    return s;
}

}  // namespace alglen
