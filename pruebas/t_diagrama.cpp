// Pruebas del generador de diagramas (construyen Programas a mano; no usan el parser)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>

#include "../motor/diagrama.h"
#include "mini.h"

using namespace alglen;

namespace {

using T = Figura::Tipo;

ExprPtr num(double v) { auto e = std::make_shared<Expr>(); e->op = Expr::Op::Num; e->num = v; return e; }
ExprPtr txt(const std::string& s) { auto e = std::make_shared<Expr>(); e->op = Expr::Op::Txt; e->txt = s; return e; }
ExprPtr var(const std::string& n) { auto e = std::make_shared<Expr>(); e->op = Expr::Op::Var; e->nombre = n; return e; }
ExprPtr bin(const std::string& op, ExprPtr a, ExprPtr b) {
    auto e = std::make_shared<Expr>(); e->op = Expr::Op::Bin; e->nombre = op; e->args = {a, b}; return e;
}

Nodo nodo(Nodo::Clase c, int linea) { Nodo n; n.clase = c; n.linea = linea; return n; }
Nodo leer(const std::string& v, int l) { Nodo n = nodo(Nodo::Clase::Leer, l); n.nombre = v; return n; }
Nodo escribir(std::vector<ExprPtr> e, int l) { Nodo n = nodo(Nodo::Clase::Escribir, l); n.exprs = e; return n; }
Nodo asignar(const std::string& v, ExprPtr e, int l) {
    Nodo n = nodo(Nodo::Clase::Asignar, l); n.nombre = v; n.exprs = {e}; return n;
}
Nodo si(ExprPtr c, std::vector<Nodo> a, std::vector<Nodo> b, int l) {
    Nodo n = nodo(Nodo::Clase::Si, l); n.exprs = {c}; n.cuerpo = a; n.sino = b; return n;
}
Nodo mientras(ExprPtr c, std::vector<Nodo> cu, int l) {
    Nodo n = nodo(Nodo::Clase::Mientras, l); n.exprs = {c}; n.cuerpo = cu; return n;
}
Nodo para(const std::string& i, ExprPtr a, ExprPtr b, std::vector<Nodo> cu, int l) {
    Nodo n = nodo(Nodo::Clase::Para, l); n.nombre = i; n.exprs = {a, b}; n.cuerpo = cu; return n;
}

Programa progLineal() {
    Programa p;
    p.instrucciones = {leer("x", 1), asignar("y", bin("+", var("x"), num(1)), 2),
                       escribir({txt("Listo"), var("y")}, 3)};
    return p;
}

Programa progSi() {
    Programa p;
    p.instrucciones = {leer("n", 1),
                       si(bin(">=", var("n"), num(5)), {escribir({txt("Aprobado")}, 3)},
                          {escribir({txt("Reprobado")}, 5)}, 2),
                       escribir({txt("Fin")}, 6)};
    return p;
}

Programa progPromedio() {
    Programa p;
    p.titulo = "Algoritmo: promedio de notas";
    Nodo pide = leer("cantidad", 2);
    pide.exprs = {txt("¿Cuántas notas?")};
    Nodo pn = leer("nota", 5);
    pn.exprs = {txt("Nota:")};
    p.instrucciones = {
        pide,
        asignar("suma", num(0), 3),
        para("i", num(1), var("cantidad"),
             {pn, asignar("suma", bin("+", var("suma"), var("nota")), 6)}, 4),
        asignar("promedio", bin("/", var("suma"), var("cantidad")), 7),
        si(bin(">=", var("promedio"), num(5)), {escribir({txt("Aprobado")}, 8)},
           {escribir({txt("Reprobado")}, 9)}, 8),
        escribir({txt("El promedio es"), var("promedio")}, 10)};
    return p;
}

Programa progAnidado() {
    Programa p;
    p.instrucciones = {
        leer("n", 1),
        si(bin(">", var("n"), num(0)),
           {para("i", num(1), var("n"),
                 {si(bin("==", bin("%", var("i"), num(2)), num(0)), {escribir({var("i")}, 5)}, {}, 4),
                  mientras(bin("<", var("n"), num(100)), {asignar("n", bin("*", var("n"), num(2)), 7)}, 6)},
                 3)},
           {escribir({txt("no positivo")}, 9)}, 2),
        escribir({txt("fin")}, 10)};
    return p;
}

Programa progTodo() {
    Programa p;
    Nodo rh = nodo(Nodo::Clase::RepetirHasta, 3);
    rh.exprs = {bin("==", var("a"), num(0))};
    rh.cuerpo = {asignar("a", bin("-", var("a"), num(1)), 4)};
    Nodo rv = nodo(Nodo::Clase::RepetirVeces, 5);
    rv.exprs = {num(3)};
    rv.cuerpo = {escribir({txt("hola")}, 6)};
    Nodo sg = nodo(Nodo::Clase::Segun, 7);
    sg.exprs = {var("op")};
    sg.casos = {{num(1), {escribir({txt("uno")}, 9)}}, {num(2), {escribir({txt("dos")}, 11)}}};
    sg.sino = {escribir({txt("otro")}, 13)};
    Nodo ll = nodo(Nodo::Clase::Llamar, 14);
    ll.nombre = "doble";
    ll.exprs = {num(4)};
    ll.destino = "r";
    Nodo lista = nodo(Nodo::Clase::CrearLista, 15);
    lista.nombre = "L";
    lista.exprs = {num(1), num(2)};
    Nodo mv = mientras(bin("<", var("a"), num(3)), {}, 16);  // cuerpo vacio
    p.instrucciones = {leer("a", 1), asignar("b", num(2), 2), rh, rv, sg, ll, lista, mv,
                       si(bin("<", var("a"), num(0)), {}, {}, 17)};  // ramas vacias
    return p;
}

Programa progDetener() {
    Programa p;
    Nodo det = nodo(Nodo::Clase::Detener, 3);
    p.instrucciones = {leer("a", 1),
                       si(bin("<", var("a"), num(0)), {escribir({txt("neg")}, 3), det}, {}, 2),
                       escribir({txt("ok")}, 5)};
    return p;
}

std::vector<Programa> todosLosProgramas() {
    Programa vacio;
    return {vacio, progLineal(), progSi(), progPromedio(), progAnidado(), progTodo(), progDetener()};
}

int contar(const Diagrama& d, T t) {
    int n = 0;
    for (auto& f : d.figuras) if (f.tipo == t) ++n;
    return n;
}

bool contiene(const std::string& s, const std::string& sub) { return s.find(sub) != std::string::npos; }
int ocurrencias(const std::string& s, const std::string& sub) {
    int n = 0;
    for (size_t p = s.find(sub); p != std::string::npos; p = s.find(sub, p + 1)) ++n;
    return n;
}

bool solapan(const Figura& a, const Figura& b) {
    const double e = 0.01;
    return std::fabs(a.x - b.x) < (a.w + b.w) / 2 - e && std::fabs(a.y - b.y) < (a.h + b.h) / 2 - e;
}

int solapes(const Diagrama& d) {
    int n = 0;
    for (size_t i = 0; i < d.figuras.size(); ++i)
        for (size_t j = i + 1; j < d.figuras.size(); ++j)
            if (solapan(d.figuras[i], d.figuras[j])) ++n;
    return n;
}

// el punto esta sobre el borde de la caja de la figura
bool enBorde(const Figura& f, std::pair<double, double> p) {
    const double e = 0.6;
    const double l = f.x - f.w / 2, r = f.x + f.w / 2, t = f.y - f.h / 2, b = f.y + f.h / 2;
    if (p.first < l - e || p.first > r + e || p.second < t - e || p.second > b + e) return false;
    return std::fabs(p.first - l) < e || std::fabs(p.first - r) < e ||
           std::fabs(p.second - t) < e || std::fabs(p.second - b) < e;
}

bool flechasValidas(const Diagrama& d) {
    const int n = static_cast<int>(d.figuras.size());
    for (auto& f : d.flechas) {
        if (f.desde < 0 || f.desde >= n || f.hasta < 0 || f.hasta >= n) return false;
        if (f.puntos.size() < 2) return false;
        for (size_t i = 1; i < f.puntos.size(); ++i) {
            const bool h = std::fabs(f.puntos[i].second - f.puntos[i - 1].second) < 1e-6;
            const bool v = std::fabs(f.puntos[i].first - f.puntos[i - 1].first) < 1e-6;
            if (!h && !v) return false;  // ortogonal
            if (h && v) return false;    // tramo de longitud cero
        }
        if (!enBorde(d.figuras[f.desde], f.puntos.front())) return false;
        if (!enBorde(d.figuras[f.hasta], f.puntos.back())) return false;
    }
    return true;
}

}  // namespace

PRUEBA("diagrama: programa lineal => Inicio + N figuras + Fin y N+1 flechas") {
    Diagrama d = construirDiagrama(progLineal());
    ESPERAR_IGUAL(d.figuras.size(), static_cast<size_t>(5));
    ESPERAR_IGUAL(d.flechas.size(), static_cast<size_t>(4));
    ESPERAR(d.figuras.front().tipo == T::Inicio);
    ESPERAR(d.figuras.back().tipo == T::Fin);
    ESPERAR(d.figuras[1].tipo == T::EntradaSalida);
    ESPERAR(d.figuras[2].tipo == T::Proceso);
    ESPERAR(d.figuras[3].tipo == T::EntradaSalida);
    for (size_t i = 0; i < d.flechas.size(); ++i) {
        ESPERAR_IGUAL(d.flechas[i].desde, static_cast<int>(i));
        ESPERAR_IGUAL(d.flechas[i].hasta, static_cast<int>(i) + 1);
        ESPERAR(d.flechas[i].etiqueta.empty());
    }
}

PRUEBA("diagrama: programa vacio => Inicio y Fin unidos") {
    Diagrama d = construirDiagrama(Programa());
    ESPERAR_IGUAL(d.figuras.size(), static_cast<size_t>(2));
    ESPERAR(d.figuras[0].tipo == T::Inicio);
    ESPERAR(d.figuras[1].tipo == T::Fin);
    ESPERAR_IGUAL(d.flechas.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(d.flechas[0].desde, 0);
    ESPERAR_IGUAL(d.flechas[0].hasta, 1);
    ESPERAR(flechasValidas(d));
    ESPERAR(d.ancho > 0 && d.alto > 0);
}

PRUEBA("diagrama: Si/Si no => una Decision con salidas Si y No que reconvergen") {
    Diagrama d = construirDiagrama(progSi());
    ESPERAR_IGUAL(contar(d, T::Decision), 1);
    ESPERAR_IGUAL(contar(d, T::Conector), 1);
    int dec = -1, conn = -1;
    for (size_t i = 0; i < d.figuras.size(); ++i) {
        if (d.figuras[i].tipo == T::Decision) dec = static_cast<int>(i);
        if (d.figuras[i].tipo == T::Conector) conn = static_cast<int>(i);
    }
    int salidas = 0, siN = 0, noN = 0, aConn = 0;
    int idxSi = -1, idxNo = -1;
    for (size_t k = 0; k < d.flechas.size(); ++k) {
        const Flecha& f = d.flechas[k];
        if (f.desde == dec) {
            ++salidas;
            if (f.etiqueta == "S\xC3\xAD") { ++siN; idxSi = static_cast<int>(k); }
            if (f.etiqueta == "No") { ++noN; idxNo = static_cast<int>(k); }
        }
        if (f.hasta == conn) ++aConn;
    }
    ESPERAR_IGUAL(salidas, 2);
    ESPERAR_IGUAL(siN, 1);
    ESPERAR_IGUAL(noN, 1);
    ESPERAR_IGUAL(aConn, 2);  // ambas ramas reconvergen en el conector
    // ramas lado a lado: "Si" a la izquierda y "No" a la derecha
    const Figura& fSi = d.figuras[d.flechas[idxSi].hasta];
    const Figura& fNo = d.figuras[d.flechas[idxNo].hasta];
    ESPERAR(fSi.x < d.figuras[dec].x);
    ESPERAR(fNo.x > d.figuras[dec].x);
    ESPERAR(std::fabs(fSi.y - fNo.y) < 0.01);
    // el conector sale hacia el siguiente elemento
    bool sale = false;
    for (auto& f : d.flechas) if (f.desde == conn) sale = true;
    ESPERAR(sale);
    ESPERAR(flechasValidas(d));
}

PRUEBA("diagrama: Si sin 'si no' => la rama No va directa al conector") {
    Programa p;
    p.instrucciones = {si(bin(">", var("a"), num(1)), {escribir({txt("x")}, 2)}, {}, 1)};
    Diagrama d = construirDiagrama(p);
    ESPERAR_IGUAL(contar(d, T::Decision), 1);
    ESPERAR_IGUAL(contar(d, T::Conector), 1);
    int conn = -1, dec = -1;
    for (size_t i = 0; i < d.figuras.size(); ++i) {
        if (d.figuras[i].tipo == T::Conector) conn = static_cast<int>(i);
        if (d.figuras[i].tipo == T::Decision) dec = static_cast<int>(i);
    }
    bool noDirecto = false;
    for (auto& f : d.flechas) if (f.desde == dec && f.hasta == conn && f.etiqueta == "No") noDirecto = true;
    ESPERAR(noDirecto);
    ESPERAR(flechasValidas(d));
    ESPERAR_IGUAL(solapes(d), 0);
}

PRUEBA("diagrama: Mientras => existe flecha de retorno hacia la decision") {
    Programa p;
    p.instrucciones = {mientras(bin("<", var("a"), num(10)),
                                {asignar("a", bin("+", var("a"), num(1)), 2)}, 1),
                       escribir({var("a")}, 3)};
    Diagrama d = construirDiagrama(p);
    int dec = -1;
    for (size_t i = 0; i < d.figuras.size(); ++i)
        if (d.figuras[i].tipo == T::Decision) dec = static_cast<int>(i);
    ESPERAR(dec > 0);
    int retornos = 0, entradas = 0, salidas = 0;
    for (auto& f : d.flechas) {
        if (f.hasta == dec) {
            ++entradas;
            if (f.desde > dec) {
                ++retornos;
                // sube: el ultimo punto esta por encima del primero
                ESPERAR(f.puntos.back().second < f.puntos.front().second);
            }
        }
        if (f.desde == dec) ++salidas;
    }
    ESPERAR_IGUAL(retornos, 1);
    ESPERAR_IGUAL(entradas, 2);  // entrada normal + retorno
    ESPERAR_IGUAL(salidas, 2);   // "Si" (cuerpo) y "No" (salida)
    ESPERAR_IGUAL(solapes(d), 0);
    ESPERAR(flechasValidas(d));
}

PRUEBA("diagrama: Para dentro de Si (anidado)") {
    Diagrama d = construirDiagrama(progAnidado());
    // Decisiones: Si, Para, Si interno, Mientras
    ESPERAR_IGUAL(contar(d, T::Decision), 4);
    ESPERAR_IGUAL(contar(d, T::Conector), 2);  // dos Si reconvergen
    ESPERAR(flechasValidas(d));
    ESPERAR_IGUAL(solapes(d), 0);
    // la figura de inicializacion del Para ("i <- 1") existe
    bool init = false;
    for (auto& f : d.figuras) if (f.texto == "i \xE2\x86\x90 1") init = true;
    ESPERAR(init);
}

PRUEBA("diagrama: ninguna pareja de figuras se solapa (varios programas)") {
    for (const Programa& p : todosLosProgramas()) {
        Diagrama d = construirDiagrama(p);
        ESPERAR_IGUAL(solapes(d), 0);
        ESPERAR_IGUAL(d.figuras.front().tipo, T::Inicio);
        ESPERAR_IGUAL(d.figuras.back().tipo, T::Fin);
    }
}

PRUEBA("diagrama: flechas con indices validos, ortogonales y tocando los bordes") {
    for (const Programa& p : todosLosProgramas()) {
        Diagrama d = construirDiagrama(p);
        ESPERAR(flechasValidas(d));
    }
}

PRUEBA("diagrama: todo queda dentro de ancho x alto") {
    for (const Programa& p : todosLosProgramas()) {
        Diagrama d = construirDiagrama(p);
        for (auto& f : d.figuras) {
            ESPERAR(f.x - f.w / 2 >= 0 && f.x + f.w / 2 <= d.ancho);
            ESPERAR(f.y - f.h / 2 >= 0 && f.y + f.h / 2 <= d.alto);
        }
        for (auto& fl : d.flechas)
            for (auto& q : fl.puntos) {
                ESPERAR(q.first >= 0 && q.first <= d.ancho);
                ESPERAR(q.second >= 0 && q.second <= d.alto);
            }
    }
}

PRUEBA("diagrama: Figura.linea apunta a la linea fuente") {
    Diagrama d = construirDiagrama(progSi());
    ESPERAR_IGUAL(d.figuras[0].linea, 0);                 // Inicio
    ESPERAR_IGUAL(d.figuras[1].linea, 1);                 // Leer n
    ESPERAR_IGUAL(d.figuras[2].linea, 2);                 // decision
    ESPERAR_IGUAL(d.figuras[2].tipo, T::Decision);
    ESPERAR_IGUAL(d.figuras[3].linea, 3);                 // rama Si
    ESPERAR_IGUAL(d.figuras[4].linea, 5);                 // rama No
    ESPERAR_IGUAL(d.figuras[5].linea, 0);                 // conector
    ESPERAR_IGUAL(d.figuras[6].linea, 6);                 // despues del Si
    ESPERAR_IGUAL(d.figuras.back().linea, 0);             // Fin
    Diagrama a = construirDiagrama(progAnidado());
    for (auto& f : a.figuras) {
        if (f.tipo == T::Inicio || f.tipo == T::Fin || f.tipo == T::Conector) ESPERAR_IGUAL(f.linea, 0);
        else ESPERAR(f.linea >= 1 && f.linea <= 10);
    }
}

PRUEBA("diagrama: formato del texto de las figuras") {
    Diagrama d = construirDiagrama(progPromedio());
    auto hay = [&](const std::string& s, T t) {
        for (auto& f : d.figuras) if (f.texto == s && f.tipo == t) return true;
        return false;
    };
    ESPERAR(hay("Leer cantidad", T::EntradaSalida));
    ESPERAR(hay("Leer nota", T::EntradaSalida));
    ESPERAR(hay("suma \xE2\x86\x90 0", T::Proceso));
    ESPERAR(hay("suma \xE2\x86\x90 suma + nota", T::Proceso));
    ESPERAR(hay("promedio \xE2\x86\x90 suma \xC3\xB7 cantidad", T::Proceso));
    ESPERAR(hay("i \xE2\x86\x90 1", T::Proceso));
    ESPERAR(hay("i \xE2\x86\x90 i + 1", T::Proceso));
    ESPERAR(hay("\xC2\xBF" "i \xE2\x89\xA4 cantidad?", T::Decision));
    ESPERAR(hay("\xC2\xBF" "promedio \xE2\x89\xA5 5?", T::Decision));
    ESPERAR(hay("Mostrar \"Aprobado\"", T::EntradaSalida));
    ESPERAR(hay("Mostrar \"El promedio es\", promedio", T::EntradaSalida));
    ESPERAR_IGUAL(d.titulo, std::string("Algoritmo: promedio de notas"));
}

PRUEBA("diagrama: parentesis solo cuando hacen falta en las expresiones") {
    Programa p;
    p.instrucciones = {
        asignar("a", bin("*", bin("+", var("x"), num(1)), var("y")), 1),
        asignar("b", bin("-", var("x"), bin("-", var("y"), num(2))), 2),
        asignar("c", bin("+", var("x"), bin("*", var("y"), num(2.5))), 3)};
    Diagrama d = construirDiagrama(p);
    ESPERAR_IGUAL(d.figuras[1].texto, std::string("a \xE2\x86\x90 (x + 1) \xC3\x97 y"));
    ESPERAR_IGUAL(d.figuras[2].texto, std::string("b \xE2\x86\x90 x - (y - 2)"));
    ESPERAR_IGUAL(d.figuras[3].texto, std::string("c \xE2\x86\x90 x + y \xC3\x97 2.5"));
}

PRUEBA("diagrama: RepetirHasta, RepetirVeces, Segun, Llamar y bucle vacio") {
    Diagrama d = construirDiagrama(progTodo());
    // Decisiones: RepetirHasta(1) + RepetirVeces(1) + Segun(2) + Mientras vacio(1) + Si vacio(1)
    ESPERAR_IGUAL(contar(d, T::Decision), 6);
    ESPERAR_IGUAL(contar(d, T::Subproceso), 1);
    bool llamada = false;
    for (auto& f : d.figuras) if (f.tipo == T::Subproceso && f.texto == "r \xE2\x86\x90 doble(4)") llamada = true;
    ESPERAR(llamada);
    // RepetirHasta: la decision esta DESPUES de su cuerpo y "No" vuelve hacia arriba
    int dRH = -1, cuerpoRH = -1;
    for (size_t i = 0; i < d.figuras.size(); ++i) {
        if (d.figuras[i].texto == "\xC2\xBF" "a = 0?") dRH = static_cast<int>(i);
        if (d.figuras[i].texto == "a \xE2\x86\x90 a - 1") cuerpoRH = static_cast<int>(i);
    }
    ESPERAR(dRH > 0 && cuerpoRH > 0);
    ESPERAR(d.figuras[dRH].y > d.figuras[cuerpoRH].y);
    bool vuelve = false;
    for (auto& f : d.flechas)
        if (f.desde == dRH && f.etiqueta == "No" && f.puntos.back().second < f.puntos.front().second)
            vuelve = true;
    ESPERAR(vuelve);
    // Segun: cadena "a = 1" -> "a = 2"
    bool c1 = false, c2 = false;
    for (auto& f : d.figuras) {
        if (f.texto == "\xC2\xBF" "op = 1?") c1 = true;
        if (f.texto == "\xC2\xBF" "op = 2?") c2 = true;
    }
    ESPERAR(c1 && c2);
    ESPERAR_IGUAL(solapes(d), 0);
    ESPERAR(flechasValidas(d));
}

PRUEBA("diagrama: Detener termina la rama (sin flecha de salida) y Fin sigue al final") {
    Diagrama d = construirDiagrama(progDetener());
    int det = -1;
    for (size_t i = 0; i < d.figuras.size(); ++i)
        if (d.figuras[i].tipo == T::Fin && d.figuras[i].texto == "Detener") det = static_cast<int>(i);
    ESPERAR(det > 0);
    for (auto& f : d.flechas) ESPERAR(f.desde != det);
    ESPERAR(d.figuras.back().tipo == T::Fin);
    ESPERAR(d.figuras.back().texto == "Fin");
    ESPERAR(flechasValidas(d));
    ESPERAR_IGUAL(solapes(d), 0);
}

PRUEBA("diagrama: textos largos se ajustan y las figuras crecen") {
    Programa p;
    std::string largo;
    for (int i = 0; i < 40; ++i) largo += "palabra" + std::to_string(i) + " ";
    p.instrucciones = {escribir({txt("corto")}, 1), escribir({txt(largo)}, 2),
                       asignar("x", txt("supercalifragilisticoespialidosoextraordinario_sinespacios_nunca_termina"), 3)};
    Diagrama d = construirDiagrama(p);
    ESPERAR(d.figuras[2].h > d.figuras[1].h);
    ESPERAR(d.figuras[2].h <= 100);   // truncado a 4 lineas
    ESPERAR(d.figuras[3].w < 400);
    ESPERAR_IGUAL(solapes(d), 0);
    std::string svg = diagramaASVG(d);
    ESPERAR(contiene(svg, "\xE2\x80\xA6"));  // elipsis de truncado
}

PRUEBA("diagrama: SVG contiene <svg, un <polygon> por decision y el texto Si") {
    for (const Programa& p : todosLosProgramas()) {
        Diagrama d = construirDiagrama(p);
        std::string svg = diagramaASVG(d);
        ESPERAR(contiene(svg, "<svg"));
        ESPERAR(contiene(svg, "</svg>"));
        ESPERAR_IGUAL(ocurrencias(svg, "<polygon"), contar(d, T::Decision));
        ESPERAR(contiene(svg, "xmlns=\"http://www.w3.org/2000/svg\""));
        ESPERAR(contiene(svg, "sans-serif"));
        ESPERAR(contiene(svg, "fill=\"#ffffff\""));
    }
    std::string svg = diagramaASVG(construirDiagrama(progSi()));
    ESPERAR(contiene(svg, ">S\xC3\xAD</text>"));
    ESPERAR(contiene(svg, ">No</text>"));
    ESPERAR(contiene(svg, "marker-end"));
    ESPERAR(contiene(svg, "<circle"));  // conector
}

PRUEBA("diagrama: SVG escapa XML y conserva tildes y enie") {
    Programa p;
    p.titulo = "Ni\xC3\xB1" "o & <ni\xC3\xB1" "a>";
    p.instrucciones = {escribir({txt("a<b & \"c\" \xC3\xB1 \xC3\xA1")}, 1),
                       asignar("t", bin("&", txt("x"), txt("y")), 2)};
    std::string svg = diagramaASVG(construirDiagrama(p));
    ESPERAR(contiene(svg, "&amp;"));
    ESPERAR(contiene(svg, "&lt;"));
    ESPERAR(contiene(svg, "&quot;"));
    ESPERAR(contiene(svg, "\xC3\xB1"));
    ESPERAR(contiene(svg, "\xC3\xA1"));
    ESPERAR(contiene(svg, "encoding=\"UTF-8\""));
    // no hay '&' sin escapar: todo & va seguido de amp; lt; gt; quot; o apos;
    for (size_t pos = svg.find('&'); pos != std::string::npos; pos = svg.find('&', pos + 1)) {
        const std::string r = svg.substr(pos, 6);
        ESPERAR(r.rfind("&amp;", 0) == 0 || r.rfind("&lt;", 0) == 0 || r.rfind("&gt;", 0) == 0 ||
                r.rfind("&quot;", 0) == 0 || r.rfind("&apos;", 0) == 0);
    }
    // no hay '<' sin escapar dentro de texto: el texto de usuario no genera etiquetas extra
    ESPERAR(!contiene(svg, "<ni"));
    ESPERAR(!contiene(svg, "<b "));
}

PRUEBA("diagrama: subDiagramas devuelve uno por funcion") {
    Programa p = progLineal();
    Nodo f1 = nodo(Nodo::Clase::DefinirFuncion, 10);
    f1.nombre = "doble";
    f1.params = {"n"};
    Nodo dev = nodo(Nodo::Clase::Devolver, 11);
    dev.exprs = {bin("*", var("n"), num(2))};
    f1.cuerpo = {dev};
    Nodo f2 = nodo(Nodo::Clase::DefinirFuncion, 12);
    f2.nombre = "saluda";
    f2.cuerpo = {escribir({txt("hola")}, 13)};
    p.funciones["doble"] = f1;
    p.funciones["saluda"] = f2;
    auto subs = subDiagramas(p);
    ESPERAR_IGUAL(subs.size(), static_cast<size_t>(2));
    ESPERAR_IGUAL(subs[0].titulo, std::string("doble"));
    ESPERAR_IGUAL(subs[1].titulo, std::string("saluda"));
    for (auto& s : subs) {
        ESPERAR(s.figuras.front().tipo == T::Inicio);
        ESPERAR(s.figuras.back().tipo == T::Fin);
        ESPERAR(flechasValidas(s));
        ESPERAR_IGUAL(solapes(s), 0);
    }
    ESPERAR_IGUAL(subs[0].figuras.size(), static_cast<size_t>(3));
    ESPERAR_IGUAL(subs[0].figuras[1].texto, std::string("Devolver n \xC3\x97 2"));
    ESPERAR_IGUAL(subs[0].figuras[1].linea, 11);
    ESPERAR(contiene(subs[0].figuras[0].texto, "doble(n)"));
    // el diagrama principal no incluye las funciones
    ESPERAR_IGUAL(construirDiagrama(p).figuras.size(), static_cast<size_t>(5));
    ESPERAR_IGUAL(subDiagramas(Programa()).size(), static_cast<size_t>(0));
}

PRUEBA("diagrama: ejemplo promedio de notas => build/ejemplo_diagrama.svg") {
    Diagrama d = construirDiagrama(progPromedio());
    ESPERAR_IGUAL(contar(d, T::Decision), 2);
    ESPERAR(flechasValidas(d));
    ESPERAR_IGUAL(solapes(d), 0);
    std::string svg = diagramaASVG(d);
    std::ofstream f("build/ejemplo_diagrama.svg", std::ios::binary);
    if (f) f << svg;  // si se ejecuta desde otra carpeta simplemente no se escribe
    ESPERAR(contiene(svg, "promedio"));
    Diagrama a = construirDiagrama(progAnidado());
    std::ofstream g("build/ejemplo_diagrama_anidado.svg", std::ios::binary);
    if (g) g << diagramaASVG(a);
    Diagrama t = construirDiagrama(progTodo());
    std::ofstream h("build/ejemplo_diagrama_todo.svg", std::ios::binary);
    if (h) h << diagramaASVG(t);
}

PRUEBA("diagrama: texto enorme en una figura se recorta en tiempo lineal") {
    Programa p;
    p.instrucciones.push_back(escribir({txt(std::string(1000000, 'a'))}, 1));
    std::string palabras;
    for (int i = 0; i < 100000; ++i) palabras += "palabra ";
    p.instrucciones.push_back(escribir({txt(palabras)}, 2));
    auto t0 = std::chrono::steady_clock::now();
    Diagrama d = construirDiagrama(p);
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    ESPERAR(s < 0.5);
    ESPERAR_IGUAL(d.figuras.size(), static_cast<size_t>(4));
    for (const Figura& f : d.figuras) ESPERAR(f.w < 400 && f.h < 200);
    ESPERAR(flechasValidas(d));
}

PRUEBA("diagrama: anidamiento y expresiones en el limite del parser no revientan") {
    // cadena Si / Si no, si de 300 niveles (el maximo que admite el parser)
    Nodo cadena = si(bin("==", var("x"), num(0)), {escribir({num(0)}, 1)}, {}, 1);
    Nodo* ult = &cadena;
    for (int i = 1; i < 300; ++i) {
        ult->sino.push_back(si(bin("==", var("x"), num(i)), {escribir({num(i)}, i + 1)}, {}, i + 1));
        ult = &ult->sino[0];
    }
    Programa p;
    p.instrucciones.push_back(cadena);
    // expresion plana de 300 sumas
    ExprPtr e = num(1);
    for (int i = 0; i < 300; ++i) e = bin("+", e, num(1));
    p.instrucciones.push_back(asignar("y", e, 400));
    Diagrama d = construirDiagrama(p);
    ESPERAR(d.figuras.size() > 300);
    ESPERAR(flechasValidas(d));
    ESPERAR(!diagramaASVG(d).empty());
}
