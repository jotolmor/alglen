// Alglen - interprete (Task 3)
//
// Diseno: pila explicita de marcos (Frame). Cada marco tiene su ambito de variables y una
// pila de contextos (Ctx): bloques de instrucciones y bucles pendientes de evaluar su condicion.
// paso() ejecuta UNA instruccion. Las llamadas a funciones del usuario NO usan recursion de C++:
// cuando el evaluador de expresiones encuentra una llamada a una funcion del usuario lanza
// NeedCall; paso() empuja un marco nuevo y, al volver, el resultado queda en Frame::memo y la
// instruccion se reevalua (las subexpresiones ya calculadas con efectos, como aleatorio, tambien
// se memorizan para que la reevaluacion sea coherente).
#include "interprete.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <new>
#include <memory>
#include <random>
#include <vector>

namespace alglen {

namespace {

struct ErrorAlg {
    std::string msg;
};

struct NeedCall {
    const Expr* expr;
    const Nodo* fn;
    std::vector<Valor> args;
};

[[noreturn]] void fallar(const std::string& m) { throw ErrorAlg{m}; }

// ---------- topes de memoria (evitan std::bad_alloc y desbordes de pila) ----------
const size_t kMaxTexto = 10000000;   // caracteres (bytes) por texto
const size_t kMaxLista = 1000000;    // elementos por lista
const size_t kMaxNodos = 5000000;    // valores en total dentro de una lista (anidadas incluidas)
const int kMaxProfundidad = 100;     // niveles de listas dentro de listas

void limitarTexto(size_t n) {
    if (n > kMaxTexto) fallar("El texto resultante es demasiado largo (más de 10 000 000 caracteres)");
}

void limitarLista(size_t n) {
    if (n > kMaxLista) fallar("La lista es demasiado grande (más de 1 000 000 elementos)");
}

// Cuenta los valores de v (listas anidadas incluidas) parando al pasar de "tope".
size_t contarNodos(const Valor& v, size_t tope) {
    size_t n = 1;
    if (v.tipo == Valor::Tipo::Lista)
        for (const Valor& e : v.lista) {
            n += contarNodos(e, tope);
            if (n > tope) return n;
        }
    return n;
}

// Comprueba que la lista v puede meterse dentro de una lista que ya tiene "actuales" valores.
void validarElemento(const Valor& v, size_t actuales) {
    if (v.tipo != Valor::Tipo::Lista) return;
    if (v.profundidad() + 1 > kMaxProfundidad)
        fallar("Las listas están anidadas a demasiada profundidad (máximo 100 niveles)");
    if (actuales + contarNodos(v, kMaxNodos) > kMaxNodos)
        fallar("Las listas contienen demasiados valores en total (más de 5 000 000)");
}

// ---------- utilidades de texto ----------

std::string recortar(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool parseNumero(const std::string& crudo, double& out) {
    std::string s = recortar(crudo);
    if (s.empty()) return false;
    for (char& ch : s)
        if (ch == ',') ch = '.';
    for (char ch : s)
        if (!(std::isdigit(static_cast<unsigned char>(ch)) || ch == '+' || ch == '-' || ch == '.' ||
              ch == 'e' || ch == 'E'))
            return false;
    char* fin = nullptr;
    double v = std::strtod(s.c_str(), &fin);
    if (fin == s.c_str() || *fin != '\0') return false;
    if (!std::isfinite(v)) return false;
    out = v;
    return true;
}

// Separa un texto UTF-8 en caracteres.
std::vector<std::string> caracteres(const std::string& s) {
    std::vector<std::string> r;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        size_t n = 1;
        if (c >= 0xF0) n = 4;
        else if (c >= 0xE0) n = 3;
        else if (c >= 0xC0) n = 2;
        if (i + n > s.size()) n = s.size() - i;
        r.push_back(s.substr(i, n));
        i += n;
    }
    return r;
}

std::string cambiarCaja(const std::string& s, bool mayus) {
    std::string r;
    r.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            unsigned char d = static_cast<unsigned char>(s[i + 1]);
            if (mayus && d >= 0xA0 && d <= 0xBE && d != 0xB7) d = static_cast<unsigned char>(d - 0x20);
            else if (!mayus && d >= 0x80 && d <= 0x9E && d != 0x97) d = static_cast<unsigned char>(d + 0x20);
            r += static_cast<char>(c);
            r += static_cast<char>(d);
            ++i;
        } else if (c < 0x80) {
            r += static_cast<char>(mayus ? std::toupper(c) : std::tolower(c));
        } else {
            r += static_cast<char>(c);
        }
    }
    return r;
}

std::string normalizarNombre(const std::string& s) {
    std::string r = cambiarCaja(s, false);
    const char* de[] = {"á", "é", "í", "ó", "ú", "ü"};
    const char* a[] = {"a", "e", "i", "o", "u", "u"};
    for (int k = 0; k < 6; ++k) {
        size_t p;
        while ((p = r.find(de[k])) != std::string::npos) r.replace(p, std::string(de[k]).size(), a[k]);
    }
    return r;
}

std::string describir(const Valor& v) {
    switch (v.tipo) {
        case Valor::Tipo::Texto: return "el texto \"" + v.txt + "\"";
        case Valor::Tipo::Numero: return "el número " + v.aTexto();
        case Valor::Tipo::Logico: return "el valor lógico " + v.aTexto();
        case Valor::Tipo::Lista: return "una lista";
        default: return "un valor vacío";
    }
}

double numero(const Valor& v) {
    if (v.tipo == Valor::Tipo::Numero) return v.num;
    std::string m = "Se esperaba un número pero se encontró " + describir(v);
    double tmp;
    if (v.tipo == Valor::Tipo::Texto && parseNumero(v.txt, tmp)) m += " (usa numero(...) para convertirlo)";
    fallar(m);
}

bool logico(const Valor& v) {
    if (v.tipo == Valor::Tipo::Logico) return v.log;
    fallar("Se esperaba un valor verdadero o falso pero se encontró " + describir(v));
}

double finito(double x) {
    if (!std::isfinite(x)) fallar("El resultado es demasiado grande o no es un número válido");
    return x;
}

bool igual(const Valor& a, const Valor& b) {
    if (a.tipo != b.tipo) return false;
    switch (a.tipo) {
        case Valor::Tipo::Numero: return a.num == b.num;
        case Valor::Tipo::Texto: return a.txt == b.txt;
        case Valor::Tipo::Logico: return a.log == b.log;
        case Valor::Tipo::Lista:
            if (a.lista.size() != b.lista.size()) return false;
            for (size_t i = 0; i < a.lista.size(); ++i)
                if (!igual(a.lista[i], b.lista[i])) return false;
            return true;
        default: return true;
    }
}

bool esEntero(double x) { return std::fabs(x - std::round(x)) < 1e-9; }

// Convierte un indice 1-based a posicion 0-based validando contra n elementos.
size_t indiceValido(const Valor& iv, size_t n, const std::string& nombre) {
    double d = numero(iv);
    if (!esEntero(d)) fallar("El índice debe ser un número entero, no " + iv.aTexto());
    double r = std::round(d);
    std::string lista = nombre.empty() ? "la lista" : "la lista '" + nombre + "'";
    if (r < 1)
        fallar("Los elementos se cuentan desde 1; el índice " + iv.aTexto() + " no es válido en " + lista);
    if (r > static_cast<double>(n)) {
        if (n == 0) fallar("El elemento " + iv.aTexto() + " no existe: " + lista + " está vacía");
        fallar("El elemento " + iv.aTexto() + " no existe: " + lista + " tiene " + std::to_string(n) +
               (n == 1 ? " elemento" : " elementos"));
    }
    return static_cast<size_t>(r) - 1;
}

void aridad(const std::string& nombre, size_t n, size_t min, size_t max) {
    if (n >= min && n <= max) return;
    std::string esperado = (min == max) ? std::to_string(min) : std::to_string(min) + " o " + std::to_string(max);
    fallar("La función '" + nombre + "' necesita " + esperado + (max == 1 && min == 1 ? " valor" : " valores") +
           " y recibió " + std::to_string(n));
}

}  // namespace

// ============================================================================

struct Interprete::Impl {
    struct Ctx {
        enum class K { Bloque, Mientras, Veces, Para, Hasta } k = K::Bloque;
        const std::vector<Nodo>* bloque = nullptr;
        size_t idx = 0;
        const Nodo* nodo = nullptr;  // bucles
        double a = 0, b = 0, c = 0;  // Para: desde, hasta, paso
        long long cnt = 0;           // Para: iteraciones hechas; Veces: restantes
    };
    struct Frame {
        std::map<std::string, Valor> vars;
        std::vector<Ctx> ctxs;
        std::map<const Expr*, Valor> memo;
        const Expr* retExpr = nullptr;  // llamada dentro de una expresion del llamador
        std::string retDest;            // Llamar ... y guardar en retDest
        int callLine = 0;
        std::string fnName;
    };

    Interprete& yo;
    const Programa& prog;
    EntradaSalida& es;
    std::vector<Frame> frames;
    long pasos = 0;
    bool fin = false;
    bool hayError = false;
    Diagnostico diag;
    int curLinea = 0;
    std::mt19937 rng;

    Impl(Interprete& y, const Programa& p, EntradaSalida& e) : yo(y), prog(p), es(e), rng(std::random_device{}()) {
        reiniciar();
    }

    void reiniciar() {
        frames.clear();
        pasos = 0;
        fin = false;
        hayError = false;
        diag = Diagnostico();
        Frame f;
        Ctx c;
        c.k = Ctx::K::Bloque;
        c.bloque = &prog.instrucciones;
        f.ctxs.push_back(c);
        f.fnName = "";
        frames.push_back(std::move(f));
        settle();
    }

    void setError(int linea, const std::string& msg) {
        hayError = true;
        diag = Diagnostico();
        diag.linea = linea;
        diag.mensaje = msg;
        diag.esError = true;
    }

    // ---------- linea actual ----------
    int lineaInterna() const {
        if (fin || hayError || frames.empty()) return 0;
        const Frame& f = frames.back();
        if (f.ctxs.empty()) return 0;
        const Ctx& c = f.ctxs.back();
        if (c.k == Ctx::K::Bloque) return c.idx < c.bloque->size() ? (*c.bloque)[c.idx].linea : 0;
        return c.nodo ? c.nodo->linea : 0;
    }

    // Descarta bloques terminados y resuelve fines de funcion, sin consumir pasos.
    void settle() {
        try {
            while (!fin && !hayError && !frames.empty()) {
                Frame& f = frames.back();
                if (f.ctxs.empty()) {
                    if (frames.size() == 1) {
                        fin = true;
                        break;
                    }
                    doReturn(false, Valor());
                    continue;
                }
                Ctx& c = f.ctxs.back();
                if (c.k == Ctx::K::Bloque && c.idx >= c.bloque->size()) {
                    f.ctxs.pop_back();
                    continue;
                }
                break;
            }
        } catch (ErrorAlg& e) {
            setError(curLinea, e.msg);
        }
    }

    // ---------- evaluacion de expresiones ----------
    const Valor& buscarVar(const std::string& n, const Frame& f) {
        auto it = f.vars.find(n);
        if (it == f.vars.end()) fallar("La variable '" + n + "' no tiene valor todavía");
        return it->second;
    }

    // Evalua evitando copiar listas cuando la expresion es una variable.
    const Valor& evalRef(const Expr& e, Frame& f, Valor& tmp) {
        if (e.op == Expr::Op::Var) return buscarVar(e.nombre, f);
        tmp = eval(e, f);
        return tmp;
    }

    Valor eval(const Expr& e, Frame& f) {
        switch (e.op) {
            case Expr::Op::Num: return Valor::deNumero(e.num);
            case Expr::Op::Txt: return Valor::deTexto(e.txt);
            case Expr::Op::Log: return Valor::deLogico(e.log);
            case Expr::Op::Var: return buscarVar(e.nombre, f);
            case Expr::Op::Un: {
                if (e.args.empty()) fallar("Operación incompleta");
                Valor v = eval(*e.args[0], f);
                if (e.nombre == "-") return Valor::deNumero(-numero(v));
                if (e.nombre == "no") return Valor::deLogico(!logico(v));
                fallar("Operador desconocido '" + e.nombre + "'");
            }
            case Expr::Op::Bin: return evalBin(e, f);
            case Expr::Op::Llamada: return evalLlamada(e, f);
            case Expr::Op::Elemento: {
                if (e.args.size() < 2) fallar("Falta la lista o el índice del elemento");
                Valor t1;
                const Valor& base = evalRef(*e.args[0], f, t1);
                Valor iv = eval(*e.args[1], f);
                std::string nombre = e.args[0]->op == Expr::Op::Var ? e.args[0]->nombre : "";
                if (base.tipo == Valor::Tipo::Lista) return base.lista[indiceValido(iv, base.lista.size(), nombre)];
                if (base.tipo == Valor::Tipo::Texto) {
                    auto cs = caracteres(base.txt);
                    return Valor::deTexto(cs[indiceValido(iv, cs.size(), "")]);
                }
                fallar("Se esperaba una lista pero se encontró " + describir(base));
            }
            case Expr::Op::Longitud: {
                if (e.args.empty()) fallar("Falta el valor del que calcular la longitud");
                Valor t;
                const Valor& v = evalRef(*e.args[0], f, t);
                return longitud(v);
            }
        }
        fallar("Expresión no reconocida");
    }

    static Valor longitud(const Valor& v) {
        if (v.tipo == Valor::Tipo::Lista) return Valor::deNumero(static_cast<double>(v.lista.size()));
        if (v.tipo == Valor::Tipo::Texto) return Valor::deNumero(static_cast<double>(caracteres(v.txt).size()));
        fallar("La longitud solo se puede calcular de una lista o un texto, no de " + describir(v));
    }

    Valor evalBin(const Expr& e, Frame& f) {
        if (e.args.size() < 2) fallar("Operación incompleta");
        const std::string& op = e.nombre;
        if (op == "y" || op == "o") {
            bool l = logico(eval(*e.args[0], f));
            if (op == "y" && !l) return Valor::deLogico(false);
            if (op == "o" && l) return Valor::deLogico(true);
            return Valor::deLogico(logico(eval(*e.args[1], f)));
        }
        Valor l = eval(*e.args[0], f);
        Valor r = eval(*e.args[1], f);
        if (op == "&") {
            std::string a = l.aTexto(), b = r.aTexto();
            limitarTexto(a.size() + b.size());
            return Valor::deTexto(a + b);
        }
        if (op == "==") return Valor::deLogico(igual(l, r));
        if (op == "!=") return Valor::deLogico(!igual(l, r));
        if (op == "<" || op == "<=" || op == ">" || op == ">=") {
            int cmp;
            if (l.tipo == Valor::Tipo::Numero && r.tipo == Valor::Tipo::Numero)
                cmp = l.num < r.num ? -1 : (l.num > r.num ? 1 : 0);
            else if (l.tipo == Valor::Tipo::Texto && r.tipo == Valor::Tipo::Texto)
                cmp = l.txt < r.txt ? -1 : (l.txt > r.txt ? 1 : 0);
            else
                fallar("No se pueden comparar " + describir(l) + " y " + describir(r) +
                       ": deben ser dos números o dos textos");
            if (op == "<") return Valor::deLogico(cmp < 0);
            if (op == "<=") return Valor::deLogico(cmp <= 0);
            if (op == ">") return Valor::deLogico(cmp > 0);
            return Valor::deLogico(cmp >= 0);
        }
        if (op == "+") {
            if (l.tipo == Valor::Tipo::Texto || r.tipo == Valor::Tipo::Texto) {
                std::string a = l.aTexto(), b = r.aTexto();
                limitarTexto(a.size() + b.size());
                return Valor::deTexto(a + b);
            }
            if (l.tipo == Valor::Tipo::Lista && r.tipo == Valor::Tipo::Lista) {
                limitarLista(l.lista.size() + r.lista.size());
                if (contarNodos(l, kMaxNodos) + contarNodos(r, kMaxNodos) > kMaxNodos)
                    fallar("Las listas contienen demasiados valores en total (más de 5 000 000)");
                Valor res = l;
                res.lista.insert(res.lista.end(), r.lista.begin(), r.lista.end());
                return res;
            }
            return Valor::deNumero(finito(numero(l) + numero(r)));
        }
        double a = numero(l), b = numero(r);
        if (op == "-") return Valor::deNumero(finito(a - b));
        if (op == "*") return Valor::deNumero(finito(a * b));
        if (op == "/") {
            if (b == 0) fallar("No se puede dividir entre cero");
            return Valor::deNumero(finito(a / b));
        }
        if (op == "%") {
            if (b == 0) fallar("No se puede calcular el resto de una división entre cero");
            return Valor::deNumero(finito(std::fmod(a, b)));
        }
        if (op == "^") {
            if (a == 0 && b < 0) fallar("No se puede elevar cero a una potencia negativa");
            if (a < 0 && !esEntero(b)) fallar("No se puede elevar un número negativo a una potencia con decimales");
            return Valor::deNumero(finito(std::pow(a, b)));
        }
        fallar("Operador desconocido '" + op + "'");
    }

    Valor evalLlamada(const Expr& e, Frame& f) {
        auto m = f.memo.find(&e);
        if (m != f.memo.end()) return m->second;
        // funcion del usuario
        auto it = prog.funciones.find(e.nombre);
        if (it != prog.funciones.end()) {
            std::vector<Valor> args;
            for (auto& a : e.args) args.push_back(eval(*a, f));
            throw NeedCall{&e, &it->second, std::move(args)};
        }
        std::vector<Valor> args;
        for (auto& a : e.args) args.push_back(eval(*a, f));
        bool existe = false;
        Valor r = predefinida(e.nombre, args, existe);
        if (!existe) fallar("La función '" + e.nombre + "' no existe");
        if (normalizarNombre(e.nombre) == "aleatorio") f.memo[&e] = r;  // unico efecto: que sea estable al reevaluar
        return r;
    }

    Valor predefinida(const std::string& nombreOrig, const std::vector<Valor>& a, bool& existe) {
        existe = true;
        std::string n = normalizarNombre(nombreOrig);
        if (n == "raiz") {
            aridad(nombreOrig, a.size(), 1, 1);
            double x = numero(a[0]);
            if (x < 0) fallar("No se puede calcular la raíz de un número negativo (" + a[0].aTexto() + ")");
            return Valor::deNumero(std::sqrt(x));
        }
        if (n == "abs" || n == "absoluto") {
            aridad(nombreOrig, a.size(), 1, 1);
            return Valor::deNumero(std::fabs(numero(a[0])));
        }
        if (n == "redondear") {
            aridad(nombreOrig, a.size(), 1, 2);
            double x = numero(a[0]);
            if (a.size() == 1) return Valor::deNumero(std::round(x));
            double d = numero(a[1]);
            if (!esEntero(d) || d < 0 || d > 15) fallar("Los decimales para redondear deben ser un entero entre 0 y 15");
            double k = std::pow(10.0, std::round(d));
            return Valor::deNumero(finito(std::round(x * k) / k));
        }
        if (n == "entero") {
            aridad(nombreOrig, a.size(), 1, 1);
            return Valor::deNumero(std::trunc(numero(a[0])));
        }
        if (n == "longitud") {
            aridad(nombreOrig, a.size(), 1, 1);
            return longitud(a[0]);
        }
        if (n == "mayuscula" || n == "mayusculas" || n == "minuscula" || n == "minusculas") {
            aridad(nombreOrig, a.size(), 1, 1);
            if (a[0].tipo != Valor::Tipo::Texto)
                fallar("Se esperaba un texto pero se encontró " + describir(a[0]));
            return Valor::deTexto(cambiarCaja(a[0].txt, n[1] == 'a'));
        }
        if (n == "aleatorio") {
            aridad(nombreOrig, a.size(), 1, 2);
            double lo = 1, hi;
            if (a.size() == 1) hi = numero(a[0]);
            else { lo = numero(a[0]); hi = numero(a[1]); }
            if (!esEntero(lo) || !esEntero(hi)) fallar("Los límites de aleatorio deben ser números enteros");
            if (std::fabs(lo) > 9e15 || std::fabs(hi) > 9e15)
                fallar("Los límites de aleatorio son demasiado grandes (máximo 9 000 000 000 000 000)");
            long long l = std::llround(lo), h = std::llround(hi);
            if (l > h) fallar("En aleatorio el primer límite no puede ser mayor que el segundo");
            std::uniform_int_distribution<long long> d(l, h);
            return Valor::deNumero(static_cast<double>(d(rng)));
        }
        if (n == "texto") {
            aridad(nombreOrig, a.size(), 1, 1);
            std::string t = a[0].aTexto();
            limitarTexto(t.size());
            return Valor::deTexto(t);
        }
        if (n == "numero") {
            aridad(nombreOrig, a.size(), 1, 1);
            if (a[0].tipo == Valor::Tipo::Numero) return a[0];
            double x;
            if (a[0].tipo == Valor::Tipo::Texto && parseNumero(a[0].txt, x)) return Valor::deNumero(x);
            fallar("No puedo convertir " + describir(a[0]) + " en un número");
        }
        existe = false;
        return Valor();
    }

    // ---------- llamadas y retornos ----------
    void iniciarLlamada(const Nodo& fn, const std::string& nombre, const std::vector<Valor>& args,
                        const Expr* retExpr, const std::string& retDest, int linea) {
        if (args.size() != fn.params.size())
            fallar("La función '" + nombre + "' espera " + std::to_string(fn.params.size()) +
                   (fn.params.size() == 1 ? " valor" : " valores") + " pero recibió " + std::to_string(args.size()));
        if (static_cast<long>(frames.size()) - 1 >= yo.profundidad_max)
            fallar("Recursión demasiado profunda (más de " + std::to_string(yo.profundidad_max) +
                   " llamadas anidadas a '" + nombre + "')");
        Frame nf;
        for (size_t i = 0; i < args.size(); ++i) nf.vars[fn.params[i]] = args[i];
        Ctx c;
        c.k = Ctx::K::Bloque;
        c.bloque = &fn.cuerpo;
        nf.ctxs.push_back(c);
        nf.retExpr = retExpr;
        nf.retDest = retDest;
        nf.callLine = linea;
        nf.fnName = nombre;
        frames.push_back(std::move(nf));
    }

    void doReturn(bool tieneValor, const Valor& v) {
        if (frames.size() == 1) {
            fin = true;
            return;
        }
        Frame fr = std::move(frames.back());
        frames.pop_back();
        Frame& c = frames.back();
        if (fr.retExpr) {
            if (!tieneValor) {
                curLinea = fr.callLine;
                fallar("La función '" + fr.fnName + "' no devolvió ningún valor, pero se esperaba un resultado");
            }
            c.memo[fr.retExpr] = v;
        } else if (!fr.retDest.empty()) {
            if (!tieneValor) {
                curLinea = fr.callLine;
                fallar("La función '" + fr.fnName + "' no devolvió ningún valor para guardar en '" + fr.retDest + "'");
            }
            c.vars[fr.retDest] = v;
        }
    }

    // ---------- ejecucion ----------
    bool paso() {
        if (fin || hayError) return false;
        if (++pasos > yo.limite_pasos) {
            setError(lineaInterna(), "Parece un bucle infinito (más de " + std::to_string(yo.limite_pasos) + " pasos)");
            return false;
        }
        curLinea = lineaInterna();
        size_t fi = frames.size() - 1;
        try {
            try {
                ejecutar(fi);
            } catch (NeedCall& nc) {
                iniciarLlamada(*nc.fn, nc.expr->nombre, nc.args, nc.expr, "", curLinea);
            }
            settle();
        } catch (ErrorAlg& e) {
            setError(curLinea, e.msg);
            return false;
        } catch (const std::bad_alloc&) {
            setError(curLinea, "Memoria insuficiente: el algoritmo usa demasiados datos (textos o listas demasiado grandes)");
            return false;
        } catch (const std::exception& e) {
            setError(curLinea, std::string("Memoria insuficiente o fallo interno: ") + e.what());
            return false;
        }
        return !hayError;
    }

    void avanzar(size_t fi) {
        frames[fi].memo.clear();
        ++frames[fi].ctxs.back().idx;
    }

    void empujarBloque(size_t fi, const std::vector<Nodo>& cuerpo) {
        Ctx c;
        c.k = Ctx::K::Bloque;
        c.bloque = &cuerpo;
        frames[fi].ctxs.push_back(c);
    }

    void ejecutar(size_t fi) {
        Frame& f = frames[fi];
        Ctx& top = f.ctxs.back();
        if (top.k != Ctx::K::Bloque) {
            iteracion(fi);
            return;
        }
        const Nodo& n = (*top.bloque)[top.idx];
        auto expr = [&](size_t i) -> const Expr& {
            if (i >= n.exprs.size() || !n.exprs[i]) fallar("La instrucción está incompleta");
            return *n.exprs[i];
        };
        switch (n.clase) {
            case Nodo::Clase::Leer: {
                std::string pregunta;
                if (!n.exprs.empty() && n.exprs[0]) pregunta = eval(*n.exprs[0], f).aTexto();
                avanzar(fi);
                std::string r;
                if (!es.leer(pregunta, r)) fallar("No hay más datos para leer");
                while (!r.empty() && (r.back() == '\n' || r.back() == '\r')) r.pop_back();
                double x;
                if (parseNumero(r, x)) f.vars[n.nombre] = Valor::deNumero(x);
                else f.vars[n.nombre] = Valor::deTexto(r);
                break;
            }
            case Nodo::Clase::Escribir: {
                std::string linea;
                for (size_t i = 0; i < n.exprs.size(); ++i) {
                    if (i) linea += " ";
                    linea += eval(*n.exprs[i], f).aTexto();
                }
                avanzar(fi);
                es.escribir(linea);
                break;
            }
            case Nodo::Clase::Asignar: {
                Valor v = eval(expr(0), f);
                avanzar(fi);
                f.vars[n.nombre] = std::move(v);
                break;
            }
            case Nodo::Clase::AsignarElemento: {
                Valor iv = eval(expr(0), f);
                Valor v = eval(expr(1), f);
                Valor& lst = listaVar(n.nombre, f);
                size_t pos = indiceValido(iv, lst.lista.size(), n.nombre);
                validarElemento(v, v.tipo == Valor::Tipo::Lista ? contarNodos(lst, kMaxNodos) : 0);
                avanzar(fi);
                lst.lista[pos] = std::move(v);
                break;
            }
            case Nodo::Clase::Si: {
                bool c = logico(eval(expr(0), f));
                avanzar(fi);
                const std::vector<Nodo>& body = c ? n.cuerpo : n.sino;
                if (!body.empty()) empujarBloque(fi, body);
                break;
            }
            case Nodo::Clase::Mientras: {
                avanzar(fi);
                Ctx c;
                c.k = Ctx::K::Mientras;
                c.nodo = &n;
                frames[fi].ctxs.push_back(c);
                iteracion(fi);  // evalua la primera condicion en este mismo paso
                break;
            }
            case Nodo::Clase::RepetirVeces: {
                Valor v = eval(expr(0), f);
                double d = numero(v);
                if (!esEntero(d) && d < 0) d = 0;
                long long cnt = 0;
                if (d >= 0) {
                    // un numero enorme no cabe en un entero: se usa el limite de pasos para que
                    // termine en "parece un bucle infinito"
                    cnt = d > static_cast<double>(yo.limite_pasos) ? static_cast<long long>(yo.limite_pasos) + 1
                                                                   : static_cast<long long>(std::floor(d + 1e-9));
                }
                avanzar(fi);
                if (cnt > 0) {
                    Ctx c;
                    c.k = Ctx::K::Veces;
                    c.nodo = &n;
                    c.cnt = cnt - 1;
                    frames[fi].ctxs.push_back(c);
                    empujarBloque(fi, n.cuerpo);
                }
                break;
            }
            case Nodo::Clase::Para: {
                double desde = numero(eval(expr(0), f));
                double hasta = numero(eval(expr(1), f));
                double paso = 1;
                if (n.exprs.size() > 2 && n.exprs[2]) paso = numero(eval(*n.exprs[2], f));
                if (paso == 0) fallar("El paso del bucle 'Para' no puede ser cero (nunca terminaría)");
                avanzar(fi);
                Ctx c;
                c.k = Ctx::K::Para;
                c.nodo = &n;
                c.a = desde;
                c.b = hasta;
                c.c = paso;
                c.cnt = 0;
                frames[fi].ctxs.push_back(c);
                iteracion(fi);
                break;
            }
            case Nodo::Clase::RepetirHasta: {
                avanzar(fi);
                Ctx c;
                c.k = Ctx::K::Hasta;
                c.nodo = &n;
                frames[fi].ctxs.push_back(c);
                empujarBloque(fi, n.cuerpo);
                break;
            }
            case Nodo::Clase::Segun: {
                Valor v = eval(expr(0), f);
                const std::vector<Nodo>* elegido = &n.sino;
                for (const auto& caso : n.casos) {
                    if (!caso.valor) continue;
                    if (igual(v, eval(*caso.valor, f))) {
                        elegido = &caso.cuerpo;
                        break;
                    }
                }
                avanzar(fi);
                if (!elegido->empty()) empujarBloque(fi, *elegido);
                break;
            }
            case Nodo::Clase::CrearLista: {
                Valor l = Valor::deLista();
                limitarLista(n.exprs.size());
                size_t nodos = 0;
                for (auto& e : n.exprs) {
                    Valor v = eval(*e, f);
                    validarElemento(v, nodos);
                    nodos += v.tipo == Valor::Tipo::Lista ? contarNodos(v, kMaxNodos) : 1;
                    l.lista.push_back(std::move(v));
                }
                avanzar(fi);
                f.vars[n.nombre] = std::move(l);
                break;
            }
            case Nodo::Clase::AgregarLista: {
                Valor v = eval(expr(0), f);
                Valor& lst = listaVar(n.nombre, f);
                limitarLista(lst.lista.size() + 1);
                validarElemento(v, v.tipo == Valor::Tipo::Lista ? contarNodos(lst, kMaxNodos) : 0);
                avanzar(fi);
                lst.lista.push_back(std::move(v));
                break;
            }
            case Nodo::Clase::QuitarLista: {
                Valor iv = eval(expr(0), f);
                Valor& lst = listaVar(n.nombre, f);
                size_t pos = indiceValido(iv, lst.lista.size(), n.nombre);
                avanzar(fi);
                lst.lista.erase(lst.lista.begin() + static_cast<long>(pos));
                break;
            }
            case Nodo::Clase::InvertirLista: {
                Valor& lst = listaVar(n.nombre, f);
                avanzar(fi);
                std::reverse(lst.lista.begin(), lst.lista.end());
                break;
            }
            case Nodo::Clase::DefinirFuncion:
                avanzar(fi);
                break;
            case Nodo::Clase::Llamar: {
                std::vector<Valor> args;
                auto it = prog.funciones.find(n.nombre);
                if (it == prog.funciones.end()) {
                    for (auto& a : n.exprs) args.push_back(eval(*a, f));
                    bool existe = false;
                    Valor r = predefinida(n.nombre, args, existe);
                    if (!existe) fallar("La función '" + n.nombre + "' no existe");
                    avanzar(fi);
                    if (!n.destino.empty()) f.vars[n.destino] = std::move(r);
                    break;
                }
                for (auto& a : n.exprs) args.push_back(eval(*a, f));
                avanzar(fi);
                iniciarLlamada(it->second, n.nombre, args, nullptr, n.destino, n.linea);
                break;
            }
            case Nodo::Clase::Devolver: {
                bool tiene = !n.exprs.empty() && n.exprs[0];
                Valor v;
                if (tiene) v = eval(*n.exprs[0], f);
                avanzar(fi);
                doReturn(tiene, v);
                break;
            }
            case Nodo::Clase::Detener:
                fin = true;
                break;
        }
    }

    Valor& listaVar(const std::string& nombre, Frame& f) {
        auto it = f.vars.find(nombre);
        if (it == f.vars.end()) fallar("La variable '" + nombre + "' no tiene valor todavía");
        if (it->second.tipo != Valor::Tipo::Lista)
            fallar("'" + nombre + "' no es una lista, es " + describir(it->second));
        return it->second;
    }

    // Procesa el bucle pendiente en la cima de la pila (un paso = una comprobacion de condicion).
    void iteracion(size_t fi) {
        Frame& f = frames[fi];
        Ctx c = f.ctxs.back();  // copia: puede cambiar el vector
        const Nodo& n = *c.nodo;
        switch (c.k) {
            case Ctx::K::Mientras: {
                if (n.exprs.empty() || !n.exprs[0]) fallar("Falta la condición del bucle");
                bool cond = logico(eval(*n.exprs[0], f));
                f.memo.clear();
                if (cond) empujarBloque(fi, n.cuerpo);
                else f.ctxs.pop_back();
                break;
            }
            case Ctx::K::Veces:
                if (c.cnt > 0) {
                    --f.ctxs.back().cnt;
                    empujarBloque(fi, n.cuerpo);
                } else {
                    f.ctxs.pop_back();
                }
                break;
            case Ctx::K::Para: {
                double val = c.a + static_cast<double>(c.cnt) * c.c;
                double eps = 1e-9 * std::fabs(c.c);
                bool dentro = c.c > 0 ? (val <= c.b + eps) : (val >= c.b - eps);
                if (dentro) {
                    f.vars[n.nombre] = Valor::deNumero(val);
                    ++f.ctxs.back().cnt;
                    empujarBloque(fi, n.cuerpo);
                } else {
                    f.ctxs.pop_back();
                }
                break;
            }
            case Ctx::K::Hasta: {
                if (n.exprs.empty() || !n.exprs[0]) fallar("Falta la condición de salida del bucle");
                bool cond = logico(eval(*n.exprs[0], f));
                f.memo.clear();
                if (cond) f.ctxs.pop_back();
                else empujarBloque(fi, n.cuerpo);
                break;
            }
            case Ctx::K::Bloque: break;
        }
    }
};

// ============================================================================

Interprete::Interprete(const Programa& programa, EntradaSalida& es) : impl_(nullptr) {
    impl_ = new Impl(*this, programa, es);
}
Interprete::~Interprete() { delete impl_; }

void Interprete::reiniciar() { impl_->reiniciar(); }
bool Interprete::paso() { return impl_->paso(); }
void Interprete::ejecutarTodo() {
    while (impl_->paso()) {
    }
}
int Interprete::lineaActual() const { return impl_->lineaInterna(); }
const std::map<std::string, Valor>& Interprete::variables() const { return impl_->frames.back().vars; }
bool Interprete::termino() const { return impl_->fin || impl_->hayError; }
bool Interprete::huboError() const { return impl_->hayError; }
const Diagnostico& Interprete::error() const { return impl_->diag; }

}  // namespace alglen
