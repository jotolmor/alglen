// Pruebas del interprete (Programa construido a mano; no depende del parser)
#include <deque>
#include <string>
#include <vector>

#include "../motor/interprete.h"
#include "mini.h"

using namespace alglen;
using Clase = Nodo::Clase;

namespace {

// ---------- ayudas para construir el AST ----------
ExprPtr mk(Expr::Op op) {
    auto e = std::make_shared<Expr>();
    e->op = op;
    return e;
}
ExprPtr num(double n) { auto e = mk(Expr::Op::Num); e->num = n; return e; }
ExprPtr txt(const std::string& s) { auto e = mk(Expr::Op::Txt); e->txt = s; return e; }
ExprPtr lg(bool b) { auto e = mk(Expr::Op::Log); e->log = b; return e; }
ExprPtr var(const std::string& n) { auto e = mk(Expr::Op::Var); e->nombre = n; return e; }
ExprPtr bin(const std::string& op, ExprPtr a, ExprPtr b) {
    auto e = mk(Expr::Op::Bin); e->nombre = op; e->args = {a, b}; return e;
}
ExprPtr un(const std::string& op, ExprPtr a) {
    auto e = mk(Expr::Op::Un); e->nombre = op; e->args = {a}; return e;
}
ExprPtr llam(const std::string& f, std::vector<ExprPtr> a = {}) {
    auto e = mk(Expr::Op::Llamada); e->nombre = f; e->args = a; return e;
}
ExprPtr elem(const std::string& lista, ExprPtr i) {
    auto e = mk(Expr::Op::Elemento); e->args = {var(lista), i}; return e;
}
ExprPtr longi(ExprPtr a) { auto e = mk(Expr::Op::Longitud); e->args = {a}; return e; }

using Cuerpo = std::vector<Nodo>;
Nodo nodo(Clase c, int linea) { Nodo n; n.clase = c; n.linea = linea; return n; }
Nodo escribir(int l, std::vector<ExprPtr> es) { Nodo n = nodo(Clase::Escribir, l); n.exprs = es; return n; }
Nodo asignar(int l, const std::string& v, ExprPtr e) {
    Nodo n = nodo(Clase::Asignar, l); n.nombre = v; n.exprs = {e}; return n;
}
Nodo leer(int l, const std::string& v) { Nodo n = nodo(Clase::Leer, l); n.nombre = v; return n; }
Nodo si(int l, ExprPtr c, Cuerpo a, Cuerpo b = {}) {
    Nodo n = nodo(Clase::Si, l); n.exprs = {c}; n.cuerpo = a; n.sino = b; return n;
}
Nodo mientras(int l, ExprPtr c, Cuerpo b) { Nodo n = nodo(Clase::Mientras, l); n.exprs = {c}; n.cuerpo = b; return n; }
Nodo veces(int l, ExprPtr c, Cuerpo b) { Nodo n = nodo(Clase::RepetirVeces, l); n.exprs = {c}; n.cuerpo = b; return n; }
Nodo para(int l, const std::string& v, ExprPtr d, ExprPtr h, ExprPtr p, Cuerpo b) {
    Nodo n = nodo(Clase::Para, l); n.nombre = v; n.exprs = {d, h}; if (p) n.exprs.push_back(p); n.cuerpo = b; return n;
}
Nodo hasta(int l, ExprPtr c, Cuerpo b) { Nodo n = nodo(Clase::RepetirHasta, l); n.exprs = {c}; n.cuerpo = b; return n; }
Nodo crearLista(int l, const std::string& v, std::vector<ExprPtr> es) {
    Nodo n = nodo(Clase::CrearLista, l); n.nombre = v; n.exprs = es; return n;
}
Nodo agregar(int l, const std::string& v, ExprPtr e) {
    Nodo n = nodo(Clase::AgregarLista, l); n.nombre = v; n.exprs = {e}; return n;
}
Nodo quitar(int l, const std::string& v, ExprPtr i) {
    Nodo n = nodo(Clase::QuitarLista, l); n.nombre = v; n.exprs = {i}; return n;
}
Nodo asigElem(int l, const std::string& v, ExprPtr i, ExprPtr e) {
    Nodo n = nodo(Clase::AsignarElemento, l); n.nombre = v; n.exprs = {i, e}; return n;
}
Nodo devolver(int l, ExprPtr e = nullptr) {
    Nodo n = nodo(Clase::Devolver, l); if (e) n.exprs = {e}; return n;
}
Nodo llamar(int l, const std::string& f, std::vector<ExprPtr> a, const std::string& dest = "") {
    Nodo n = nodo(Clase::Llamar, l); n.nombre = f; n.exprs = a; n.destino = dest; return n;
}
Nodo detener(int l) { return nodo(Clase::Detener, l); }
Nodo segun(int l, ExprPtr v, std::vector<std::pair<ExprPtr, Cuerpo>> casos, Cuerpo otro = {}) {
    Nodo n = nodo(Clase::Segun, l); n.exprs = {v};
    for (auto& c : casos) n.casos.push_back({c.first, c.second});
    n.sino = otro;
    return n;
}
void funcion(Programa& p, const std::string& nombre, std::vector<std::string> params, Cuerpo c, int linea = 1) {
    Nodo n = nodo(Clase::DefinirFuncion, linea);
    n.nombre = nombre; n.params = params; n.cuerpo = c;
    p.funciones[nombre] = n;
}

// ---------- entrada/salida falsa ----------
struct ESFalsa : EntradaSalida {
    std::vector<std::string> salida;
    std::deque<std::string> entrada;
    std::vector<std::string> preguntas;
    bool leer(const std::string& p, std::string& r) override {
        preguntas.push_back(p);
        if (entrada.empty()) return false;
        r = entrada.front();
        entrada.pop_front();
        return true;
    }
    void escribir(const std::string& t) override { salida.push_back(t); }
};

Programa prog(Cuerpo c) { Programa p; p.instrucciones = c; return p; }

// Ejecuta un programa completo y devuelve la salida.
struct Corrida {
    ESFalsa es;
    Programa p;
    std::unique_ptr<Interprete> in;
    explicit Corrida(Programa pr, std::vector<std::string> entrada = {}) : p(std::move(pr)) {
        for (auto& e : entrada) es.entrada.push_back(e);
        in.reset(new Interprete(p, es));
        in->ejecutarTodo();
    }
};

std::string unir(const std::vector<std::string>& v) {
    std::string r;
    for (size_t i = 0; i < v.size(); ++i) { if (i) r += "|"; r += v[i]; }
    return r;
}
bool contiene(const std::string& s, const std::string& sub) { return s.find(sub) != std::string::npos; }

}  // namespace

PRUEBA("interprete: asignacion y aritmetica con precedencia del AST") {
    Corrida c(prog({
        asignar(1, "a", bin("+", num(2), bin("*", num(3), num(4)))),       // 2+3*4 = 14
        asignar(2, "b", bin("*", bin("+", num(2), num(3)), num(4))),       // (2+3)*4 = 20
        asignar(3, "c", bin("-", bin("/", num(10), num(4)), num(1))),      // 1.5
        asignar(4, "d", bin("%", num(17), num(5))),                        // 2
        asignar(5, "e", bin("^", num(2), num(10))),                        // 1024
        asignar(6, "f", un("-", var("a"))),                                // -14
        escribir(7, {var("a"), var("b"), var("c"), var("d"), var("e"), var("f")}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("14 20 1.5 2 1024 -14"));
    ESPERAR(c.in->termino());
    ESPERAR_IGUAL(c.in->lineaActual(), 0);
}

PRUEBA("interprete: texto, concatenacion y comparaciones") {
    Corrida c(prog({
        asignar(1, "n", txt("Ana")),
        escribir(2, {bin("+", txt("Hola "), var("n"))}),
        escribir(3, {bin("&", txt("n="), num(3))}),
        escribir(4, {bin("+", txt("v"), num(2))}),
        escribir(5, {bin("<", txt("abc"), txt("abd")), bin("==", txt("a"), txt("a")), bin("!=", num(1), num(2))}),
        escribir(6, {bin("==", txt("3"), num(3))}),  // texto vs numero: no son iguales
        escribir(7, {bin("y", lg(true), lg(false)), bin("o", lg(true), lg(false)), un("no", lg(false))}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida[0], std::string("Hola Ana"));
    ESPERAR_IGUAL(c.es.salida[1], std::string("n=3"));
    ESPERAR_IGUAL(c.es.salida[2], std::string("v2"));
    ESPERAR_IGUAL(c.es.salida[3], std::string("verdadero verdadero verdadero"));
    ESPERAR_IGUAL(c.es.salida[4], std::string("falso"));
    ESPERAR_IGUAL(c.es.salida[5], std::string("falso verdadero verdadero"));
}

PRUEBA("interprete: Si / Si no") {
    Corrida c(prog({
        asignar(1, "x", num(7)),
        si(2, bin(">", var("x"), num(5)), {escribir(3, {txt("grande")})}, {escribir(5, {txt("chico")})}),
        si(6, bin("<", var("x"), num(5)), {escribir(7, {txt("menor")})},
           {si(9, bin("==", var("x"), num(7)), {escribir(10, {txt("siete")})}, {escribir(12, {txt("otro")})})}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("grande|siete"));
}

PRUEBA("interprete: Repetir 3 veces escribe 1, 2, 3 (una llamada por linea)") {
    Corrida c(prog({
        asignar(1, "i", num(0)),
        veces(2, num(3), {asignar(3, "i", bin("+", var("i"), num(1))), escribir(4, {var("i")})}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida.size(), static_cast<size_t>(3));
    ESPERAR_IGUAL(unir(c.es.salida), std::string("1|2|3"));
}

PRUEBA("interprete: Repetir 0 veces y cantidad negativa no iteran") {
    Corrida c(prog({veces(1, num(0), {escribir(2, {txt("x")})}), veces(3, num(-2), {escribir(4, {txt("y")})}),
                    escribir(5, {txt("fin")})}));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("fin"));
}

PRUEBA("interprete: Mientras") {
    Corrida c(prog({
        asignar(1, "n", num(3)),
        mientras(2, bin(">", var("n"), num(0)), {escribir(3, {var("n")}), asignar(4, "n", bin("-", var("n"), num(1)))}),
        escribir(5, {txt("listo")}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("3|2|1|listo"));
}

PRUEBA("interprete: Para con paso por defecto, negativo y sin iteraciones") {
    Corrida c(prog({
        para(1, "i", num(1), num(3), nullptr, {escribir(2, {var("i")})}),
        para(3, "j", num(10), num(4), num(-3), {escribir(4, {var("j")})}),
        para(5, "k", num(5), num(1), nullptr, {escribir(6, {txt("nunca")})}),   // desde>hasta, paso +
        para(7, "m", num(0), num(1), num(0.25), {escribir(8, {var("m")})}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("1|2|3|10|7|4|0|0.25|0.5|0.75|1"));
}

PRUEBA("interprete: Para con paso cero da error claro") {
    Corrida c(prog({para(1, "i", num(1), num(3), num(0), {escribir(2, {var("i")})})}));
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 1);
}

PRUEBA("interprete: Repetir hasta (al menos una vez)") {
    Corrida c(prog({
        asignar(1, "n", num(10)),
        hasta(2, bin(">", var("n"), num(5)), {escribir(3, {var("n")}), asignar(4, "n", bin("+", var("n"), num(1)))}),
        escribir(5, {var("n")}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("10|11"));
}

PRUEBA("interprete: Segun con casos y caso por defecto") {
    auto prueba = [](double v) {
        Corrida c(prog({
            asignar(1, "d", num(v)),
            segun(2, var("d"),
                  {{num(1), {escribir(3, {txt("uno")})}}, {num(2), {escribir(5, {txt("dos")})}}},
                  {escribir(7, {txt("otro")})}),
        }));
        return unir(c.es.salida);
    };
    ESPERAR_IGUAL(prueba(1), std::string("uno"));
    ESPERAR_IGUAL(prueba(2), std::string("dos"));
    ESPERAR_IGUAL(prueba(9), std::string("otro"));
    Corrida t(prog({segun(1, txt("2"), {{num(2), {escribir(2, {txt("num")})}}}, {escribir(3, {txt("no coincide")})})}));
    ESPERAR_IGUAL(unir(t.es.salida), std::string("no coincide"));  // "2" != 2
}

PRUEBA("interprete: listas (crear, agregar, quitar, elemento, asignar elemento, longitud)") {
    Corrida c(prog({
        crearLista(1, "L", {num(10), num(20), num(30)}),
        agregar(2, "L", num(40)),
        asigElem(3, "L", num(1), num(99)),
        quitar(4, "L", num(2)),
        escribir(5, {var("L")}),
        escribir(6, {elem("L", num(2)), longi(var("L"))}),
        crearLista(7, "V", {}),
        escribir(8, {longi(var("V")), longi(txt("hola"))}),
        asignar(9, "s", num(0)),
        para(10, "i", num(1), longi(var("L")), nullptr, {asignar(11, "s", bin("+", var("s"), elem("L", var("i"))))}),
        escribir(12, {var("s")}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida[0], std::string("[99, 30, 40]"));
    ESPERAR_IGUAL(c.es.salida[1], std::string("30 3"));
    ESPERAR_IGUAL(c.es.salida[2], std::string("0 4"));
    ESPERAR_IGUAL(c.es.salida[3], std::string("169"));
}

PRUEBA("interprete: invertir lista (varios elementos, uno solo y vacia)") {
    auto inv = [](int l, const std::string& v) { Nodo n = nodo(Clase::InvertirLista, l); n.nombre = v; return n; };
    Corrida c(prog({
        crearLista(1, "L", {num(1), num(2), num(3)}), inv(2, "L"), escribir(3, {var("L")}),
        crearLista(4, "U", {num(7)}), inv(5, "U"), escribir(6, {var("U")}),
        crearLista(7, "V", {}), inv(8, "V"), escribir(9, {var("V")}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida[0], std::string("[3, 2, 1]"));
    ESPERAR_IGUAL(c.es.salida[1], std::string("[7]"));
    ESPERAR_IGUAL(c.es.salida[2], std::string("[]"));
    Corrida e(prog({crearLista(1, "L", {}), inv(2, "X")}));
    ESPERAR(e.in->huboError());
}

PRUEBA("interprete: factorial(5)=120 recursivo (llamada dentro de expresion)") {
    Programa p;
    funcion(p, "factorial", {"n"}, {
        si(2, bin("<=", var("n"), num(1)), {devolver(3, num(1))}),
        devolver(4, bin("*", var("n"), llam("factorial", {bin("-", var("n"), num(1))}))),
    });
    p.instrucciones = {
        asignar(6, "r", llam("factorial", {num(5)})),
        escribir(7, {var("r")}),
        llamar(8, "factorial", {num(6)}, "q"),
        escribir(9, {var("q")}),
    };
    Corrida c(p);
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("120|720"));
}

PRUEBA("interprete: fibonacci con dos llamadas en la misma expresion") {
    Programa p;
    funcion(p, "fib", {"n"}, {
        si(2, bin("<", var("n"), num(2)), {devolver(3, var("n"))}),
        devolver(4, bin("+", llam("fib", {bin("-", var("n"), num(1))}), llam("fib", {bin("-", var("n"), num(2))}))),
    });
    p.instrucciones = {escribir(6, {llam("fib", {num(15)})})};
    Corrida c(p);
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("610"));
}

PRUEBA("interprete: funcion con varios parametros, locales aisladas y sin retorno") {
    Programa p;
    funcion(p, "suma", {"a", "b"}, {asignar(2, "t", bin("+", var("a"), var("b"))), devolver(3, var("t"))});
    funcion(p, "saludar", {"n"}, {escribir(5, {txt("Hola"), var("n")})});
    p.instrucciones = {
        asignar(7, "t", num(1)),
        llamar(8, "suma", {num(3), num(4)}, "r"),
        llamar(9, "saludar", {txt("Eva")}),
        escribir(10, {var("r"), var("t")}),  // t global sigue valiendo 1
    };
    Corrida c(p);
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("Hola Eva|7 1"));
}

PRUEBA("interprete: funcion sin Devolver usada como valor da error con la linea de la llamada") {
    Programa p;
    funcion(p, "nada", {}, {asignar(2, "x", num(1))});
    p.instrucciones = {asignar(4, "r", llam("nada"))};
    Corrida c(p);
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 4);
}

PRUEBA("interprete: Detener termina el programa (incluso dentro de una funcion)") {
    Programa p;
    funcion(p, "f", {}, {escribir(2, {txt("en f")}), detener(3), escribir(4, {txt("no")})});
    p.instrucciones = {escribir(6, {txt("antes")}), llamar(7, "f", {}), escribir(8, {txt("despues")})};
    Corrida c(p);
    ESPERAR(!c.in->huboError());
    ESPERAR(c.in->termino());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("antes|en f"));
}

PRUEBA("interprete: paso a paso avanza una instruccion y lineaActual coincide") {
    ESFalsa es;
    Programa p = prog({
        asignar(1, "x", num(1)),
        si(2, bin(">", var("x"), num(0)), {escribir(3, {txt("pos")})}, {escribir(5, {txt("neg")})}),
        veces(6, num(2), {asignar(7, "x", bin("+", var("x"), num(1)))}),
        escribir(8, {var("x")}),
    });
    Interprete in(p, es);
    ESPERAR_IGUAL(in.lineaActual(), 1);
    ESPERAR(in.paso());   // x = 1
    ESPERAR_IGUAL(in.lineaActual(), 2);
    ESPERAR(in.variables().count("x") == 1);
    ESPERAR_IGUAL(in.variables().at("x").num, 1.0);
    ESPERAR(in.paso());   // Si -> entra a "entonces"
    ESPERAR_IGUAL(in.lineaActual(), 3);
    ESPERAR(es.salida.empty());
    ESPERAR(in.paso());   // Escribir pos
    ESPERAR_IGUAL(es.salida.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(in.lineaActual(), 6);
    ESPERAR(in.paso());   // entra al bucle (1a comprobacion)
    ESPERAR_IGUAL(in.lineaActual(), 7);
    ESPERAR(in.paso());   // x = x + 1
    ESPERAR_IGUAL(in.lineaActual(), 6);  // vuelve a comprobar el bucle
    ESPERAR(in.paso());
    ESPERAR_IGUAL(in.lineaActual(), 7);
    ESPERAR(in.paso());
    ESPERAR_IGUAL(in.lineaActual(), 6);  // ultima comprobacion
    ESPERAR(in.paso());                  // sale del bucle
    ESPERAR_IGUAL(in.lineaActual(), 8);
    ESPERAR_IGUAL(in.variables().at("x").num, 3.0);
    ESPERAR(in.paso());   // escribir
    ESPERAR(in.termino());
    ESPERAR_IGUAL(in.lineaActual(), 0);
    ESPERAR(!in.paso());  // ya termino
    ESPERAR(!in.huboError());
    // reiniciar
    in.reiniciar();
    ESPERAR_IGUAL(in.lineaActual(), 1);
    ESPERAR(in.variables().empty());
    ESPERAR(!in.termino());
}

PRUEBA("interprete: paso a paso entra en funciones y variables() muestra el ambito actual") {
    ESFalsa es;
    Programa p;
    funcion(p, "doble", {"v"}, {devolver(2, bin("*", var("v"), num(2)))}, 1);
    p.instrucciones = {asignar(4, "g", num(5)), asignar(5, "r", llam("doble", {var("g")})), escribir(6, {var("r")})};
    Interprete in(p, es);
    ESPERAR(in.paso());  // g = 5
    ESPERAR_IGUAL(in.lineaActual(), 5);
    ESPERAR(in.paso());  // empieza la llamada: ahora dentro de doble
    ESPERAR_IGUAL(in.lineaActual(), 2);
    ESPERAR(in.variables().count("v") == 1);
    ESPERAR(in.variables().count("g") == 0);
    ESPERAR(in.paso());  // Devolver
    ESPERAR_IGUAL(in.lineaActual(), 5);  // vuelve a terminar la asignacion
    ESPERAR(in.variables().count("g") == 1);
    ESPERAR(in.paso());
    ESPERAR_IGUAL(in.variables().at("r").num, 10.0);
    ESPERAR_IGUAL(in.lineaActual(), 6);
}

PRUEBA("interprete: Leer convierte numeros y deja texto; Escribir usa una llamada por instruccion") {
    Corrida c(prog({
        leer(1, "a"), leer(2, "b"), leer(3, "c"),
        escribir(4, {bin("+", var("a"), num(1)), var("b"), var("c")}),
        escribir(5, {bin("==", var("a"), num(42))}),
    }), {"41", "hola mundo", "2,5"});
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida.size(), static_cast<size_t>(2));
    ESPERAR_IGUAL(c.es.salida[0], std::string("42 hola mundo 2.5"));
    ESPERAR_IGUAL(c.es.salida[1], std::string("falso"));
}

PRUEBA("interprete: Leer usa la pregunta como prompt") {
    Nodo l = leer(1, "x");
    l.exprs = {txt("Tu edad:")};
    Corrida c(prog({l}), {"5"});
    ESPERAR_IGUAL(c.es.preguntas.size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(c.es.preguntas[0], std::string("Tu edad:"));
}

PRUEBA("interprete: funciones predefinidas") {
    Corrida c(prog({
        escribir(1, {llam("raiz", {num(16)}), llam("abs", {num(-3)}), llam("redondear", {num(2.6)}),
                     llam("entero", {num(-2.9)})}),
        escribir(2, {llam("redondear", {num(3.14159), num(2)}), llam("longitud", {txt("hola")})}),
        escribir(3, {llam("mayuscula", {txt("hola ñandú")}), llam("minuscula", {txt("ÁBC")})}),
        escribir(4, {llam("texto", {num(5)}), llam("numero", {txt("7.5")})}),
        escribir(5, {bin("==", llam("texto", {num(5)}), txt("5"))}),
        asignar(6, "a", llam("aleatorio", {num(3), num(5)})),
        escribir(7, {bin("y", bin(">=", var("a"), num(3)), bin("<=", var("a"), num(5)))}),
        escribir(8, {bin("+", llam("raíz", {num(9)}), llam("número", {txt("1")}))}),
    }));
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(c.es.salida[0], std::string("4 3 3 -2"));
    ESPERAR_IGUAL(c.es.salida[1], std::string("3.14 4"));
    ESPERAR_IGUAL(c.es.salida[2], std::string("HOLA ÑANDÚ ábc"));
    ESPERAR_IGUAL(c.es.salida[3], std::string("5 7.5"));
    ESPERAR_IGUAL(c.es.salida[4], std::string("verdadero"));
    ESPERAR_IGUAL(c.es.salida[5], std::string("verdadero"));
    ESPERAR_IGUAL(c.es.salida[6], std::string("4"));
}

PRUEBA("interprete: aleatorio dentro de una expresion con llamada es coherente al reevaluar") {
    Programa p;
    funcion(p, "uno", {}, {devolver(2, num(1))});
    p.instrucciones = {
        asignar(4, "r", bin("-", bin("+", llam("aleatorio", {num(1), num(1000000)}), llam("uno")),
                            llam("aleatorio", {num(1), num(1)}))),
        asignar(5, "ok", bin(">", var("r"), num(0))),
    };
    Corrida c(p);
    ESPERAR(!c.in->huboError());
    ESPERAR(c.in->variables().at("ok").log);
}

// ---------------- Review Focus ----------------

PRUEBA("interprete: 10 entre 0 -> error en espanol con linea, sin colgar") {
    Corrida c(prog({asignar(1, "a", num(1)), asignar(2, "x", bin("/", num(10), num(0))), escribir(3, {txt("no")})}));
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(contiene(c.in->error().mensaje, "cero"));
    ESPERAR(c.in->error().esError);
    ESPERAR(c.es.salida.empty());
    ESPERAR(!c.in->paso());  // tras el error paso() devuelve false
    Corrida m(prog({asignar(1, "x", bin("%", num(10), num(0)))}));
    ESPERAR(m.in->huboError());
}

PRUEBA("interprete: raiz de negativo -> error con linea") {
    Corrida c(prog({escribir(1, {txt("a")}), asignar(2, "x", llam("raiz", {num(-4)}))}));
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(contiene(c.in->error().mensaje, "raíz"));
    ESPERAR_IGUAL(c.es.salida.size(), static_cast<size_t>(1));
}

PRUEBA("interprete: Mientras verdadero corta en limite_pasos") {
    ESFalsa es;
    Programa p = prog({asignar(1, "n", num(0)), mientras(2, lg(true), {asignar(3, "n", bin("+", var("n"), num(1)))})});
    Interprete in(p, es);
    ESPERAR_IGUAL(in.limite_pasos, 1000000L);
    in.ejecutarTodo();
    ESPERAR(in.huboError());
    ESPERAR(contiene(in.error().mensaje, "bucle infinito"));
    ESPERAR(contiene(in.error().mensaje, "1000000"));
    ESPERAR(in.error().linea == 2 || in.error().linea == 3);
    ESPERAR(in.termino());
    // limite personalizado
    ESFalsa es2;
    Interprete in2(p, es2);
    in2.limite_pasos = 50;
    in2.ejecutarTodo();
    ESPERAR(in2.huboError());
    ESPERAR(contiene(in2.error().mensaje, "50 pasos"));
    // bucle con cuerpo vacio tambien se corta
    ESFalsa es3;
    Programa p3 = prog({mientras(1, lg(true), {})});
    Interprete in3(p3, es3);
    in3.limite_pasos = 100;
    in3.ejecutarTodo();
    ESPERAR(in3.huboError());
}

PRUEBA("interprete: entrada 'abc' donde se espera un numero -> error claro, sin crash") {
    Corrida c(prog({leer(1, "n"), asignar(2, "d", bin("*", var("n"), num(2))), escribir(3, {var("d")})}), {"abc"});
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(contiene(c.in->error().mensaje, "abc"));
    ESPERAR(contiene(c.in->error().mensaje, "número"));
    ESPERAR(c.es.salida.empty());
    // el texto numerico por si solo se convierte
    Corrida ok(prog({leer(1, "n"), escribir(2, {bin("*", var("n"), num(2))})}), {"  21 "});
    ESPERAR_IGUAL(unir(ok.es.salida), std::string("42"));
    // numero("abc") tambien da error claro
    Corrida n(prog({escribir(1, {llam("numero", {txt("abc")})})}));
    ESPERAR(n.in->huboError());
}

PRUEBA("interprete: factorial(5000) -> Recursion demasiado profunda controlada") {
    Programa p;
    funcion(p, "factorial", {"n"}, {
        si(2, bin("<=", var("n"), num(1)), {devolver(3, num(1))}),
        devolver(4, bin("*", var("n"), llam("factorial", {bin("-", var("n"), num(1))}))),
    });
    p.instrucciones = {escribir(6, {llam("factorial", {num(5000)})})};
    Corrida c(p);
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "Recursión demasiado profunda"));
    ESPERAR(c.in->error().linea == 4 || c.in->error().linea == 6);
    ESPERAR(c.es.salida.empty());
    // con profundidad suficiente funciona
    ESFalsa es;
    Programa q = p;
    q.instrucciones = {escribir(6, {llam("factorial", {num(100)})})};
    Interprete in(q, es);
    in.profundidad_max = 150;
    in.ejecutarTodo();
    ESPERAR(!in.huboError());
    ESPERAR_IGUAL(es.salida.size(), static_cast<size_t>(1));
}

PRUEBA("interprete: recursion infinita como sentencia Llamar tambien se controla") {
    Programa p;
    funcion(p, "f", {}, {llamar(2, "f", {})});
    p.instrucciones = {llamar(4, "f", {})};
    Corrida c(p);
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "Recursión demasiado profunda"));
}

PRUEBA("interprete: indice fuera de rango -> error claro con linea") {
    Corrida c(prog({crearLista(1, "L", {num(1), num(2), num(3)}), escribir(2, {elem("L", num(4))})}));
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(contiene(c.in->error().mensaje, "4"));
    ESPERAR(contiene(c.in->error().mensaje, "3 elementos"));
    Corrida c0(prog({crearLista(1, "L", {num(1)}), escribir(2, {elem("L", num(0))})}));
    ESPERAR(c0.in->huboError());
    Corrida c2(prog({crearLista(1, "L", {num(1)}), asigElem(2, "L", num(2), num(5))}));
    ESPERAR(c2.in->huboError());
    ESPERAR_IGUAL(c2.in->error().linea, 2);
    Corrida c3(prog({crearLista(1, "L", {}), quitar(2, "L", num(1))}));
    ESPERAR(c3.in->huboError());
    ESPERAR(contiene(c3.in->error().mensaje, "vacía"));
    Corrida c4(prog({crearLista(1, "L", {num(1)}), escribir(2, {elem("L", num(1.5))})}));
    ESPERAR(c4.in->huboError());
}

PRUEBA("interprete: fin de entrada -> error 'no hay mas datos'") {
    Corrida c(prog({leer(1, "a"), leer(2, "b")}), {"1"});
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(contiene(c.in->error().mensaje, "No hay más datos"));
}

PRUEBA("interprete: errores varios (variable sin valor, funcion inexistente, tipos)") {
    Corrida a(prog({escribir(1, {var("x")})}));
    ESPERAR(a.in->huboError());
    ESPERAR_IGUAL(a.in->error().mensaje, std::string("La variable 'x' no tiene valor todavía"));
    ESPERAR_IGUAL(a.in->error().linea, 1);
    Corrida b(prog({asignar(1, "x", llam("inventada", {num(1)}))}));
    ESPERAR(b.in->huboError());
    ESPERAR(contiene(b.in->error().mensaje, "inventada"));
    Corrida c(prog({asignar(1, "x", bin("-", txt("a"), num(1)))}));
    ESPERAR(c.in->huboError());
    Corrida d(prog({asignar(1, "x", bin("<", txt("a"), num(1)))}));
    ESPERAR(d.in->huboError());
    Corrida e(prog({si(1, num(1), {escribir(2, {txt("x")})})}));
    ESPERAR(e.in->huboError());  // condicion no logica
    Corrida g(prog({llamar(1, "noexiste", {})}));
    ESPERAR(g.in->huboError());
    Corrida h(prog({asignar(1, "x", num(1)), agregar(2, "x", num(2))}));
    ESPERAR(h.in->huboError());
    Programa p;
    funcion(p, "f", {"a"}, {devolver(2, var("a"))});
    p.instrucciones = {llamar(4, "f", {num(1), num(2)}, "r")};
    Corrida i(p);
    ESPERAR(i.in->huboError());
    ESPERAR_IGUAL(i.in->error().linea, 4);
}

PRUEBA("interprete: error dentro de una funcion lleva la linea de la instruccion que fallo") {
    Programa p;
    funcion(p, "mal", {"n"}, {asignar(2, "x", bin("/", var("n"), num(0)))});
    p.instrucciones = {llamar(4, "mal", {num(3)})};
    Corrida c(p);
    ESPERAR(c.in->huboError());
    ESPERAR_IGUAL(c.in->error().linea, 2);
    ESPERAR(c.in->variables().count("n") == 1);  // el ambito donde fallo sigue visible
}

PRUEBA("interprete: ejemplo completo promedio con entrada") {
    Corrida c(prog({
        leer(1, "cantidad"),
        asignar(2, "suma", num(0)),
        para(3, "i", num(1), var("cantidad"), nullptr, {leer(4, "nota"), asignar(5, "suma", bin("+", var("suma"), var("nota")))}),
        asignar(6, "promedio", bin("/", var("suma"), var("cantidad"))),
        si(7, bin(">=", var("promedio"), num(5)), {escribir(8, {txt("Aprobado")})}, {escribir(10, {txt("Reprobado")})}),
        escribir(11, {txt("El promedio es"), var("promedio")}),
    }), {"3", "6", "7", "8"});
    ESPERAR(!c.in->huboError());
    ESPERAR_IGUAL(unir(c.es.salida), std::string("Aprobado|El promedio es 7"));
}

// ---------- regresiones: topes de memoria, profundidad, rangos ----------

PRUEBA("interprete: texto que se duplica en bucle da error de memoria legible (no bad_alloc)") {
    Corrida c(prog({
        asignar(1, "t", txt("abcdefgh")),
        veces(2, num(40), {asignar(3, "t", bin("&", var("t"), var("t")))}),
    }));
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "demasiado largo"));
    ESPERAR_IGUAL(c.in->error().linea, 3);
    Corrida d(prog({
        asignar(1, "t", txt("abcdefgh")),
        veces(2, num(40), {asignar(3, "t", bin("+", var("t"), var("t")))}),
    }));
    ESPERAR(d.in->huboError());
    ESPERAR(contiene(d.in->error().mensaje, "demasiado largo"));
}

PRUEBA("interprete: listas enormes (agregar, concatenar, crear) dan error legible") {
    // el limite de pasos (1 000 000) se alcanza antes que el de elementos; con mas pasos salta el tope
    Programa p = prog({
        crearLista(1, "l", {num(1)}),
        veces(2, num(40), {asignar(3, "l", bin("+", var("l"), var("l")))}),
    });
    Corrida b(p);
    ESPERAR(b.in->huboError());
    ESPERAR(contiene(b.in->error().mensaje, "demasiado grande"));
    Programa q = prog({
        crearLista(1, "l", {num(1)}),
        mientras(2, lg(true), {agregar(3, "l", num(1))}),
    });
    ESFalsa es;
    Interprete in(q, es);
    in.limite_pasos = 5000000;
    in.ejecutarTodo();
    ESPERAR(in.huboError());
    ESPERAR(contiene(in.error().mensaje, "demasiado grande"));
    ESPERAR_IGUAL(in.error().linea, 3);
}

PRUEBA("interprete: listas anidadas muy profundas se limitan a 100 niveles") {
    Corrida c(prog({
        crearLista(1, "l", {}),
        para(2, "i", num(1), num(100000), nullptr, {crearLista(3, "l", {var("l")})}),
    }));
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "profundidad"));
    ESPERAR_IGUAL(c.in->error().linea, 3);
    // agregar una lista a si misma tambien se limita
    Corrida d(prog({
        crearLista(1, "l", {}),
        para(2, "i", num(1), num(100000), nullptr, {agregar(3, "l", var("l"))}),
    }));
    ESPERAR(d.in->huboError());
    ESPERAR(!d.in->error().mensaje.empty());
    // y la doble copia (l = [l, l]) se detiene por tamano o profundidad sin agotar memoria
    Corrida e(prog({
        crearLista(1, "l", {}),
        para(2, "i", num(1), num(100), nullptr, {crearLista(3, "l", {var("l"), var("l")})}),
    }));
    ESPERAR(e.in->huboError());
    // la profundidad normal sigue funcionando
    Corrida g(prog({
        crearLista(1, "l", {}),
        para(2, "i", num(1), num(50), nullptr, {crearLista(3, "l", {var("l")})}),
        escribir(4, {longi(var("l"))}),
    }));
    ESPERAR(!g.in->huboError());
}

PRUEBA("interprete: Repetir con un numero gigante termina como bucle infinito, no en silencio") {
    Corrida c(prog({veces(1, num(3000000000.0), {asignar(2, "x", num(1))}), escribir(3, {txt("fin")})}));
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "bucle infinito"));
    Corrida d(prog({veces(1, num(1e300), {asignar(2, "x", num(1))})}));
    ESPERAR(d.in->huboError());
    ESPERAR(contiene(d.in->error().mensaje, "bucle infinito"));
    Corrida e(prog({veces(1, num(3), {escribir(2, {txt("a")})})}));
    ESPERAR(!e.in->huboError());
    ESPERAR_IGUAL(e.es.salida.size(), static_cast<size_t>(3));
}

PRUEBA("interprete: aleatorio valida el rango antes de convertir") {
    Corrida c(prog({asignar(1, "x", llam("aleatorio", {num(1), num(1e300)}))}));
    ESPERAR(c.in->huboError());
    ESPERAR(contiene(c.in->error().mensaje, "demasiado grandes"));
    Corrida d(prog({asignar(1, "x", llam("aleatorio", {num(-1e300), num(5)}))}));
    ESPERAR(d.in->huboError());
    Corrida e(prog({asignar(1, "x", llam("aleatorio", {num(3), num(3)})), escribir(2, {var("x")})}));
    ESPERAR(!e.in->huboError());
    ESPERAR_IGUAL(unir(e.es.salida), std::string("3"));
}
