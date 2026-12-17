// Pruebas del analizador (Task 2)
#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "../motor/ast.h"
#include "../motor/catalogo.h"
#include "../motor/diagnostico.h"
#include "../motor/parser.h"
#include "mini.h"

// Variante de ESPERAR_IGUAL que muestra los valores cuando son texto
namespace {
inline void mostrarVal(const char* et, const std::string& s) { std::printf("      %s: %s\n", et, s.c_str()); }
template <class T> inline void mostrarVal(const char*, const T&) {}
}  // namespace
#undef ESPERAR_IGUAL
#define ESPERAR_IGUAL(a, b) \
    do { auto&& _a = (a); auto&& _b = (b); if (!(_a == _b)) { ++mini::fallos(); \
        std::printf("    FALLO %s:%d: %s == %s\n", __FILE__, __LINE__, #a, #b); \
        mostrarVal("obtenido", _a); mostrarVal("esperado", _b); } } while (0)

using namespace alglen;

namespace {

// ------------------------------------------------------------------ volcado del AST
std::string num(double d) {
    char b[64];
    std::snprintf(b, sizeof b, "%g", d);
    return b;
}

std::string vx(const ExprPtr& e) {
    if (!e) return "<null>";
    switch (e->op) {
        case Expr::Op::Num: return num(e->num);
        case Expr::Op::Txt: return "\"" + e->txt + "\"";
        case Expr::Op::Log: return e->log ? "V" : "F";
        case Expr::Op::Var: return e->nombre;
        case Expr::Op::Bin: return "(" + e->nombre + " " + vx(e->args[0]) + " " + vx(e->args[1]) + ")";
        case Expr::Op::Un: return "(" + e->nombre + " " + vx(e->args[0]) + ")";
        case Expr::Op::Llamada: {
            std::string s = e->nombre + "(";
            for (size_t i = 0; i < e->args.size(); ++i) s += (i ? "," : "") + vx(e->args[i]);
            return s + ")";
        }
        case Expr::Op::Elemento: return "elem(" + vx(e->args[0]) + "," + vx(e->args[1]) + ")";
        case Expr::Op::Longitud: return "len(" + vx(e->args[0]) + ")";
    }
    return "?";
}

const char* nombreClase(Nodo::Clase c) {
    static const char* n[] = {"Leer", "Escribir", "Asignar", "AsignarElemento", "Si", "Mientras", "RepetirVeces",
                              "Para", "RepetirHasta", "Segun", "CrearLista", "AgregarLista", "QuitarLista",
                              "DefinirFuncion", "Llamar", "Devolver", "Detener", "InvertirLista"};
    return n[static_cast<int>(c)];
}

std::string vn(const Nodo& n);
std::string vlista(const std::vector<Nodo>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? " | " : "") + vn(v[i]);
    return s;
}

std::string vn(const Nodo& n) {
    std::string s = nombreClase(n.clase);
    if (!n.nombre.empty()) s += " " + n.nombre;
    if (!n.destino.empty()) s += " ->" + n.destino;
    if (!n.params.empty()) {
        s += " params(";
        for (size_t i = 0; i < n.params.size(); ++i) s += (i ? "," : "") + n.params[i];
        s += ")";
    }
    if (!n.exprs.empty()) {
        s += " [";
        for (size_t i = 0; i < n.exprs.size(); ++i) s += (i ? "; " : "") + vx(n.exprs[i]);
        s += "]";
    }
    if (!n.cuerpo.empty()) s += " {" + vlista(n.cuerpo) + "}";
    if (!n.sino.empty()) s += " sino{" + vlista(n.sino) + "}";
    if (!n.casos.empty()) {
        s += " casos[";
        for (size_t i = 0; i < n.casos.size(); ++i)
            s += (i ? "; " : "") + vx(n.casos[i].valor) + ":{" + vlista(n.casos[i].cuerpo) + "}";
        s += "]";
    }
    return s;
}

std::string vp(const Programa& p) {
    std::string s;
    for (size_t i = 0; i < p.instrucciones.size(); ++i) s += (i ? "\n" : "") + vn(p.instrucciones[i]);
    for (const auto& f : p.funciones) s += "\nfn " + vn(f.second);
    return s;
}

struct R {
    Programa prog;
    std::vector<Diagnostico> diag;
    int errores() const {
        int n = 0;
        for (const auto& d : diag)
            if (d.esError) ++n;
        return n;
    }
    std::string dump() const { return vp(prog); }
};

R analizar(const std::string& fuente) {
    R r;
    r.prog = parsear(fuente, r.diag);
    return r;
}

std::string d1(const std::string& fuente) {  // volcado de un programa que no debe tener errores
    R r = analizar(fuente);
    if (r.errores()) return "ERROR: " + r.diag[0].mensaje;
    return r.dump();
}

std::string e1(const std::string& expr) {  // volcado de la expresion de "Calcular r como EXPR"
    R r = analizar("Calcular r como " + expr);
    if (r.errores()) return "ERROR: " + r.diag[0].mensaje;
    if (r.prog.instrucciones.size() != 1 || r.prog.instrucciones[0].exprs.empty()) return "FORMA?";
    return vx(r.prog.instrucciones[0].exprs[0]);
}

std::string contexto(const std::string& id, const std::string& ej) {
    if (id == "sino_linea" || id == "sino_bloque" || id == "sino_si" || id == "sino_palabra" ||
        id == "de_lo_contrario" || id == "en_caso_contrario")
        return "Si x > 1, mostrar 1\n" + ej;
    if (id == "segun_caso" || id == "cuando_caso" || id == "caso" || id == "segun_otro" || id == "por_defecto")
        return "Según x:\n    " + ej;
    if (id == "repetir_bloque") return ej + "\n    Mostrar 1\nHasta que verdadero";
    if (id == "hasta_que") return "Repetir:\n    Mostrar 1\n" + ej;
    return ej;
}

}  // namespace

// ---------------------------------------------------------------------------- catalogo
PRUEBA("parser: el catalogo tiene al menos 80 plantillas completas y con id unico") {
    const auto& c = catalogo();
    ESPERAR(c.size() >= 80);
    std::set<std::string> ids;
    std::set<std::string> cats = {"Entrada y salida", "Variables", "Operaciones", "Decisiones",
                                  "Bucles", "Listas", "Funciones", "Otros"};
    for (const auto& p : c) {
        ESPERAR(!p.id.empty());
        ESPERAR(!p.patron.empty());
        ESPERAR(!p.descripcion.empty());
        ESPERAR(!p.ejemplo.empty());
        ESPERAR(cats.count(p.categoria) == 1);
        ESPERAR(p.ejemplo.find('\n') == std::string::npos);
        ESPERAR(ids.insert(p.id).second);
    }
    for (const auto& cat : cats) {
        int n = 0;
        for (const auto& p : c)
            if (p.categoria == cat) ++n;
        ESPERAR(n > 0);
    }
}

PRUEBA("parser: TODOS los ejemplos del catalogo se analizan sin error") {
    for (const auto& p : catalogo()) {
        R r = analizar(contexto(p.id, p.ejemplo));
        if (r.errores()) {
            std::printf("    ejemplo con error [%s]: %s -> %s\n", p.id.c_str(), p.ejemplo.c_str(),
                        r.diag[0].mensaje.c_str());
        }
        ESPERAR_IGUAL(r.errores(), 0);
        ESPERAR(!(r.prog.instrucciones.empty() && r.prog.funciones.empty() && r.prog.titulo.empty()));
    }
}

PRUEBA("parser: los ejemplos con mayusculas, sin tildes y con punto final dan el mismo arbol") {
    for (const auto& p : catalogo()) {
        if (p.id == "algoritmo" || p.id == "comentario" || p.id == "pedir_palabras") continue;
        std::string base = contexto(p.id, p.ejemplo);
        std::string alterado;
        // MAYUSCULAS salvo lo que va entre comillas
        bool dentro = false;
        for (char ch : base) {
            if (ch == '"') dentro = !dentro;
            alterado += (!dentro && ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 32) : ch;
        }
        // las tildes de las palabras clave no importan: se prueba aparte con "SEGUN"/"FUNCION"
        R a = analizar(base), b = analizar(alterado + (alterado.back() == ':' ? "" : "."));
        if (b.errores()) std::printf("    [%s] %s -> %s\n", p.id.c_str(), alterado.c_str(), b.diag[0].mensaje.c_str());
        ESPERAR_IGUAL(b.errores(), 0);
        // las variables se pasan a minusculas, asi que el arbol coincide
        ESPERAR_IGUAL(a.dump(), b.dump());
    }
}

// ---------------------------------------------------------------------- entradas triviales
PRUEBA("parser: archivo vacio y lineas en blanco no dan instrucciones ni errores") {
    R r = analizar("");
    ESPERAR(r.prog.instrucciones.empty());
    ESPERAR(r.diag.empty());
    R r2 = analizar("\n\n   \n\t\n// solo un comentario\n   // otro\n");
    ESPERAR(r2.prog.instrucciones.empty());
    ESPERAR(r2.diag.empty());
    R r3 = analizar("\xEF\xBB\xBF");
    ESPERAR(r3.prog.instrucciones.empty());
    ESPERAR(r3.diag.empty());
}

PRUEBA("parser: titulo Algoritmo") {
    R r = analizar("Algoritmo: promedio de notas\nMostrar 1");
    ESPERAR_IGUAL(r.prog.titulo, std::string("promedio de notas"));
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(r.errores(), 0);
    R r2 = analizar("ALGORITMO: Cálculo de áreas ñandú.\nMostrar 1");
    ESPERAR_IGUAL(r2.prog.titulo, std::string("Cálculo de áreas ñandú"));
}

PRUEBA("parser: BOM, CRLF y CR suelto dan el mismo arbol que LF") {
    const std::string lf = "Poner x en 5\nSi x > 3:\n    Mostrar x\nSi no:\n    Mostrar 0\n";
    std::string crlf, cr;
    for (char c : lf) {
        if (c == '\n') { crlf += "\r\n"; cr += "\r"; }
        else { crlf += c; cr += c; }
    }
    const std::string bom = "\xEF\xBB\xBF";
    const std::string esperado = d1(lf);
    ESPERAR(esperado.find("ERROR") == std::string::npos);
    ESPERAR_IGUAL(d1(crlf), esperado);
    ESPERAR_IGUAL(d1(cr), esperado);
    ESPERAR_IGUAL(d1(bom + lf), esperado);
    ESPERAR_IGUAL(d1(bom + crlf), esperado);
    R r = analizar(bom + crlf);
    ESPERAR_IGUAL(r.prog.instrucciones[0].linea, 1);
    ESPERAR_IGUAL(r.prog.instrucciones[1].linea, 2);
}

PRUEBA("parser: sangria con 4 espacios, tab, 2 espacios o mixta da el mismo arbol") {
    const std::string esp = "Si x > 3 entonces:\n    Mostrar 1\n    Mostrar 2\nMostrar 3\n";
    const std::string tab = "Si x > 3 entonces:\n\tMostrar 1\n\tMostrar 2\nMostrar 3\n";
    const std::string dos = "Si x > 3 entonces:\n  Mostrar 1\n  Mostrar 2\nMostrar 3\n";
    const std::string mix = "Si x > 3 entonces:\n    Mostrar 1\n\tMostrar 2\nMostrar 3\n";
    const std::string e = d1(esp);
    ESPERAR(e.find("ERROR") == std::string::npos);
    ESPERAR_IGUAL(d1(tab), e);
    ESPERAR_IGUAL(d1(dos), e);
    ESPERAR_IGUAL(d1(mix), e);
    ESPERAR_IGUAL(e, std::string("Si [(> x 3)] {Escribir [1] | Escribir [2]}\nEscribir [3]"));
}

// ------------------------------------------------------------------------ entrada / salida
PRUEBA("parser: Leer / Pedir / Preguntar dan el mismo arbol") {
    const std::string e = d1("Leer edad");
    ESPERAR_IGUAL(e, std::string("Leer edad"));
    ESPERAR_IGUAL(d1("Pedir edad."), e);
    ESPERAR_IGUAL(d1("PREGUNTAR EDAD"), e);
    ESPERAR_IGUAL(d1("preguntar Edad."), e);
    ESPERAR_IGUAL(d1("Ingresar edad"), e);
}

PRUEBA("parser: Pedir al usuario con pregunta") {
    R r = analizar("Pedir al usuario la edad y guardarla en edad.");
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(1));
    const Nodo& n = r.prog.instrucciones[0];
    ESPERAR(n.clase == Nodo::Clase::Leer);
    ESPERAR_IGUAL(n.nombre, std::string("edad"));
    ESPERAR_IGUAL(n.exprs.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(vx(n.exprs[0]), std::string("\"la edad\""));
    ESPERAR_IGUAL(n.textoOriginal, std::string("Pedir al usuario la edad y guardarla en edad"));

    ESPERAR_IGUAL(d1("Pedir al usuario \"¿Cuántas notas?\" y guardarlo en cantidad."),
                  std::string("Leer cantidad [\"¿Cuántas notas?\"]"));
    ESPERAR_IGUAL(d1("Preguntar \"Nombre:\" y guardarlo en n"), std::string("Leer n [\"Nombre:\"]"));
    ESPERAR_IGUAL(d1("Leer \"Nota:\" y guardar en nota"), std::string("Leer nota [\"Nota:\"]"));
    ESPERAR_IGUAL(d1("Pedir \"Dato\" y guardar el resultado en r"), std::string("Leer r [\"Dato\"]"));
    ESPERAR_IGUAL(d1("Pedir al usuario \"Dato\" y guardarlo en el valor"), std::string("Leer valor [\"Dato\"]"));
}

PRUEBA("parser: Leer varias variables") {
    ESPERAR_IGUAL(d1("Leer a, b y c"), std::string("Leer a\nLeer b\nLeer c"));
}

PRUEBA("parser: Mostrar con varios elementos, 'y' final y sinonimos") {
    ESPERAR_IGUAL(d1("Mostrar \"El promedio es\", promedio."), std::string("Escribir [\"El promedio es\"; promedio]"));
    ESPERAR_IGUAL(d1("Mostrar a, b y c"), std::string("Escribir [a; b; c]"));
    ESPERAR_IGUAL(d1("Mostrar \"x\" y x"), std::string("Escribir [\"x\"; x]"));
    ESPERAR_IGUAL(d1("Mostrar la suma de 3 y 4"), std::string("Escribir [(+ 3 4)]"));
    ESPERAR_IGUAL(d1("Mostrar \"Total:\", la suma de a y b"), std::string("Escribir [\"Total:\"; (+ a b)]"));
    ESPERAR_IGUAL(d1("Calcular c como cociente de 20 entre 4"), std::string("Asignar c [(/ 20 4)]"));
    ESPERAR_IGUAL(d1("Escribir 1, 2"), std::string("Escribir [1; 2]"));
    ESPERAR_IGUAL(d1("Imprimir 1, 2"), std::string("Escribir [1; 2]"));
    ESPERAR_IGUAL(d1("Decir 1, 2"), std::string("Escribir [1; 2]"));
    ESPERAR_IGUAL(d1("Mostrar en pantalla 1, 2"), std::string("Escribir [1; 2]"));
    // un 'y' logico dentro de un elemento va entre parentesis
    ESPERAR_IGUAL(d1("Mostrar (a > 1 y b > 2), c"), std::string("Escribir [(y (> a 1) (> b 2)); c]"));
    ESPERAR_IGUAL(d1("Mostrar \"a,b\", \"c y d\""), std::string("Escribir [\"a,b\"; \"c y d\"]"));
}

// ----------------------------------------------------------------- variables y operaciones
PRUEBA("parser: formas de asignar dan el mismo arbol") {
    const std::string e = d1("Poner x en 5");
    ESPERAR_IGUAL(e, std::string("Asignar x [5]"));
    ESPERAR_IGUAL(d1("Guardar 5 en x."), e);
    ESPERAR_IGUAL(d1("Asignar 5 a x"), e);
    ESPERAR_IGUAL(d1("X vale 5"), e);
    ESPERAR_IGUAL(d1("x = 5"), e);
    ESPERAR_IGUAL(d1("Calcular x como 5"), e);
    ESPERAR_IGUAL(d1("Establecer x en 5"), e);
    ESPERAR_IGUAL(d1("Asignar a x el valor 5"), e);
    ESPERAR_IGUAL(d1("Definir x como 5"), e);
    ESPERAR_IGUAL(d1("x toma el valor 5"), e);
    ESPERAR_IGUAL(d1("Inicializar x en 5"), e);
}

PRUEBA("parser: operaciones se desazucaran a Asignar con Bin") {
    ESPERAR_IGUAL(d1("Sumar 5 a x"), std::string("Asignar x [(+ x 5)]"));
    ESPERAR_IGUAL(d1("Sumar nota a suma."), std::string("Asignar suma [(+ suma nota)]"));
    ESPERAR_IGUAL(d1("Restar 2 de x"), std::string("Asignar x [(- x 2)]"));
    ESPERAR_IGUAL(d1("Multiplicar x por 3"), std::string("Asignar x [(* x 3)]"));
    ESPERAR_IGUAL(d1("Dividir x entre 2"), std::string("Asignar x [(/ x 2)]"));
    ESPERAR_IGUAL(d1("Dividir x por 2"), std::string("Asignar x [(/ x 2)]"));
    ESPERAR_IGUAL(d1("Incrementar x"), std::string("Asignar x [(+ x 1)]"));
    ESPERAR_IGUAL(d1("Incrementar x en 4"), std::string("Asignar x [(+ x 4)]"));
    ESPERAR_IGUAL(d1("Disminuir x"), std::string("Asignar x [(- x 1)]"));
    ESPERAR_IGUAL(d1("Disminuir x en 4"), std::string("Asignar x [(- x 4)]"));
    ESPERAR_IGUAL(d1("Acumular n en s"), std::string("Asignar s [(+ s n)]"));
    ESPERAR_IGUAL(d1("Duplicar x"), std::string("Asignar x [(* x 2)]"));
    ESPERAR_IGUAL(d1("Elevar x a 2"), std::string("Asignar x [(^ x 2)]"));
    ESPERAR_IGUAL(d1("Sumar 2 elevado a 3 a x"), std::string("Asignar x [(+ x (^ 2 3))]"));
}

PRUEBA("parser: variables con tildes, enie y mayusculas") {
    ESPERAR_IGUAL(d1("Poner año en 5"), std::string("Asignar año [5]"));
    ESPERAR_IGUAL(d1("Poner Señal en AÑO + 1"), std::string("Asignar señal [(+ año 1)]"));
    ESPERAR_IGUAL(d1("Poner área_total en 2"), std::string("Asignar área_total [2]"));
    ESPERAR_IGUAL(d1("Poner número1 en 2"), std::string("Asignar número1 [2]"));
    ESPERAR_IGUAL(d1("MOSTRAR Total"), std::string("Escribir [total]"));
}

// ------------------------------------------------------------------------ expresiones
PRUEBA("parser: precedencia aritmetica") {
    ESPERAR_IGUAL(e1("2 + 3 * 4"), std::string("(+ 2 (* 3 4))"));
    ESPERAR_IGUAL(e1("(2 + 3) * 4"), std::string("(* (+ 2 3) 4)"));
    ESPERAR_IGUAL(e1("10 - 4 - 3"), std::string("(- (- 10 4) 3)"));
    ESPERAR_IGUAL(e1("8 / 4 / 2"), std::string("(/ (/ 8 4) 2)"));
    ESPERAR_IGUAL(e1("2 ^ 3 ^ 2"), std::string("(^ 2 (^ 3 2))"));
    ESPERAR_IGUAL(e1("-2 ^ 2"), std::string("(- (^ 2 2))"));
    ESPERAR_IGUAL(e1("2 * -3"), std::string("(* 2 -3)"));
    ESPERAR_IGUAL(e1("1 + 2 * 3 - 4 / 2"), std::string("(- (+ 1 (* 2 3)) (/ 4 2))"));
    ESPERAR_IGUAL(e1("7 % 3"), std::string("(% 7 3)"));
    ESPERAR_IGUAL(e1("2.5 * 2"), std::string("(* 2.5 2)"));
}

PRUEBA("parser: operadores en palabras") {
    ESPERAR_IGUAL(e1("2 más 3 por 4"), std::string("(+ 2 (* 3 4))"));
    ESPERAR_IGUAL(e1("10 menos 4"), std::string("(- 10 4)"));
    ESPERAR_IGUAL(e1("suma entre cantidad"), std::string("(/ suma cantidad)"));
    ESPERAR_IGUAL(e1("a dividido entre b"), std::string("(/ a b)"));
    ESPERAR_IGUAL(e1("a multiplicado por b"), std::string("(* a b)"));
    ESPERAR_IGUAL(e1("resto de a entre b"), std::string("(% a b)"));
    ESPERAR_IGUAL(e1("resto de 17 entre 5 más 1"), std::string("(+ (% 17 5) 1)"));
    // operaciones basicas en palabras
    ESPERAR_IGUAL(e1("la suma de 3 y 4"), std::string("(+ 3 4)"));
    ESPERAR_IGUAL(e1("suma de a, b y 2 * 3"), std::string("(+ (+ a b) (* 2 3))"));
    ESPERAR_IGUAL(e1("la resta de 10 y 4"), std::string("(- 10 4)"));
    ESPERAR_IGUAL(e1("el producto de a y b"), std::string("(* a b)"));
    ESPERAR_IGUAL(e1("el cociente de 20 entre 4"), std::string("(/ 20 4)"));
    ESPERAR_IGUAL(e1("la división de a entre b"), std::string("(/ a b)"));
    ESPERAR_IGUAL(e1("suma + 1"), std::string("(+ suma 1)"));   // «suma» sigue valiendo como nombre de variable
    ESPERAR_IGUAL(e1("(la suma de 1 y 2) * 3"), std::string("(* (+ 1 2) 3)"));
    ESPERAR_IGUAL(e1("2 elevado a 10"), std::string("(^ 2 10)"));
    ESPERAR_IGUAL(e1("x elevado al cuadrado"), std::string("(^ x 2)"));
    ESPERAR_IGUAL(e1("raíz de 144"), std::string("raiz(144)"));
    ESPERAR_IGUAL(e1("raiz cuadrada de x + 1"), std::string("raiz((+ x 1))"));
    ESPERAR_IGUAL(e1("valor absoluto de a - b"), std::string("abs((- a b))"));
    ESPERAR_IGUAL(e1("2 * raíz de 16"), std::string("(* 2 raiz(16))"));
    ESPERAR_IGUAL(e1("parte entera de 7.9"), std::string("entero(7.9)"));
}

PRUEBA("parser: texto, listas y funciones predefinidas en expresiones") {
    ESPERAR_IGUAL(e1("\"Hola, \" unido con nombre"), std::string("(& \"Hola, \" nombre)"));
    ESPERAR_IGUAL(e1("a unido con \"-\" unido con b"), std::string("(& (& a \"-\") b)"));
    ESPERAR_IGUAL(e1("longitud de nombre"), std::string("len(nombre)"));
    ESPERAR_IGUAL(e1("longitud de la lista notas"), std::string("len(notas)"));
    ESPERAR_IGUAL(e1("mayúsculas de nombre"), std::string("mayuscula(nombre)"));
    ESPERAR_IGUAL(e1("minúsculas de nombre"), std::string("minuscula(nombre)"));
    ESPERAR_IGUAL(e1("elemento 2 de notas"), std::string("elem(notas,2)"));
    ESPERAR_IGUAL(e1("elemento i + 1 de notas"), std::string("elem(notas,(+ i 1))"));
    ESPERAR_IGUAL(e1("primer elemento de notas"), std::string("elem(notas,1)"));
    ESPERAR_IGUAL(e1("último elemento de notas"), std::string("elem(notas,len(notas))"));
    ESPERAR_IGUAL(e1("cantidad de elementos de notas"), std::string("len(notas)"));
    ESPERAR_IGUAL(e1("notas[3]"), std::string("elem(notas,3)"));
    ESPERAR_IGUAL(e1("aleatorio(1, 6)"), std::string("aleatorio(1,6)"));
    ESPERAR_IGUAL(e1("aleatorio entre 1 y 6"), std::string("aleatorio(1,6)"));
    ESPERAR_IGUAL(e1("número aleatorio entre 1 y 6"), std::string("aleatorio(1,6)"));
    ESPERAR_IGUAL(e1("redondear(2.5)"), std::string("redondear(2.5)"));
    ESPERAR_IGUAL(e1("entero(2.5)"), std::string("entero(2.5)"));
    ESPERAR_IGUAL(e1("abs(-3)"), std::string("abs(-3)"));
    ESPERAR_IGUAL(e1("raíz(16)"), std::string("raiz(16)"));
    ESPERAR_IGUAL(e1("texto(5)"), std::string("texto(5)"));
    ESPERAR_IGUAL(e1("número(\"4\")"), std::string("numero(\"4\")"));
    ESPERAR_IGUAL(e1("longitud(t)"), std::string("len(t)"));
    ESPERAR_IGUAL(e1("verdadero"), std::string("V"));
    ESPERAR_IGUAL(e1("falso"), std::string("F"));
    // variables que se llaman como palabras clave de expresion
    ESPERAR_IGUAL(e1("elemento + resultado"), std::string("(+ elemento resultado)"));
}

PRUEBA("parser: comparaciones en lenguaje natural y con simbolos") {
    ESPERAR_IGUAL(e1("x es igual a 5"), std::string("(== x 5)"));
    ESPERAR_IGUAL(e1("x es distinto de 5"), std::string("(!= x 5)"));
    ESPERAR_IGUAL(e1("x es mayor que 5"), std::string("(> x 5)"));
    ESPERAR_IGUAL(e1("x es menor que 5"), std::string("(< x 5)"));
    ESPERAR_IGUAL(e1("x es mayor o igual que 5"), std::string("(>= x 5)"));
    ESPERAR_IGUAL(e1("x es menor o igual que 5"), std::string("(<= x 5)"));
    ESPERAR_IGUAL(e1("x == 5"), std::string("(== x 5)"));
    ESPERAR_IGUAL(e1("x != 5"), std::string("(!= x 5)"));
    ESPERAR_IGUAL(e1("x < 5"), std::string("(< x 5)"));
    ESPERAR_IGUAL(e1("x <= 5"), std::string("(<= x 5)"));
    ESPERAR_IGUAL(e1("x > 5"), std::string("(> x 5)"));
    ESPERAR_IGUAL(e1("x >= 5"), std::string("(>= x 5)"));
    ESPERAR_IGUAL(e1("x = 5"), std::string("(== x 5)"));
    ESPERAR_IGUAL(e1("x es múltiplo de 3"), std::string("(== (% x 3) 0)"));
    ESPERAR_IGUAL(e1("x es par"), std::string("(== (% x 2) 0)"));
    ESPERAR_IGUAL(e1("x es impar"), std::string("(!= (% x 2) 0)"));
    ESPERAR_IGUAL(e1("x está entre 1 y 10"), std::string("(y (>= x 1) (<= x 10))"));
    ESPERAR_IGUAL(e1("x esta entre a + 1 y b"), std::string("(y (>= x (+ a 1)) (<= x b))"));
    ESPERAR_IGUAL(e1("x no es par"), std::string("(no (== (% x 2) 0))"));
    ESPERAR_IGUAL(e1("x no es igual a 3"), std::string("(no (== x 3))"));
    ESPERAR_IGUAL(e1("x es positivo"), std::string("(> x 0)"));
    ESPERAR_IGUAL(e1("a + 1 es mayor que b * 2"), std::string("(> (+ a 1) (* b 2))"));
    ESPERAR_IGUAL(e1("nombre es igual a \"Ana\""), std::string("(== nombre \"Ana\")"));
}

PRUEBA("parser: logica y, o, no con precedencia") {
    ESPERAR_IGUAL(e1("a o b y c"), std::string("(o a (y b c))"));
    ESPERAR_IGUAL(e1("(a o b) y c"), std::string("(y (o a b) c)"));
    ESPERAR_IGUAL(e1("no a y b"), std::string("(y (no a) b)"));
    ESPERAR_IGUAL(e1("no x > 3"), std::string("(no (> x 3))"));
    ESPERAR_IGUAL(e1("x > 1 y x < 10"), std::string("(y (> x 1) (< x 10))"));
    ESPERAR_IGUAL(e1("x < 1 o x > 10"), std::string("(o (< x 1) (> x 10))"));
    // el sujeto se puede omitir en la segunda parte
    ESPERAR_IGUAL(e1("x es mayor que 1 y menor que 10"), std::string("(y (> x 1) (< x 10))"));
    ESPERAR_IGUAL(e1("x es menor que 1 o mayor que 10"), std::string("(o (< x 1) (> x 10))"));
    ESPERAR_IGUAL(e1("x es par y mayor que 4"), std::string("(y (== (% x 2) 0) (> x 4))"));
    ESPERAR_IGUAL(e1("x > 2 y y < 5"), std::string("(y (> x 2) (< y 5))"));
}

// ------------------------------------------------------------------------- decisiones
PRUEBA("parser: Si en una linea y Si no") {
    ESPERAR_IGUAL(d1("Si x > 3, mostrar \"a\".\nSi no, mostrar \"b\"."),
                  std::string("Si [(> x 3)] {Escribir [\"a\"]} sino{Escribir [\"b\"]}"));
    ESPERAR_IGUAL(d1("Si x > 3 entonces mostrar \"a\""), std::string("Si [(> x 3)] {Escribir [\"a\"]}"));
    ESPERAR_IGUAL(d1("Si x es par, sumar 1 a x"), std::string("Si [(== (% x 2) 0)] {Asignar x [(+ x 1)]}"));
}

PRUEBA("parser: ejemplo Si/Si no del lenguaje con tres frases") {
    R r = analizar("Si promedio es mayor o igual que 5, mostrar \"Aprobado\".\nSi no, mostrar \"Reprobado\".\n");
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(1));
    const Nodo& n = r.prog.instrucciones[0];
    ESPERAR(n.clase == Nodo::Clase::Si);
    ESPERAR_IGUAL(n.cuerpo.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(n.sino.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(n.textoOriginal, std::string("Si promedio es mayor o igual que 5, mostrar \"Aprobado\""));
    ESPERAR_IGUAL(n.cuerpo[0].textoOriginal, std::string("mostrar \"Aprobado\""));
}

PRUEBA("parser: Si en bloque con Si no, si y Si no") {
    const std::string fuente =
        "Si x > 10 entonces:\n"
        "    Mostrar \"grande\"\n"
        "Si no, si x > 5 entonces:\n"
        "    Mostrar \"mediano\"\n"
        "Si no, si x > 0:\n"
        "    Mostrar \"chico\"\n"
        "Si no:\n"
        "    Mostrar \"cero\"\n"
        "Mostrar \"fin\"\n";
    ESPERAR_IGUAL(d1(fuente),
                  std::string("Si [(> x 10)] {Escribir [\"grande\"]} sino{Si [(> x 5)] {Escribir [\"mediano\"]} "
                              "sino{Si [(> x 0)] {Escribir [\"chico\"]} sino{Escribir [\"cero\"]}}}\nEscribir [\"fin\"]"));
    // sinonimos de "Si no"
    const std::string e = d1("Si x > 1:\n    Mostrar 1\nSi no:\n    Mostrar 2\n");
    ESPERAR_IGUAL(d1("Si x > 1:\n    Mostrar 1\nSino:\n    Mostrar 2\n"), e);
    ESPERAR_IGUAL(d1("Si x > 1:\n    Mostrar 1\nDe lo contrario:\n    Mostrar 2\n"), e);
    ESPERAR_IGUAL(d1("Si x > 1:\n    Mostrar 1\nEn caso contrario:\n    Mostrar 2\n"), e);
    ESPERAR_IGUAL(d1("SI x > 1:\n    Mostrar 1\nSI NO:\n    Mostrar 2\n"), e);
}

PRUEBA("parser: Si no negado no se confunde con el else") {
    ESPERAR_IGUAL(d1("Si no x > 3, mostrar 1"), std::string("Si [(no (> x 3))] {Escribir [1]}"));
}

PRUEBA("parser: bloques anidados") {
    const std::string f =
        "Para i desde 1 hasta 3:\n"
        "    Si i es par:\n"
        "        Mostrar \"par\"\n"
        "    Si no:\n"
        "        Mientras i < 2:\n"
        "            Incrementar i\n"
        "        Mostrar \"impar\"\n"
        "    Mostrar i\n"
        "Mostrar \"listo\"\n";
    ESPERAR_IGUAL(d1(f),
                  std::string("Para i [1; 3] {Si [(== (% i 2) 0)] {Escribir [\"par\"]} sino{Mientras [(< i 2)] "
                              "{Asignar i [(+ i 1)]} | Escribir [\"impar\"]} | Escribir [i]}\nEscribir [\"listo\"]"));
    // un Si no solo cierra el Si de su misma sangria
    const std::string g =
        "Si a > 1:\n"
        "    Si b > 1:\n"
        "        Mostrar 1\n"
        "Si no:\n"
        "    Mostrar 2\n";
    ESPERAR_IGUAL(d1(g), std::string("Si [(> a 1)] {Si [(> b 1)] {Escribir [1]}} sino{Escribir [2]}"));
}

PRUEBA("parser: Segun con casos y En otro caso") {
    const std::string f =
        "Según opcion:\n"
        "    Si es 1:\n"
        "        Mostrar \"uno\"\n"
        "    Cuando es 2:\n"
        "        Mostrar \"dos\"\n"
        "        Mostrar \"2\"\n"
        "    Si es \"x\":\n"
        "        Mostrar \"equis\"\n"
        "    En otro caso:\n"
        "        Mostrar \"otro\"\n"
        "Mostrar \"fin\"\n";
    ESPERAR_IGUAL(d1(f),
                  std::string("Segun [opcion] sino{Escribir [\"otro\"]} casos[1:{Escribir [\"uno\"]}; "
                              "2:{Escribir [\"dos\"] | Escribir [\"2\"]}; \"x\":{Escribir [\"equis\"]}]\nEscribir [\"fin\"]"));
    // varios valores en un caso y caso en una linea
    ESPERAR_IGUAL(d1("Segun x:\n    Si es 1 o 2:\n        Mostrar \"bajo\"\n    Si no:\n        Mostrar \"alto\"\n"),
                  std::string("Segun [x] sino{Escribir [\"alto\"]} casos[1:{Escribir [\"bajo\"]}; 2:{Escribir [\"bajo\"]}]"));
    ESPERAR_IGUAL(d1("Según x:\n    Si es 1: mostrar \"a\"\n    Por defecto: mostrar \"b\"\n"),
                  std::string("Segun [x] sino{Escribir [\"b\"]} casos[1:{Escribir [\"a\"]}]"));
}

// ----------------------------------------------------------------------------- bucles
PRUEBA("parser: Repetir N veces") {
    ESPERAR_IGUAL(d1("Repetir 3 veces:\n    Mostrar \"hola\"\n"), std::string("RepetirVeces [3] {Escribir [\"hola\"]}"));
    ESPERAR_IGUAL(d1("Repetir n + 1 veces:\n    Mostrar 1\n"), std::string("RepetirVeces [(+ n 1)] {Escribir [1]}"));
    ESPERAR_IGUAL(d1("Repetir 2 veces, mostrar 1"), std::string("RepetirVeces [2] {Escribir [1]}"));
    ESPERAR_IGUAL(d1("Hacer 2 veces:\n    Mostrar 1\n"), std::string("RepetirVeces [2] {Escribir [1]}"));
}

PRUEBA("parser: Para con y sin paso") {
    ESPERAR_IGUAL(d1("Para i desde 1 hasta 10:\n    Mostrar i\n"), std::string("Para i [1; 10] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 1 hasta n + 1:\n    Mostrar i\n"), std::string("Para i [1; (+ n 1)] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 1 hasta 10 de 2 en 2:\n    Mostrar i\n"), std::string("Para i [1; 10; 2] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 10 hasta 1 de -1 en -1:\n    Mostrar i\n"), std::string("Para i [10; 1; -1] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 1 hasta 10 con paso 3:\n    Mostrar i\n"), std::string("Para i [1; 10; 3] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("PARA I DESDE 1 HASTA 5 DE UNO EN UNO:\n    Mostrar i\n"), std::string("Para i [1; 5; 1] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 5 hasta 1 bajando:\n    Mostrar i\n"), std::string("Para i [5; 1; -1] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para i desde 1 hasta 3, mostrar i"), std::string("Para i [1; 3] {Escribir [i]}"));
    ESPERAR_IGUAL(d1("Para cada nota en notas:\n    Mostrar nota\n"),
                  std::string("Para _posicion_nota [1; len(notas)] {Asignar nota [elem(notas,_posicion_nota)] | Escribir [nota]}"));
}

PRUEBA("parser: Mientras") {
    ESPERAR_IGUAL(d1("Mientras x < 10:\n    Incrementar x\n"), std::string("Mientras [(< x 10)] {Asignar x [(+ x 1)]}"));
    ESPERAR_IGUAL(d1("Mientras que x < 10 hacer:\n    Incrementar x\n"), std::string("Mientras [(< x 10)] {Asignar x [(+ x 1)]}"));
    ESPERAR_IGUAL(d1("Mientras verdadero:\n    Mostrar 1\n"), std::string("Mientras [V] {Escribir [1]}"));
}

PRUEBA("parser: Repetir ... Hasta que") {
    const std::string f =
        "Repetir:\n"
        "    Leer n\n"
        "    Mostrar n\n"
        "Hasta que n > 0.\n"
        "Mostrar \"fin\"\n";
    ESPERAR_IGUAL(d1(f), std::string("RepetirHasta [(> n 0)] {Leer n | Escribir [n]}\nEscribir [\"fin\"]"));
    ESPERAR_IGUAL(d1("Repetir hasta que n > 0:\n    Leer n\n"), std::string("RepetirHasta [(> n 0)] {Leer n}"));
    // dentro de otro bloque
    const std::string g =
        "Si a > 0:\n"
        "    Repetir:\n"
        "        Incrementar a\n"
        "    Hasta que a >= 5\n"
        "    Mostrar a\n";
    ESPERAR_IGUAL(d1(g), std::string("Si [(> a 0)] {RepetirHasta [(>= a 5)] {Asignar a [(+ a 1)]} | Escribir [a]}"));
    // sin Hasta que: error con linea
    R r = analizar("Repetir:\n    Mostrar 1\nMostrar 2\n");
    ESPERAR(r.errores() > 0);
    ESPERAR_IGUAL(r.diag[0].linea, 1);
    // Hasta que suelto
    R r2 = analizar("Mostrar 1\nHasta que x > 1\n");
    ESPERAR(r2.errores() > 0);
    ESPERAR_IGUAL(r2.diag[0].linea, 2);
}

PRUEBA("parser: Terminar y sinonimos") {
    ESPERAR_IGUAL(d1("Terminar."), std::string("Detener"));
    ESPERAR_IGUAL(d1("Detener el programa"), std::string("Detener"));
    ESPERAR_IGUAL(d1("Parar"), std::string("Detener"));
    ESPERAR_IGUAL(d1("Finalizar el programa"), std::string("Detener"));
    ESPERAR_IGUAL(d1("Salir del programa"), std::string("Detener"));
    ESPERAR_IGUAL(d1("Si x > 1, terminar"), std::string("Si [(> x 1)] {Detener}"));
}

// ----------------------------------------------------------------------------- listas
PRUEBA("parser: listas") {
    ESPERAR_IGUAL(d1("Crear la lista notas."), std::string("CrearLista notas"));
    ESPERAR_IGUAL(d1("Crear la lista notas con 5, 7, 9."), std::string("CrearLista notas [5; 7; 9]"));
    ESPERAR_IGUAL(d1("Crear la lista nombres con \"Ana\", \"Luis\" y \"Eva\""),
                  std::string("CrearLista nombres [\"Ana\"; \"Luis\"; \"Eva\"]"));
    ESPERAR_IGUAL(d1("Crear una lista vacía llamada pila"), std::string("CrearLista pila"));
    ESPERAR_IGUAL(d1("Agregar 5 a notas."), std::string("AgregarLista notas [5]"));
    ESPERAR_IGUAL(d1("Añadir x + 1 a la lista notas"), std::string("AgregarLista notas [(+ x 1)]"));
    ESPERAR_IGUAL(d1("Agregar 5 al final de la lista notas"), std::string("AgregarLista notas [5]"));
    ESPERAR_IGUAL(d1("Invertir la lista notas"), std::string("InvertirLista notas"));
    ESPERAR_IGUAL(d1("Invertir el orden de la lista notas."), std::string("InvertirLista notas"));
    ESPERAR_IGUAL(d1("invertir notas"), std::string("InvertirLista notas"));
    ESPERAR_IGUAL(d1("Quitar el elemento 2 de notas."), std::string("QuitarLista notas [2]"));
    ESPERAR_IGUAL(d1("Eliminar el elemento i + 1 de la lista notas"), std::string("QuitarLista notas [(+ i 1)]"));
    ESPERAR_IGUAL(d1("Quitar el último elemento de notas"), std::string("QuitarLista notas [len(notas)]"));
    ESPERAR_IGUAL(d1("Quitar el primer elemento de notas"), std::string("QuitarLista notas [1]"));
    ESPERAR_IGUAL(d1("Poner en el elemento 2 de notas el valor 8."), std::string("AsignarElemento notas [2; 8]"));
    ESPERAR_IGUAL(d1("Poner en el elemento i de notas el valor x * 2"), std::string("AsignarElemento notas [i; (* x 2)]"));
    ESPERAR_IGUAL(d1("Cambiar el elemento 1 de notas por 9"), std::string("AsignarElemento notas [1; 9]"));
    ESPERAR_IGUAL(d1("notas[1] = 5"), std::string("AsignarElemento notas [1; 5]"));
    ESPERAR_IGUAL(d1("Mostrar elemento 1 de notas"), std::string("Escribir [elem(notas,1)]"));
}

// --------------------------------------------------------------------------- funciones
PRUEBA("parser: funciones van a Programa::funciones") {
    const std::string f =
        "Mostrar \"antes\"\n"
        "Definir función sumar que recibe a, b:\n"
        "    Devolver a + b\n"
        "Llamar a sumar con 3, 4 y guardar el resultado en r.\n"
        "Mostrar r\n";
    R r = analizar(f);
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(3));
    ESPERAR_IGUAL(r.prog.funciones.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(r.prog.funciones.count("sumar"), static_cast<size_t>(1));
    const Nodo& fn = r.prog.funciones.at("sumar");
    ESPERAR(fn.clase == Nodo::Clase::DefinirFuncion);
    ESPERAR_IGUAL(fn.nombre, std::string("sumar"));
    ESPERAR_IGUAL(fn.params.size(), static_cast<size_t>(2));
    ESPERAR_IGUAL(fn.linea, 2);
    ESPERAR_IGUAL(vlista(fn.cuerpo), std::string("Devolver [(+ a b)]"));
    ESPERAR_IGUAL(vn(r.prog.instrucciones[1]), std::string("Llamar sumar ->r [3; 4]"));
    ESPERAR_IGUAL(vn(r.prog.instrucciones[0]), std::string("Escribir [\"antes\"]"));
}

PRUEBA("parser: formas de definir y llamar funciones") {
    ESPERAR_IGUAL(d1("Definir función saludar:\n    Mostrar \"hola\"\n"), std::string("\nfn DefinirFuncion saludar {Escribir [\"hola\"]}"));
    ESPERAR_IGUAL(d1("Definir función doble(x):\n    Devolver x * 2\n"),
                  std::string("\nfn DefinirFuncion doble params(x) {Devolver [(* x 2)]}"));
    ESPERAR_IGUAL(d1("Crear función area que recibe base y altura:\n    Devolver base * altura\n"),
                  std::string("\nfn DefinirFuncion area params(base,altura) {Devolver [(* base altura)]}"));
    ESPERAR_IGUAL(d1("Función cubo(x):\n    Devolver x * x * x\n"),
                  std::string("\nfn DefinirFuncion cubo params(x) {Devolver [(* (* x x) x)]}"));
    const std::string def = "Definir función f que recibe a:\n    Devolver a\n";
    ESPERAR_IGUAL(d1(def + "Llamar a f con 3"), std::string("Llamar f [3]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Llamar a f con 3 guardando el resultado en r"),
                  std::string("Llamar f ->r [3]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Llamar a f con 3 + 1 y guardarlo en r"),
                  std::string("Llamar f ->r [(+ 3 1)]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Poner r en resultado de f con 5"),
                  std::string("Asignar r [f(5)]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Poner r en f(5) + 1"),
                  std::string("Asignar r [(+ f(5) 1)]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Mostrar f(1), f(2)"),
                  std::string("Escribir [f(1); f(2)]\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1(def + "Invocar a f"), std::string("Llamar f\nfn DefinirFuncion f params(a) {Devolver [a]}"));
    ESPERAR_IGUAL(d1("Definir función g:\n    Devolver\n"), std::string("\nfn DefinirFuncion g {Devolver}"));
}

PRUEBA("parser: funcion definida despues de usarse y recursiva") {
    const std::string f =
        "Mostrar factorial(5)\n"
        "Definir función factorial que recibe n:\n"
        "    Si n <= 1, devolver 1\n"
        "    Devolver n * factorial(n - 1)\n";
    R r = analizar(f);
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.diag.size(), static_cast<size_t>(0));
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(vlista(r.prog.funciones.at("factorial").cuerpo),
                  std::string("Si [(<= n 1)] {Devolver [1]} | Devolver [(* n factorial((- n 1)))]"));
}

PRUEBA("parser: funcion duplicada y llamada a funcion inexistente") {
    R r = analizar("Definir función f:\n    Mostrar 1\nDefinir función f:\n    Mostrar 2\n");
    ESPERAR(r.errores() > 0);
    ESPERAR_IGUAL(r.diag[0].linea, 3);
    R r2 = analizar("Llamar a nadie con 3\n");
    ESPERAR_IGUAL(r2.errores(), 0);  // solo aviso: el interprete da el error
    ESPERAR(r2.diag.size() == 1 && !r2.diag[0].esError);
}

// ------------------------------------------------------------------ metadatos del AST
PRUEBA("parser: linea y textoOriginal") {
    const std::string f =
        "// comentario inicial\n"
        "\n"
        "Poner  x  en 5.   // asigno\n"
        "\tSi x > 3:\n"
        "\t\tMostrar \"a // b\".\n";
    R r = analizar(f);
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR(r.prog.instrucciones.size() >= 1);
    const Nodo& a = r.prog.instrucciones[0];
    ESPERAR_IGUAL(a.linea, 3);
    ESPERAR_IGUAL(a.textoOriginal, std::string("Poner  x  en 5"));
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(2));
    const Nodo& s = r.prog.instrucciones[1];
    ESPERAR_IGUAL(s.linea, 4);
    ESPERAR_IGUAL(s.textoOriginal, std::string("Si x > 3:"));
    ESPERAR_IGUAL(s.cuerpo[0].linea, 5);
    ESPERAR_IGUAL(s.cuerpo[0].textoOriginal, std::string("Mostrar \"a // b\""));
    ESPERAR_IGUAL(vn(s.cuerpo[0]), std::string("Escribir [\"a // b\"]"));
}

// ---------------------------------------------------------------------------- errores
PRUEBA("parser: frase desconocida da diagnostico con linea") {
    R r = analizar("Mostrar 1\nHacer cosas raras\nMostrar 2\n");
    ESPERAR_IGUAL(r.errores(), 1);
    ESPERAR_IGUAL(r.diag[0].linea, 2);
    ESPERAR(r.diag[0].esError);
    ESPERAR(r.diag[0].mensaje.find("No entiendo la frase") != std::string::npos);
    ESPERAR(r.diag[0].mensaje.find("Hacer cosas raras") != std::string::npos);
    ESPERAR(!r.diag[0].sugerencia.empty());  // empieza con una palabra del catalogo
    // el resto del programa se sigue analizando
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(2));
}

PRUEBA("parser: errata en el verbo sugiere la frase correcta") {
    R r = analizar("Mostar \"hola\"");
    ESPERAR_IGUAL(r.errores(), 1);
    ESPERAR_IGUAL(r.diag[0].linea, 1);
    ESPERAR(!r.diag[0].sugerencia.empty());
    ESPERAR(r.diag[0].sugerencia.find("Mostrar") == 0);

    R r2 = analizar("Escribr x");
    ESPERAR_IGUAL(r2.errores(), 1);
    ESPERAR(r2.diag[0].sugerencia.find("Escribir") == 0);

    R r3 = analizar("Increment x");
    ESPERAR_IGUAL(r3.errores(), 1);
    ESPERAR(r3.diag[0].sugerencia.find("Incrementar") == 0);

    R r4 = analizar("Poner x");  // verbo correcto, frase incompleta
    ESPERAR_IGUAL(r4.errores(), 1);
    ESPERAR(r4.diag[0].sugerencia.find("Poner") == 0);
}

PRUEBA("parser: sugerir() directo") {
    ESPERAR(sugerir("Mostar algo").find("Mostrar") == 0);
    ESPERAR(sugerir("Repetr 3 veces:").find("Repetir") == 0);
    ESPERAR_IGUAL(sugerir("xyzzy qwerty plugh"), std::string(""));
    ESPERAR_IGUAL(sugerir(""), std::string(""));
}

PRUEBA("parser: errores utiles en frases mal formadas") {
    struct Caso { const char* fuente; int linea; };
    const Caso casos[] = {
        {"Poner x en", 1},
        {"Mostrar", 1},
        {"Si x >", 1},
        {"Mostrar \"sin cerrar", 1},
        {"Mostrar (1 + 2", 1},
        {"Repetir 3:\n    Mostrar 1", 1},
        {"Para i desde 1:\n    Mostrar 1", 1},
        {"Si no, mostrar 1", 1},
        {"Mostrar 1\nSi no:\n    Mostrar 2", 2},
        {"Segun x:\n    Mostrar 1\n", 2},
        {"Definir función:\n    Mostrar 1\n", 1},
        {"Crear la lista", 1},
        {"Sumar 5", 1},
        {"Mostrar 1 +", 1},
        {"Mostrar @", 1},
        {"Salir del bucle", 1},
        {"Leer", 1},
        {"Llamar a", 1},
    };
    for (const auto& c : casos) {
        R r = analizar(c.fuente);
        if (r.errores() == 0) std::printf("    sin error: %s\n", c.fuente);
        ESPERAR(r.errores() >= 1);
        if (r.errores() >= 1) {
            ESPERAR_IGUAL(r.diag[0].linea, c.linea);
            ESPERAR(!r.diag[0].mensaje.empty());
        }
    }
}

PRUEBA("parser: varios errores se reportan todos, cada uno con su linea") {
    R r = analizar("Mostrar 1\nBlablabla\nMostrar 2\nOtra cosa rara\nMostrar 3\n");
    ESPERAR_IGUAL(r.errores(), 2);
    ESPERAR_IGUAL(r.diag[0].linea, 2);
    ESPERAR_IGUAL(r.diag[1].linea, 4);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(3));
}

PRUEBA("parser: un error dentro de un bloque no tumba el resto") {
    R r = analizar("Si x > 1:\n    Mostrar 1\n    Cosa rara\n    Mostrar 2\nMostrar 3\n");
    ESPERAR_IGUAL(r.errores(), 1);
    ESPERAR_IGUAL(r.diag[0].linea, 3);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(2));
    ESPERAR_IGUAL(r.prog.instrucciones[0].cuerpo.size(), static_cast<size_t>(2));
}

PRUEBA("parser: bloque vacio es solo un aviso") {
    R r = analizar("Repetir 3 veces:\n");
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.diag.size(), static_cast<size_t>(1));
    ESPERAR(!r.diag[0].esError);
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(1));
}

// ----------------------------------------------------------- ejemplo completo del lenguaje
PRUEBA("parser: ejemplo completo de docs/lenguaje.md") {
    const std::string f =
        "Algoritmo: promedio de notas\n"
        "Pedir al usuario \"¿Cuántas notas?\" y guardarlo en cantidad.\n"
        "Poner suma en 0.\n"
        "Para i desde 1 hasta cantidad:\n"
        "    Pedir al usuario \"Nota:\" y guardarlo en nota.\n"
        "    Sumar nota a suma.\n"
        "Calcular promedio como suma entre cantidad.\n"
        "Si promedio es mayor o igual que 5, mostrar \"Aprobado\".\n"
        "Si no, mostrar \"Reprobado\".\n"
        "Mostrar \"El promedio es\", promedio.\n";
    R r = analizar(f);
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.diag.size(), static_cast<size_t>(0));
    ESPERAR_IGUAL(r.prog.titulo, std::string("promedio de notas"));
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(6));
    ESPERAR_IGUAL(r.dump(),
                  std::string("Leer cantidad [\"¿Cuántas notas?\"]\n"
                              "Asignar suma [0]\n"
                              "Para i [1; cantidad] {Leer nota [\"Nota:\"] | Asignar suma [(+ suma nota)]}\n"
                              "Asignar promedio [(/ suma cantidad)]\n"
                              "Si [(>= promedio 5)] {Escribir [\"Aprobado\"]} sino{Escribir [\"Reprobado\"]}\n"
                              "Escribir [\"El promedio es\"; promedio]"));
    ESPERAR_IGUAL(r.prog.instrucciones[0].linea, 2);
    ESPERAR_IGUAL(r.prog.instrucciones[5].linea, 10);
}

PRUEBA("parser: programa grande con todo mezclado") {
    const std::string f =
        "Algoritmo: demo\n"
        "Definir función es_primo que recibe n:\n"
        "    Si n < 2, devolver falso\n"
        "    Para d desde 2 hasta raíz de n:\n"
        "        Si n es múltiplo de d:\n"
        "            Devolver falso\n"
        "    Devolver verdadero\n"
        "\n"
        "Crear la lista primos.\n"
        "Para k desde 1 hasta 30:\n"
        "    Si es_primo(k):\n"
        "        Agregar k a primos\n"
        "Mostrar \"Primos:\", longitud de primos\n"
        "Poner i en 1\n"
        "Mientras i <= longitud de primos y i < 5:\n"
        "    Mostrar elemento i de primos\n"
        "    Incrementar i\n"
        "Según i:\n"
        "    Si es 5:\n"
        "        Mostrar \"cinco\"\n"
        "    En otro caso:\n"
        "        Mostrar \"otro\"\n";
    R r = analizar(f);
    for (const auto& d : r.diag) std::printf("    linea %d: %s\n", d.linea, d.mensaje.c_str());
    ESPERAR_IGUAL(r.errores(), 0);
    ESPERAR_IGUAL(r.diag.size(), static_cast<size_t>(0));
    ESPERAR_IGUAL(r.prog.instrucciones.size(), static_cast<size_t>(6));
    ESPERAR_IGUAL(r.prog.funciones.size(), static_cast<size_t>(1));
}

// ------------------------------------------------------------------------------ robustez
PRUEBA("parser: entrada basura no lanza excepciones ni se cuelga") {
    std::vector<std::string> basura;
    basura.push_back(std::string(5000, '('));
    basura.push_back("Mostrar " + std::string(5000, '('));
    basura.push_back("Mostrar " + std::string(3000, '-') + "1");
    basura.push_back("Mostrar " + std::string(2000, 'n') + " o no no no no no no");
    {
        std::string s = "Mostrar ";
        for (int i = 0; i < 2000; ++i) s += "no ";
        s += "x";
        basura.push_back(s);
    }
    {
        std::string s;
        for (int i = 0; i < 300; ++i) s += std::string(i * 4, ' ') + "Si x > 1:\n";
        basura.push_back(s);
    }
    {
        std::string s;
        for (int i = 0; i < 300; ++i) s += "Si x, ";
        s += "mostrar 1";
        basura.push_back(s);
    }
    basura.push_back("\"\"\"\"\"");
    basura.push_back(std::string("\0\0\0\n\0", 5));
    basura.push_back("\xFF\xFE\xFD Mostrar \xC3");
    basura.push_back("::::...,,,;;;");
    basura.push_back("Si\nSi no\nSegún\nPara\nRepetir\nMientras\nHasta que\nDefinir función\n");
    basura.push_back("\n\n\r\r\n\n\t\t\t");
    basura.push_back("Mostrar \xE2\x82\xAC \xF0\x9F\x98\x80");
    basura.push_back("Poner x en 99999999999999999999999999999999999999999999999999999.5");
    basura.push_back("    \t    Mostrar 1\n\tMostrar 2");
    unsigned semilla = 12345;
    for (int k = 0; k < 200; ++k) {
        std::string s;
        const int n = 1 + static_cast<int>(semilla % 80);
        for (int i = 0; i < n; ++i) {
            semilla = semilla * 1103515245u + 12345u;
            const char alfabeto[] = "abcxyz 019\n\t\"():,.+-*/<>=!ñáSiNoPorElMostrarHastaQue ";
            s += alfabeto[(semilla >> 16) % (sizeof(alfabeto) - 1)];
        }
        basura.push_back(s);
    }
    int total = 0;
    for (const auto& s : basura) {
        try {
            std::vector<Diagnostico> d;
            Programa p = parsear(s, d);
            (void)p;
            ++total;
        } catch (...) {
            ESPERAR(false);
        }
    }
    ESPERAR_IGUAL(total, static_cast<int>(basura.size()));
}

PRUEBA("parser: comentarios y cadenas con simbolos raros") {
    ESPERAR_IGUAL(d1("Mostrar \"// no es comentario\" // si lo es"), std::string("Escribir [\"// no es comentario\"]"));
    ESPERAR_IGUAL(d1("Mostrar \"a: b, c y d.\""), std::string("Escribir [\"a: b, c y d.\"]"));
    ESPERAR_IGUAL(d1("Mostrar “comillas curvas”"), std::string("Escribir [\"comillas curvas\"]"));
    ESPERAR_IGUAL(d1("Mostrar 'comillas simples'"), std::string("Escribir [\"comillas simples\"]"));
    ESPERAR_IGUAL(d1("Mostrar \"con \\\"escape\\\"\""), std::string("Escribir [\"con \"escape\"\"]"));
    ESPERAR_IGUAL(d1("Mostrar 1 // comentario con \"comillas"), std::string("Escribir [1]"));
}

PRUEBA("parser: palabras clave sin tildes y en mayusculas") {
    ESPERAR_IGUAL(d1("SEGUN x:\n    SI ES 1:\n        MOSTRAR 1\n    EN OTRO CASO:\n        MOSTRAR 2\n"),
                  std::string("Segun [x] sino{Escribir [2]} casos[1:{Escribir [1]}]"));
    ESPERAR_IGUAL(d1("DEFINIR FUNCION f:\n    DEVOLVER 1\n"), std::string("\nfn DefinirFuncion f {Devolver [1]}"));
    ESPERAR_IGUAL(d1("Si x es MÚLTIPLO DE 2, mostrar 1"), std::string("Si [(== (% x 2) 0)] {Escribir [1]}"));
    ESPERAR_IGUAL(d1("RAÍZ"), std::string("ERROR: No entiendo la frase: «RAÍZ»"));
}


// ------------------------------------------------- frases pedidas por el manual y los ejemplos
PRUEBA("parser: frases extra del manual (comparaciones sueltas, indices, llamadas, negativos)") {
    struct Caso { const char* f; const char* esperado; };
    const Caso casos[] = {
        {"Mostrar n es par.", "Escribir [(== (% n 2) 0)]"},
        {"Mostrar (n está entre 10 y 20).", "Escribir [(y (>= n 10) (<= n 20))]"},
        {"Mostrar n no es igual a 3", "Escribir [(no (== n 3))]"},
        {"Mostrar elemento (i - 1) de serie", "Escribir [elem(serie,(- i 1))]"},
        {"Poner en el elemento (j + 1) de datos el valor 7.", "AsignarElemento datos [(+ j 1); 7]"},
        {"Mostrar elemento ultimo de notas", "Escribir [elem(notas,ultimo)]"},
        {"Calcular maximo como elemento i de datos.", "Asignar maximo [elem(datos,i)]"},
        {"Si x > 1, calcular y como x * 2.", "Si [(> x 1)] {Asignar y [(* x 2)]}"},
        {"Si x > 1, poner y en 3.", "Si [(> x 1)] {Asignar y [3]}"},
        {"Si esprimo, agregar n a primos.", "Si [esprimo] {AgregarLista primos [n]}"},
        {"Calcular r como fib(n - 1) + fib(n - 2)", "Asignar r [(+ fib((- n 1)) fib((- n 2)))]"},
        {"Mostrar promedio(notas)", "Escribir [promedio(notas)]"},
        {"Calcular c como resultado de cuadrado con 7", "Asignar c [cuadrado(7)]"},
        {"Mostrar \"x\", cuadrado(3), resultado de cuadrado con 2", "Escribir [\"x\"; cuadrado(3); cuadrado(2)]"},
        {"Llamar a mover con discos - 1, origen, auxiliar, destino.", "Llamar mover [(- discos 1); origen; auxiliar; destino]"},
        {"Llamar a mover con 3, \"A\", \"C\", \"B\".", "Llamar mover [3; \"A\"; \"C\"; \"B\"]"},
        {"Llamar a mover con 3, \"A\" y guardar el resultado en R.", "Llamar mover ->r [3; \"A\"]"},
        {"Poner m en entero((bajo + alto) / 2)", "Asignar m [entero((/ (+ bajo alto) 2))]"},
        {"Mostrar raíz(16), abs(-3), redondear(3.6)", "Escribir [raiz(16); abs(-3); redondear(3.6)]"},
        {"Poner t en -7", "Asignar t [-7]"},
        {"Para pasada desde 1 hasta n - 1:\n    Mostrar pasada", "Para pasada [1; (- n 1)] {Escribir [pasada]}"},
        {"Para i desde 2 hasta 20 de 2 en 2:\n    Mostrar i", "Para i [2; 20; 2] {Escribir [i]}"},
        {"Mostrar mayúsculas de nombre", "Escribir [mayuscula(nombre)]"},
        {"Mostrar minúsculas de nombre", "Escribir [minuscula(nombre)]"},
        {"Si elemento j de datos es mayor que elemento (j + 1) de datos entonces:\n    Mostrar 1",
         "Si [(> elem(datos,j) elem(datos,(+ j 1)))] {Escribir [1]}"},
        {"Según x:\n    Si es 1:\n        Mostrar 1\n    Cuando es 2:\n        Si y > 1, mostrar 2\n        Si no, mostrar 3\n",
         "Segun [x] casos[1:{Escribir [1]}; 2:{Si [(> y 1)] {Escribir [2]} sino{Escribir [3]}}]"},
    };
    for (const auto& c : casos) ESPERAR_IGUAL(d1(c.f), std::string(c.esperado));
    ESPERAR_IGUAL(d1("Definir función f:\n    Devolver 0.\n"), std::string("\nfn DefinirFuncion f {Devolver [0]}"));
}

// ------------------------------------------------------------------ robustez (revision independiente)
namespace {
std::string repetir(const std::string& s, int n) {
    std::string r;
    r.reserve(s.size() * static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) r += s;
    return r;
}
bool hayMensaje(const R& r, const std::string& trozo) {
    for (const auto& d : r.diag)
        if (d.mensaje.find(trozo) != std::string::npos) return true;
    return false;
}
double segundos(std::chrono::steady_clock::time_point a) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
}
}  // namespace

PRUEBA("parser: expresiones planas larguisimas dan un error claro (sin desbordar la pila)") {
    const char* ops[] = {" + 1", " - 1", " * 1", " / 1", " & 1", " mas 1"};
    for (const char* op : ops) {
        R r = analizar("Poner x en 1" + repetir(op, 6000) + "\n");
        ESPERAR(r.errores() > 0);
        ESPERAR(hayMensaje(r, "demasiado larga"));
    }
    R y = analizar("Poner x en verdadero" + repetir(" y verdadero", 6000) + "\n");
    ESPERAR(hayMensaje(y, "demasiado larga"));
    R o = analizar("Poner x en falso" + repetir(" o falso", 6000) + "\n");
    ESPERAR(hayMensaje(o, "demasiado larga"));
    // una expresion larga pero razonable sigue funcionando, y el contador se reinicia en cada linea
    R ok = analizar(repetir("Poner x en 1" + repetir(" + 1", 250) + "\n", 5));
    ESPERAR_IGUAL(ok.errores(), 0);
    ESPERAR_IGUAL(ok.prog.instrucciones.size(), static_cast<size_t>(5));
}

PRUEBA("parser: cadenas largas de «Si no, si» se cortan con un mensaje que sugiere Según") {
    std::string f = "Si x es 0, mostrar 0.\n";
    for (int i = 1; i < 2000; ++i) f += "Si no, si x es " + std::to_string(i) + ", mostrar " + std::to_string(i) + ".\n";
    R r = analizar(f);
    ESPERAR(r.errores() > 0);
    ESPERAR(hayMensaje(r, "Según"));
    std::string g = "Si x es 0, mostrar 0.\n";
    for (int i = 1; i < 200; ++i) g += "Si no, si x es " + std::to_string(i) + ", mostrar " + std::to_string(i) + ".\n";
    ESPERAR_IGUAL(analizar(g).errores(), 0);
}

PRUEBA("parser: miles de lineas erroneas y lineas gigantes no hacen lento a sugerir()") {
    auto t0 = std::chrono::steady_clock::now();
    R r = analizar(repetir("blah bleh bluh 12345\n", 5000));
    ESPERAR_IGUAL(r.errores(), 5000);
    int con = 0;
    for (const auto& d : r.diag)
        if (!d.sugerencia.empty()) ++con;
    ESPERAR(con <= 20);
    ESPERAR(segundos(t0) < 2.0);
    t0 = std::chrono::steady_clock::now();
    std::string s = sugerir("mostar " + repetir("abcde ", 60000));
    ESPERAR(segundos(t0) < 1.0);
    ESPERAR(!s.empty());  // la primera palabra se parece a «Mostrar»
}

PRUEBA("parser: una funcion llamada como una predefinida avisa (sin ser error)") {
    const char* nombres[] = {"len", "largo", "tamano", "resto", "potencia", "longitud", "raiz"};
    for (const char* nm : nombres) {
        R r = analizar(std::string("Definir función ") + nm + " con a:\n    Devolver a.\n");
        ESPERAR_IGUAL(r.errores(), 0);
        bool aviso = false;
        for (const auto& d : r.diag)
            if (!d.esError && d.mensaje.find("coincide con una función predefinida") != std::string::npos) aviso = true;
        ESPERAR(aviso);
    }
    R normal = analizar("Definir función doble con a:\n    Devolver a * 2.\n");
    ESPERAR(normal.diag.empty());
}
