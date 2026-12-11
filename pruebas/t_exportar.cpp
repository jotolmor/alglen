// Pruebas de los exportadores C++ / Python (Task 5).
// Los programas se construyen a mano (sin depender del parser). El codigo generado se escribe en
// build/tmp_export/, se compila de verdad (g++ -fsyntax-only / py_compile) y los programas
// pequenos tambien se EJECUTAN y se compara su salida.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../motor/exportar.h"
#include "mini.h"

using namespace alglen;
using Op = Expr::Op;
using Clase = Nodo::Clase;

namespace {

// ------------------------------------------------------------------ constructores de AST
ExprPtr mk(Op op) {
    auto e = std::make_shared<Expr>();
    e->op = op;
    return e;
}
ExprPtr num(double n) { auto e = mk(Op::Num); e->num = n; return e; }
ExprPtr txt(const std::string& t) { auto e = mk(Op::Txt); e->txt = t; return e; }
ExprPtr logico(bool b) { auto e = mk(Op::Log); e->log = b; return e; }
ExprPtr var(const std::string& n) { auto e = mk(Op::Var); e->nombre = n; return e; }
ExprPtr bin(const std::string& o, ExprPtr a, ExprPtr b) {
    auto e = mk(Op::Bin);
    e->nombre = o;
    e->args = {a, b};
    return e;
}
ExprPtr un(const std::string& o, ExprPtr a) {
    auto e = mk(Op::Un);
    e->nombre = o;
    e->args = {a};
    return e;
}
ExprPtr llam(const std::string& f, std::vector<ExprPtr> a) {
    auto e = mk(Op::Llamada);
    e->nombre = f;
    e->args = std::move(a);
    return e;
}
ExprPtr elem(ExprPtr l, ExprPtr i) {
    auto e = mk(Op::Elemento);
    e->args = {l, i};
    return e;
}
ExprPtr lon(ExprPtr x) {
    auto e = mk(Op::Longitud);
    e->args = {x};
    return e;
}

Nodo nodo(Clase c, const std::string& texto) {
    Nodo n;
    n.clase = c;
    n.textoOriginal = texto;
    return n;
}
Nodo escribir(std::vector<ExprPtr> es, const std::string& t = "Mostrar") {
    Nodo n = nodo(Clase::Escribir, t);
    n.exprs = std::move(es);
    return n;
}
Nodo asignar(const std::string& v, ExprPtr e, const std::string& t = "Poner") {
    Nodo n = nodo(Clase::Asignar, t);
    n.nombre = v;
    n.exprs = {e};
    return n;
}
Nodo leer(const std::string& v, ExprPtr pregunta = nullptr) {
    Nodo n = nodo(Clase::Leer, "Leer " + v);
    n.nombre = v;
    if (pregunta) n.exprs = {pregunta};
    return n;
}
Nodo si(ExprPtr c, std::vector<Nodo> cuerpo, std::vector<Nodo> sino = {}) {
    Nodo n = nodo(Clase::Si, "Si condicion entonces");
    n.exprs = {c};
    n.cuerpo = std::move(cuerpo);
    n.sino = std::move(sino);
    return n;
}
Nodo mientras(ExprPtr c, std::vector<Nodo> cuerpo) {
    Nodo n = nodo(Clase::Mientras, "Mientras condicion");
    n.exprs = {c};
    n.cuerpo = std::move(cuerpo);
    return n;
}
Nodo veces(ExprPtr c, std::vector<Nodo> cuerpo) {
    Nodo n = nodo(Clase::RepetirVeces, "Repetir veces");
    n.exprs = {c};
    n.cuerpo = std::move(cuerpo);
    return n;
}
Nodo para(const std::string& v, ExprPtr d, ExprPtr h, ExprPtr paso, std::vector<Nodo> cuerpo) {
    Nodo n = nodo(Clase::Para, "Para " + v);
    n.nombre = v;
    n.exprs = {d, h};
    if (paso) n.exprs.push_back(paso);
    n.cuerpo = std::move(cuerpo);
    return n;
}
Nodo hasta(ExprPtr c, std::vector<Nodo> cuerpo) {
    Nodo n = nodo(Clase::RepetirHasta, "Repetir hasta que");
    n.exprs = {c};
    n.cuerpo = std::move(cuerpo);
    return n;
}
Nodo lista(const std::string& v, std::vector<ExprPtr> es) {
    Nodo n = nodo(Clase::CrearLista, "Crear la lista " + v);
    n.nombre = v;
    n.exprs = std::move(es);
    return n;
}
Nodo agregar(const std::string& v, ExprPtr e) {
    Nodo n = nodo(Clase::AgregarLista, "Agregar a " + v);
    n.nombre = v;
    n.exprs = {e};
    return n;
}
Nodo quitar(const std::string& v, ExprPtr i) {
    Nodo n = nodo(Clase::QuitarLista, "Quitar de " + v);
    n.nombre = v;
    n.exprs = {i};
    return n;
}
Nodo ponerElem(const std::string& v, ExprPtr i, ExprPtr x) {
    Nodo n = nodo(Clase::AsignarElemento, "Poner en el elemento de " + v);
    n.nombre = v;
    n.exprs = {i, x};
    return n;
}
Nodo devolver(ExprPtr e = nullptr) {
    Nodo n = nodo(Clase::Devolver, "Devolver");
    if (e) n.exprs = {e};
    return n;
}
Nodo detener() { return nodo(Clase::Detener, "Terminar"); }
Nodo llamar(const std::string& f, std::vector<ExprPtr> a, const std::string& destino = "") {
    Nodo n = nodo(Clase::Llamar, "Llamar a " + f);
    n.nombre = f;
    n.exprs = std::move(a);
    n.destino = destino;
    return n;
}
Nodo segun(ExprPtr v, std::vector<std::pair<ExprPtr, std::vector<Nodo>>> casos, std::vector<Nodo> otro) {
    Nodo n = nodo(Clase::Segun, "Segun valor");
    n.exprs = {v};
    for (auto& c : casos) {
        Nodo::Caso k;
        k.valor = c.first;
        k.cuerpo = c.second;
        n.casos.push_back(k);
    }
    n.sino = std::move(otro);
    return n;
}
void funcion(Programa& p, const std::string& nombre, std::vector<std::string> params, std::vector<Nodo> cuerpo) {
    Nodo n = nodo(Clase::DefinirFuncion, "Definir funcion " + nombre);
    n.nombre = nombre;
    n.params = std::move(params);
    n.cuerpo = std::move(cuerpo);
    p.funciones[nombre] = n;
}

// ------------------------------------------------------------------ entorno de compilacion
const char* kDir = "build/tmp_export";

std::string win(std::string s) {
#ifdef _WIN32
    for (char& c : s) if (c == '/') c = '\\';
#endif
    return s;
}

void crearDir() { std::filesystem::create_directories(kDir); }

void guardar(const std::string& ruta, const std::string& texto) {
    std::ofstream f(ruta, std::ios::binary);
    f << texto;
}

std::string leerArchivo(const std::string& ruta) {
    std::ifstream f(ruta, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::string sinCR(std::string s) {
    std::string r;
    for (char c : s)
        if (c != '\r') r += c;
    return r;
}

bool hayGpp() {
    static int estado = -1;
    if (estado < 0) {
        crearDir();
        estado = std::system(win("g++ --version > build/tmp_export/gpp.txt 2>&1").c_str()) == 0 ? 1 : 0;
        if (!estado) std::printf("    AVISO: g++ no esta disponible: se omite la compilacion real del C++\n");
    }
    return estado == 1;
}

// Primer interprete de Python 3 que funcione ("python", "py", "python3"); "" si no hay
std::string pythonCmd() {
    static bool probado = false;
    static std::string cmd;
    if (!probado) {
        probado = true;
        crearDir();
        for (const char* c : {"python", "py", "python3"}) {
            std::string orden = std::string(c) + " --version > " + win("build/tmp_export/py.txt") + " 2>&1";
            if (std::system(orden.c_str()) == 0 && leerArchivo("build/tmp_export/py.txt").find("Python 3") != std::string::npos) {
                cmd = c;
                break;
            }
        }
        if (cmd.empty()) std::printf("    AVISO: python no esta disponible: se omite la comprobacion de Python\n");
    }
    return cmd;
}

// Compila (solo sintaxis, con -Wall -Wextra) y exige 0 errores y 0 avisos
bool compilaCpp(const std::string& nombre, const std::string& codigo) {
    if (!hayGpp()) return true;
    std::string base = std::string(kDir) + "/" + nombre;
    guardar(base + ".cpp", codigo);
    std::string orden = "g++ -std=c++17 -Wall -Wextra -fsyntax-only " + win(base + ".cpp") + " > " + win(base + ".log") + " 2>&1";
    int r = std::system(orden.c_str());
    std::string log = leerArchivo(base + ".log");
    if (r != 0 || !log.empty()) {
        std::printf("    --- g++ (%s) ---\n%s\n", nombre.c_str(), log.substr(0, 1500).c_str());
        return false;
    }
    return true;
}

bool compilaPy(const std::string& nombre, const std::string& codigo) {
    std::string py = pythonCmd();
    if (py.empty()) return true;
    std::string base = std::string(kDir) + "/" + nombre;
    guardar(base + ".py", codigo);
    std::string orden = py + " -m py_compile " + win(base + ".py") + " > " + win(base + ".log") + " 2>&1";
    int r = std::system(orden.c_str());
    if (r != 0) {
        std::printf("    --- python (%s) ---\n%s\n", nombre.c_str(), leerArchivo(base + ".log").c_str());
        return false;
    }
    return true;
}

// Compila y ejecuta; devuelve la salida estandar. ok=false si no compila.
std::string ejecutaCpp(const std::string& nombre, const std::string& codigo, const std::string& entrada, bool& ok) {
    ok = true;
    if (!hayGpp()) return "";
    std::string base = std::string(kDir) + "/" + nombre;
    guardar(base + ".cpp", codigo);
    guardar(base + ".in", entrada);
    std::string orden = "g++ -std=c++17 -Wall -Wextra -o " + win(base + ".exe") + " " + win(base + ".cpp") + " > " + win(base + ".log") + " 2>&1";
    if (std::system(orden.c_str()) != 0 || !leerArchivo(base + ".log").empty()) {
        std::printf("    --- g++ (%s) ---\n%s\n", nombre.c_str(), leerArchivo(base + ".log").substr(0, 1500).c_str());
        ok = false;
        return "";
    }
    orden = win(base + ".exe") + " < " + win(base + ".in") + " > " + win(base + ".out") + " 2>&1";
    std::system(orden.c_str());
    return sinCR(leerArchivo(base + ".out"));
}

std::string ejecutaPy(const std::string& nombre, const std::string& codigo, const std::string& entrada, bool& ok) {
    ok = true;
    std::string py = pythonCmd();
    if (py.empty()) return "";
    std::string base = std::string(kDir) + "/" + nombre;
    guardar(base + ".py", codigo);
    guardar(base + "_py.in", entrada);
    std::string orden = "set PYTHONIOENCODING=utf-8&& " + py + " " + win(base + ".py") + " < " + win(base + "_py.in") + " > " + win(base + "_py.out") + " 2>&1";
    std::system(orden.c_str());
    return sinCR(leerArchivo(base + "_py.out"));
}

bool tiene(const std::string& t, const std::string& s) { return t.find(s) != std::string::npos; }

// Compila ambos y comprueba que no haya errores
void compilaAmbos(const std::string& nombre, const Programa& p) {
    ESPERAR(compilaCpp(nombre, exportarCpp(p)));
    ESPERAR(compilaPy(nombre, exportarPython(p)));
}

// Ejecuta ambos y compara con la salida esperada (C++ y Python deben coincidir con el interprete)
void ejecutaAmbos(const std::string& nombre, const Programa& p, const std::string& entrada, const std::string& esperado) {
    bool ok1 = true, ok2 = true;
    std::string c = ejecutaCpp(nombre, exportarCpp(p), entrada, ok1);
    ESPERAR(ok1);
    if (hayGpp() && ok1 && c != esperado) {
        std::printf("    C++ dio:      [%s]\n    se esperaba:  [%s]\n", c.c_str(), esperado.c_str());
        ESPERAR(c == esperado);
    }
    std::string y = ejecutaPy(nombre, exportarPython(p), entrada, ok2);
    ESPERAR(ok2);
    if (!pythonCmd().empty() && y != esperado) {
        std::printf("    Python dio:   [%s]\n    se esperaba:  [%s]\n", y.c_str(), esperado.c_str());
        ESPERAR(y == esperado);
    }
}

}  // namespace

// ================================================================== pruebas de contenido

PRUEBA("exportar: programa vacio") {
    Programa p;
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "int main()"));
    ESPERAR(tiene(c, "#include <iostream>"));
    ESPERAR(tiene(y, "def principal():"));
    ESPERAR(tiene(y, "pass"));
    compilaAmbos("vacio", p);
}

PRUEBA("exportar: titulo y comentarios con la frase original") {
    Programa p;
    p.titulo = "promedio de notas";
    p.instrucciones.push_back(asignar("x", num(1), "Poner x en 1."));
    p.instrucciones.push_back(escribir({var("x")}, "Mostrar x."));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "// Poner x en 1."));
    ESPERAR(tiene(c, "// Mostrar x."));
    ESPERAR(tiene(c, "promedio de notas"));
    ESPERAR(tiene(y, "# Poner x en 1."));
    ESPERAR(tiene(y, "# Mostrar x."));
    ESPERAR(tiene(y, "promedio de notas"));
    compilaAmbos("comentarios", p);
}

PRUEBA("exportar: programa lineal (compila y ejecuta)") {
    Programa p;
    p.instrucciones.push_back(escribir({txt("Hola"), txt("mundo")}));
    p.instrucciones.push_back(asignar("x", bin("+", num(2), bin("*", num(3), num(4)))));
    p.instrucciones.push_back(escribir({txt("x vale"), var("x")}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "double x = 0;"));
    ESPERAR(!tiene(c, "Val"));  // solo numeros y textos: sin tipo variante
    ejecutaAmbos("lineal", p, "", "Hola mundo\nx vale 14\n");
}

PRUEBA("exportar: Si / Si no, si / Si no") {
    Programa p;
    p.instrucciones.push_back(asignar("n", num(5)));
    Nodo b = si(bin(">", var("n"), num(10)), {escribir({txt("grande")})},
                {si(bin(">", var("n"), num(3)), {escribir({txt("mediano")})}, {escribir({txt("chico")})})});
    p.instrucciones.push_back(b);
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "if (n > 10) {"));
    ESPERAR(tiene(c, "} else if (n > 3) {"));
    ESPERAR(tiene(c, "} else {"));
    ESPERAR(tiene(y, "if n > 10:"));
    ESPERAR(tiene(y, "elif n > 3:"));
    ESPERAR(tiene(y, "else:"));
    ejecutaAmbos("si", p, "", "mediano\n");
}

PRUEBA("exportar: Mientras") {
    Programa p;
    p.instrucciones.push_back(asignar("i", num(0)));
    p.instrucciones.push_back(mientras(bin("<", var("i"), num(3)),
                                       {escribir({var("i")}), asignar("i", bin("+", var("i"), num(1)))}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "while (i < 3) {"));
    ESPERAR(tiene(y, "while i < 3:"));
    ejecutaAmbos("mientras", p, "", "0\n1\n2\n");
}

PRUEBA("exportar: Repetir N veces") {
    Programa p;
    p.instrucciones.push_back(veces(num(3), {escribir({txt("hola")})}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "for (int"));
    ESPERAR(tiene(y, "for _ in range(3):"));
    ejecutaAmbos("veces", p, "", "hola\nhola\nhola\n");
}

PRUEBA("exportar: Para ascendente, con paso y descendente") {
    Programa p;
    p.instrucciones.push_back(para("i", num(1), num(3), nullptr, {escribir({var("i")})}));
    p.instrucciones.push_back(para("j", num(10), num(1), num(-3), {escribir({var("j")})}));
    p.instrucciones.push_back(para("k", num(0), num(10), num(5), {escribir({var("k")})}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "al_k"));
    ESPERAR(tiene(y, "for i in range(1, 4):"));
    ESPERAR(tiene(y, "range(10, 0, -3)"));
    ejecutaAmbos("para", p, "", "1\n2\n3\n10\n7\n4\n1\n0\n5\n10\n");
}

PRUEBA("exportar: regresion - bucles como el interprete") {
    // el contador queda con el ultimo valor que tomo (3), no 4
    {
        Programa p;
        p.instrucciones.push_back(para("i", num(1), num(3), nullptr, {}));
        p.instrucciones.push_back(escribir({var("i")}));
        ejecutaAmbos("reg_para_fin", p, "", "3\n");
    }
    // modificar el contador en el cuerpo no cambia el numero de vueltas
    {
        Programa p;
        p.instrucciones.push_back(para("i", num(1), num(3), nullptr,
                                       {escribir({var("i")}), asignar("i", bin("+", var("i"), num(10)))}));
        ejecutaAmbos("reg_para_mod", p, "", "1\n2\n3\n");
    }
    // pasos decimales: 0, 0.1, 0.2, 0.3 (4 vueltas, con tolerancia)
    {
        Programa p;
        p.instrucciones.push_back(para("x", num(0), num(0.3), num(0.1), {escribir({var("x")})}));
        ejecutaAmbos("reg_para_dec", p, "", "0\n0.1\n0.2\n0.3\n");
    }
    // Repetir 2.5 veces: 2 vueltas
    {
        Programa p;
        p.instrucciones.push_back(veces(num(2.5), {escribir({txt("x")})}));
        ejecutaAmbos("reg_veces_dec", p, "", "x\nx\n");
    }
    {
        Programa p;
        p.instrucciones.push_back(asignar("n", num(2.5)));
        p.instrucciones.push_back(veces(var("n"), {escribir({txt("y")})}));
        ejecutaAmbos("reg_veces_var", p, "", "y\ny\n");
    }
}

PRUEBA("exportar: regresion - aleatorio con un argumento") {
    Programa p;
    p.instrucciones.push_back(para("i", num(1), num(20), nullptr,
                                   {si(bin("o", bin("<", llam("aleatorio", {num(1)}), num(1)),
                                           bin(">", llam("aleatorio", {num(1)}), num(1))),
                                       {escribir({txt("mal")})})}));
    p.instrucciones.push_back(escribir({txt("ok")}));
    ejecutaAmbos("reg_aleatorio1", p, "", "ok\n");
}

PRUEBA("exportar: regresion - entrada con coma decimal") {
    Programa p;
    p.instrucciones.push_back(leer("x"));
    p.instrucciones.push_back(escribir({bin("+", var("x"), num(1))}));
    ejecutaAmbos("reg_coma", p, "3,5\n", "4.5\n");
    ejecutaAmbos("reg_coma_esp", p, "  2,5 \n", "3.5\n");
}

PRUEBA("exportar: regresion - textos UTF-8") {
    Programa p;
    p.instrucciones.push_back(asignar("t", txt("a\xC3\xB1o")));
    p.instrucciones.push_back(escribir({lon(var("t"))}));
    p.instrucciones.push_back(escribir({elem(var("t"), num(2))}));
    p.instrucciones.push_back(escribir({llam("mayusculas", {var("t")})}));
    p.instrucciones.push_back(escribir({llam("minusculas", {txt("\xC3\x81RBOL \xC3\x91")})}));
    ejecutaAmbos("reg_utf8", p, "", "3\n\xC3\xB1\nA\xC3\x91O\n\xC3\xA1rbol \xC3\xB1\n");
}

PRUEBA("exportar: Para con limites y paso variables") {
    Programa p;
    p.instrucciones.push_back(asignar("a", num(9)));
    p.instrucciones.push_back(asignar("b", num(1)));
    p.instrucciones.push_back(asignar("paso", num(-4)));
    p.instrucciones.push_back(para("i", var("a"), var("b"), var("paso"), {escribir({var("i")})}));
    // el limite se modifica dentro del bucle: se evalua una sola vez
    p.instrucciones.push_back(asignar("n", num(3)));
    p.instrucciones.push_back(para("m", num(1), var("n"), nullptr,
                                   {escribir({var("m")}), asignar("n", bin("+", var("n"), num(10)))}));
    ejecutaAmbos("para_var", p, "", "9\n5\n1\n1\n2\n3\n");
}

PRUEBA("exportar: Repetir hasta que") {
    Programa p;
    p.instrucciones.push_back(asignar("n", num(0)));
    p.instrucciones.push_back(hasta(bin(">=", var("n"), num(3)),
                                    {asignar("n", bin("+", var("n"), num(1))), escribir({var("n")})}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "do {"));
    ESPERAR(tiene(c, "} while (!(n >= 3));"));
    ESPERAR(tiene(y, "while True:"));
    ESPERAR(tiene(y, "break"));
    ejecutaAmbos("hasta", p, "", "1\n2\n3\n");
}

PRUEBA("exportar: Segun con casos y otro caso") {
    Programa p;
    p.instrucciones.push_back(asignar("d", num(2)));
    p.instrucciones.push_back(segun(var("d"),
                                    {{num(1), {escribir({txt("lunes")})}}, {num(2), {escribir({txt("martes")})}}},
                                    {escribir({txt("otro")})}));
    p.instrucciones.push_back(asignar("t", txt("b")));
    p.instrucciones.push_back(segun(var("t"), {{txt("a"), {escribir({txt("A")})}}}, {escribir({txt("no es a")})}));
    ejecutaAmbos("segun", p, "", "martes\nno es a\n");
}

PRUEBA("exportar: listas base 1 (crear, agregar, poner, quitar, elemento, longitud)") {
    Programa p;
    p.instrucciones.push_back(lista("L", {num(10), num(20), num(30)}));
    p.instrucciones.push_back(agregar("L", num(40)));
    p.instrucciones.push_back(ponerElem("L", num(1), num(11)));
    p.instrucciones.push_back(quitar("L", num(2)));
    p.instrucciones.push_back(escribir({elem(var("L"), num(1)), elem(var("L"), num(2)), lon(var("L"))}));
    p.instrucciones.push_back(escribir({var("L")}));
    p.instrucciones.push_back(lista("V", {}));
    p.instrucciones.push_back(escribir({lon(var("V"))}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "std::vector<double>"));
    ESPERAR(tiene(c, ".at(0)"));  // 1 -> 0
    ESPERAR(!tiene(c, "Val"));
    ejecutaAmbos("listas", p, "", "11 30 3\n[11, 30, 40]\n0\n");
}

PRUEBA("exportar: lista indexada con variable y acumulador") {
    Programa p;
    p.instrucciones.push_back(lista("notas", {num(4), num(6), num(8)}));
    p.instrucciones.push_back(asignar("s", num(0)));
    p.instrucciones.push_back(para("i", num(1), lon(var("notas")), nullptr,
                                   {asignar("s", bin("+", var("s"), elem(var("notas"), var("i"))))}));
    p.instrucciones.push_back(escribir({txt("suma"), var("s")}));
    compilaAmbos("lista_var", p);
    ejecutaAmbos("lista_var", p, "", "suma 18\n");
}

PRUEBA("exportar: lista de textos") {
    Programa p;
    p.instrucciones.push_back(lista("nombres", {txt("ana"), txt("luis")}));
    p.instrucciones.push_back(agregar("nombres", txt("eva")));
    p.instrucciones.push_back(escribir({elem(var("nombres"), num(3)), lon(var("nombres"))}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "std::vector<std::string>"));
    ejecutaAmbos("lista_txt", p, "", "eva 3\n");
}

PRUEBA("exportar: factorial recursivo (compila y ejecuta)") {
    Programa p;
    funcion(p, "factorial", {"n"},
            {si(bin("<=", var("n"), num(1)), {devolver(num(1))}),
             devolver(bin("*", var("n"), llam("factorial", {bin("-", var("n"), num(1))})))});
    p.instrucciones.push_back(llamar("factorial", {num(5)}, "r"));
    p.instrucciones.push_back(escribir({txt("5! ="), var("r")}));
    p.instrucciones.push_back(escribir({llam("factorial", {num(10)})}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "double factorial(double n)"));
    ESPERAR(tiene(c, "factorial(n - 1)"));
    ESPERAR(tiene(y, "def factorial(n):"));
    ESPERAR(tiene(y, "return n * factorial(n - 1)"));
    ESPERAR(!tiene(c, "Val"));
    ejecutaAmbos("factorial", p, "", "5! = 120\n3628800\n");
}

PRUEBA("exportar: funciones mutuamente recursivas y void") {
    Programa p;
    funcion(p, "esPar", {"n"},
            {si(bin("==", var("n"), num(0)), {devolver(logico(true))}),
             devolver(llam("esImpar", {bin("-", var("n"), num(1))}))});
    funcion(p, "esImpar", {"n"},
            {si(bin("==", var("n"), num(0)), {devolver(logico(false))}),
             devolver(llam("esPar", {bin("-", var("n"), num(1))}))});
    funcion(p, "saludar", {"quien"}, {escribir({txt("Hola"), var("quien")})});
    p.instrucciones.push_back(llamar("saludar", {txt("Ana")}));
    p.instrucciones.push_back(escribir({llam("esPar", {num(10)}), llam("esPar", {num(7)})}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "bool esPar(double n);"));  // prototipo
    ESPERAR(tiene(c, "void saludar(std::string quien)"));
    ejecutaAmbos("mutua", p, "", "Hola Ana\nverdadero falso\n");
}

PRUEBA("exportar: Detener dentro de una funcion y en el programa") {
    Programa p;
    funcion(p, "salir", {}, {escribir({txt("adios")}), detener()});
    p.instrucciones.push_back(escribir({txt("antes")}));
    p.instrucciones.push_back(llamar("salir", {}));
    p.instrucciones.push_back(escribir({txt("no debe verse")}));
    ejecutaAmbos("detener", p, "", "antes\nadios\n");
    Programa q;
    q.instrucciones.push_back(escribir({txt("a")}));
    q.instrucciones.push_back(detener());
    q.instrucciones.push_back(escribir({txt("b")}));
    ejecutaAmbos("detener2", q, "", "a\n");
}

PRUEBA("exportar: variables con tildes, enie y palabras reservadas sin colisiones") {
    Programa p;
    p.instrucciones.push_back(asignar("año", num(2024)));
    p.instrucciones.push_back(asignar("ano", num(1)));
    p.instrucciones.push_back(asignar("niño", txt("Juan")));
    p.instrucciones.push_back(asignar("Ñandú", num(7)));
    p.instrucciones.push_back(asignar("class", num(3)));
    p.instrucciones.push_back(asignar("int", num(4)));
    p.instrucciones.push_back(asignar("def", num(5)));
    p.instrucciones.push_back(asignar("std", num(6)));
    p.instrucciones.push_back(asignar("_x", num(8)));
    p.instrucciones.push_back(asignar("3d", num(9)));
    p.instrucciones.push_back(escribir({var("año"), var("ano"), var("niño"), var("Ñandú"), var("class"), var("int"),
                                        var("def"), var("std"), var("_x"), var("3d")}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    // ningun identificador conserva caracteres no ASCII
    for (unsigned char ch : c) ESPERAR(ch < 0x80);
    for (unsigned char ch : y) ESPERAR(ch < 0x80);
    ESPERAR(tiene(c, "anyo"));
    ejecutaAmbos("tildes", p, "", "2024 1 Juan 7 3 4 5 6 8 9\n");
}

PRUEBA("exportar: variable con dos tipos usa Val y se comporta como el interprete") {
    Programa p;
    p.instrucciones.push_back(asignar("x", num(5)));
    p.instrucciones.push_back(escribir({var("x")}));
    p.instrucciones.push_back(asignar("x", txt("hola")));
    p.instrucciones.push_back(escribir({var("x")}));
    p.instrucciones.push_back(asignar("x", logico(true)));
    p.instrucciones.push_back(escribir({var("x"), bin("&", var("x"), txt("!"))}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "struct Val"));
    ESPERAR(tiene(c, "Val x;"));
    ejecutaAmbos("dinamico", p, "", "5\nhola\nverdadero verdadero!\n");
}

PRUEBA("exportar: funcion con parametro de tipos distintos") {
    Programa p;
    funcion(p, "eco", {"x"}, {devolver(var("x"))});
    p.instrucciones.push_back(llamar("eco", {num(5)}, "a"));
    p.instrucciones.push_back(llamar("eco", {txt("hola")}, "b"));
    p.instrucciones.push_back(escribir({var("a"), var("b")}));
    ejecutaAmbos("eco", p, "", "5 hola\n");
}

PRUEBA("exportar: Leer produce std::cin / input() y convierte a numero") {
    Programa p;
    p.instrucciones.push_back(leer("n", txt("N?")));
    p.instrucciones.push_back(escribir({txt("doble"), bin("*", var("n"), num(2))}));
    p.instrucciones.push_back(leer("nombre"));
    p.instrucciones.push_back(escribir({txt("hola"), var("nombre")}));
    std::string c = exportarCpp(p), y = exportarPython(p);
    ESPERAR(tiene(c, "std::cin"));
    ESPERAR(tiene(c, "double n = 0;"));
    ESPERAR(tiene(c, "std::string nombre;"));
    ESPERAR(tiene(y, "input("));
    ejecutaAmbos("leer", p, "7\nAna\n", "N? doble 14\nhola Ana\n");
}

PRUEBA("exportar: promedio de notas (ejemplo de la documentacion)") {
    Programa p;
    p.titulo = "promedio de notas";
    p.instrucciones.push_back(leer("cantidad", txt("Cuantas notas?")));
    p.instrucciones.push_back(asignar("suma", num(0)));
    p.instrucciones.push_back(para("i", num(1), var("cantidad"), nullptr,
                                   {leer("nota", txt("Nota:")), asignar("suma", bin("+", var("suma"), var("nota")))}));
    p.instrucciones.push_back(asignar("promedio", bin("/", var("suma"), var("cantidad"))));
    p.instrucciones.push_back(si(bin(">=", var("promedio"), num(5)), {escribir({txt("Aprobado")})},
                                 {escribir({txt("Reprobado")})}));
    p.instrucciones.push_back(escribir({txt("El promedio es"), var("promedio")}));
    compilaAmbos("promedio", p);
    ejecutaAmbos("promedio", p, "2\n6\n8\n", "Cuantas notas? Nota: Nota: Aprobado\nEl promedio es 7\n");
    ejecutaAmbos("promedio2", p, "2\n3\n4\n", "Cuantas notas? Nota: Nota: Reprobado\nEl promedio es 3.5\n");
}

PRUEBA("exportar: suma de 1 a 10 imprime 55") {
    Programa p;
    p.instrucciones.push_back(asignar("suma", num(0)));
    p.instrucciones.push_back(para("i", num(1), num(10), nullptr, {asignar("suma", bin("+", var("suma"), var("i")))}));
    p.instrucciones.push_back(escribir({var("suma")}));
    ejecutaAmbos("suma55", p, "", "55\n");
}

PRUEBA("exportar: operadores y funciones predefinidas") {
    Programa p;
    p.instrucciones.push_back(escribir({
        llam("raiz", {num(16)}), llam("abs", {num(-3)}), llam("redondear", {num(2.5)}),
        llam("entero", {num(7.9)}), llam("longitud", {txt("hola")}), llam("mayuscula", {txt("ab")}),
        llam("minuscula", {txt("AB")}), bin("&", llam("texto", {num(5)}), txt("x")),
        bin("+", llam("numero", {txt("12")}), num(1)), bin("%", num(7), num(3)), bin("^", num(2), num(10)),
        bin("/", num(7), num(2)), bin("-", bin("-", num(10), num(3)), num(2)),
        bin("+", num(2), bin("*", num(3), num(4))), un("no", bin("<", num(1), num(2))),
        bin("y", bin("<", num(1), num(2)), bin("<", num(3), num(2))),
        bin("o", bin("<", num(1), num(2)), bin("<", num(3), num(2))),
        bin("&", bin("&", txt("a"), num(1)), logico(true)), un("-", num(5)), bin("-", num(1), un("-", num(2))),
        bin("!=", num(1), num(2)), bin("==", txt("a"), txt("a")), bin("<", txt("a"), txt("b")),
        bin("/", bin("+", num(1), num(1)), num(4)), lon(txt("abc")),
    }));
    ejecutaAmbos("operadores", p, "",
                 "4 3 3 7 4 AB ab 5x 13 1 1024 3.5 5 14 falso falso verdadero a1verdadero -5 3 verdadero verdadero verdadero 0.5 3\n");
}

PRUEBA("exportar: precedencia y parentesis") {
    Programa p;
    // (2 + 3) * 4, 2 - (3 - 1), -(2 ^ 2), (-2) ^ 2, 10 / (2 / 5), no (a o b) y c
    p.instrucciones.push_back(asignar("a", num(2)));
    p.instrucciones.push_back(escribir({
        bin("*", bin("+", var("a"), num(3)), num(4)),
        bin("-", var("a"), bin("-", num(3), num(1))),
        un("-", bin("^", var("a"), num(2))),
        bin("^", un("-", var("a")), num(2)),
        bin("/", num(10), bin("/", var("a"), num(5))),
        bin("y", un("no", bin("o", logico(false), logico(false))), logico(true)),
        bin("^", num(2), bin("^", num(2), num(3))),
    }));
    ejecutaAmbos("precedencia", p, "", "20 0 -4 4 25 verdadero 256\n");
}

PRUEBA("exportar: cadenas con caracteres especiales") {
    Programa p;
    p.instrucciones.push_back(escribir({txt("di \"hola\" \\ ?? ?\?/ \t fin"),txt("¿qué? ñ"), txt("línea1\nlínea2")}));
    compilaAmbos("escapes", p);
    bool ok1, ok2;
    std::string c = ejecutaCpp("escapes", exportarCpp(p), "", ok1);
    std::string y = ejecutaPy("escapes", exportarPython(p), "", ok2);
    ESPERAR(ok1 && ok2);
    if (hayGpp() && !pythonCmd().empty()) ESPERAR(c == y);
    if (hayGpp()) ESPERAR(tiene(c, "di \"hola\" \\ ?? ?\?/ \t fin"));
}

PRUEBA("exportar: comentario con barra invertida final no rompe el codigo") {
    Programa p;
    p.instrucciones.push_back(asignar("x", num(1), "Poner x en 1 \\"));
    p.instrucciones.push_back(escribir({var("x")}, "Mostrar\nx"));
    compilaAmbos("comentario_barra", p);
    ejecutaAmbos("comentario_barra", p, "", "1\n");
}

PRUEBA("exportar: Leer comparado entre si y como texto") {
    Programa p;
    p.instrucciones.push_back(leer("a"));
    p.instrucciones.push_back(leer("b"));
    p.instrucciones.push_back(si(bin("==", var("a"), var("b")), {escribir({txt("iguales")})}, {escribir({txt("distintos")})}));
    p.instrucciones.push_back(escribir({bin("&", var("a"), var("b"))}));
    ejecutaAmbos("leer_cmp", p, "3\n3.0\n", "iguales\n33\n");
}

PRUEBA("exportar: aleatorio, funciones con lista y llamadas con destino") {
    Programa p;
    funcion(p, "suma", {"v"},
            {asignar("s", num(0)),
             para("i", num(1), lon(var("v")), nullptr, {asignar("s", bin("+", var("s"), elem(var("v"), var("i"))))}),
             devolver(var("s"))});
    p.instrucciones.push_back(lista("L", {num(1), num(2), num(3)}));
    p.instrucciones.push_back(llamar("suma", {var("L")}, "total"));
    p.instrucciones.push_back(asignar("r", llam("aleatorio", {num(1), num(1)})));
    p.instrucciones.push_back(escribir({var("total"), var("r")}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "double suma(std::vector<double> v)"));
    ejecutaAmbos("func_lista", p, "", "6 1\n");
}

PRUEBA("exportar: programa que mezcla todo compila en ambos lenguajes") {
    Programa p;
    p.titulo = "mezcla";
    funcion(p, "fib", {"n"},
            {si(bin("<", var("n"), num(2)), {devolver(var("n"))}),
             devolver(bin("+", llam("fib", {bin("-", var("n"), num(1))}), llam("fib", {bin("-", var("n"), num(2))})))});
    p.instrucciones.push_back(lista("res", {}));
    p.instrucciones.push_back(para("i", num(0), num(10), nullptr, {agregar("res", llam("fib", {var("i")}))}));
    p.instrucciones.push_back(escribir({txt("Fibonacci:"), var("res")}));
    p.instrucciones.push_back(asignar("k", num(0)));
    p.instrucciones.push_back(hasta(bin(">", var("k"), num(2)), {asignar("k", bin("+", var("k"), num(1)))}));
    p.instrucciones.push_back(escribir({var("k"), bin("&", txt("n="), llam("texto", {var("k")}))}));
    ejecutaAmbos("mezcla", p, "", "Fibonacci: [0, 1, 1, 2, 3, 5, 8, 13, 21, 34, 55]\n3 n=3\n");
}

PRUEBA("exportar: error de indice en C++ se informa sin abortar") {
    Programa p;
    p.instrucciones.push_back(lista("L", {num(1)}));
    p.instrucciones.push_back(escribir({elem(var("L"), num(5))}));
    std::string c = exportarCpp(p);
    ESPERAR(tiene(c, "catch (const std::exception& e)"));
    compilaAmbos("indice", p);
}

// ================================================================== extremo a extremo con el parser

#include "../motor/parser.h"

namespace {

// Preguntas literales de los "Leer": el interprete no las incluye en la salida esperada
void preguntas(const std::vector<Nodo>& b, std::vector<std::string>& out) {
    for (const Nodo& n : b) {
        if (n.clase == Clase::Leer && !n.exprs.empty() && n.exprs[0] && n.exprs[0]->op == Op::Txt)
            out.push_back(n.exprs[0]->txt + " ");
        preguntas(n.cuerpo, out);
        preguntas(n.sino, out);
        for (auto& c : n.casos) preguntas(c.cuerpo, out);
    }
}

std::string sinPreguntas(std::string s, const std::vector<std::string>& qs) {
    for (auto& q : qs) {
        size_t i;
        while (!q.empty() && (i = s.find(q)) != std::string::npos) s.erase(i, q.size());
    }
    return s;
}

std::string sinFinal(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
    return s;
}

}  // namespace

PRUEBA("exportar: ejemplos/*.alg -> C++ y Python se compilan y dan la salida esperada") {
    namespace fs = std::filesystem;
    if (!fs::exists("ejemplos")) {
        std::printf("    AVISO: no hay carpeta ejemplos; se omite\n");
        return;
    }
    std::vector<std::string> archivos;
    for (auto& e : fs::directory_iterator("ejemplos"))
        if (e.path().extension() == ".alg") archivos.push_back(e.path().generic_string());
    std::sort(archivos.begin(), archivos.end());
    int probados = 0;
    for (auto& ruta : archivos) {
        std::string base = ruta.substr(0, ruta.size() - 4);
        std::string nombre = fs::path(ruta).stem().string();
        std::string fuente = leerArchivo(ruta);
        std::vector<Diagnostico> diag;
        Programa p = parsear(fuente, diag);
        bool conError = false;
        for (auto& d : diag) if (d.esError) conError = true;
        if (conError) {
            std::printf("    AVISO: %s no se analiza sin errores; se omite\n", nombre.c_str());
            continue;
        }
        // los ejemplos con numeros al azar no tienen salida fija
        if (tiene(fuente, "aleatorio")) {
            ESPERAR(compilaCpp("ej_" + nombre, exportarCpp(p)));
            ESPERAR(compilaPy("ej_" + nombre, exportarPython(p)));
            continue;
        }
        std::vector<std::string> qs;
        preguntas(p.instrucciones, qs);
        for (auto& f : p.funciones) preguntas(f.second.cuerpo, qs);
        std::string esperado = sinFinal(sinCR(leerArchivo(base + ".esperado")));
        std::string entrada = leerArchivo(base + ".entrada");
        bool ok1 = true, ok2 = true;
        std::string c = sinFinal(sinPreguntas(ejecutaCpp("ej_" + nombre, exportarCpp(p), entrada, ok1), qs));
        std::string y = sinFinal(sinPreguntas(ejecutaPy("ej_" + nombre, exportarPython(p), entrada, ok2), qs));
        ESPERAR(ok1);
        if (hayGpp() && ok1 && c != esperado) {
            std::printf("    %s: C++ dio:\n[%s]\n    esperado:\n[%s]\n", nombre.c_str(), c.c_str(), esperado.c_str());
            ESPERAR(c == esperado);
        }
        if (!pythonCmd().empty() && y != esperado) {
            std::printf("    %s: Python dio:\n[%s]\n    esperado:\n[%s]\n", nombre.c_str(), y.c_str(), esperado.c_str());
            ESPERAR(y == esperado);
        }
        ++probados;
    }
    std::printf("    (%d ejemplos ejecutados en C++ y Python)\n", probados);
}
