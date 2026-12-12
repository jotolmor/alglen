// Alglen - exportadores a C++17 y Python 3 (Task 5)
//
// CRITERIO DE TIPADO (C++)
//   Alglen es dinamico, C++ no. Antes de generar se hace una INFERENCIA DE TIPOS por variable
//   (clase Analisis): cada variable, parametro y valor devuelto recibe uno de
//   numero (double), texto (std::string), logico (bool), lista de numeros / textos / logicos
//   (std::vector<...>) o "dinamico". Los tipos solo suben en un retículo (desconocido ->
//   concreto -> dinamico) y se itera hasta el punto fijo, asi que siempre termina.
//   * Un programa "normal" (cada variable siempre del mismo tipo) produce C++ simple y legible:
//     double, std::string, bool, std::vector<double>. Ej.: "double suma = 0;".
//   * Si una variable mezcla tipos (p. ej. recibe un numero y un texto), o un parametro recibe
//     tipos distintos, o no se puede saber, SOLO ESA variable pasa a "Val", un tipo variante
//     definido en el propio codigo generado (numero/texto/logico/lista). Val tiene todos los
//     operadores, asi que el codigo SIEMPRE compila y se comporta como el interprete.
//   * Las variables que solo reciben "Leer" se tipan por su uso: si se usan en aritmetica o se
//     comparan con numeros son double (se convierte con al_numero), si solo se muestran o se
//     concatenan son texto, y si se comparan entre si son Val (numero o texto segun lo escrito).
//   * Las funciones auxiliares (formato de numeros, lectura, Val...) solo se incluyen cuando se
//     usan: un programa solo numerico no lleva Val.
//   * Listas base 1 de Alglen -> vectores base 0: el indice se convierte al generar
//     (l.at(i - 1)); un indice fuera de rango lanza excepcion y main lo informa.
//   Python es dinamico: se usa la misma inferencia solo para decidir copias de listas.
//
// LIMITACIONES CONOCIDAS: division por cero (C++ da inf, Python lanza ZeroDivisionError);
//   si el cuerpo de un "Para" modifica el contador, C++ lo respeta y Python no; funciones
//   no definidas se convierten en error en tiempo de ejecucion; "longitud" de texto cuenta
//   bytes en C++ (UTF-8) y caracteres en Python.
#include "exportar.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace alglen {
namespace {

using Op = Expr::Op;
using Clase = Nodo::Clase;

// ===================================================================== utilidades de texto

std::string traducirCp(unsigned cp) {
    switch (cp) {
        case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5: return "a";
        case 0xC0: case 0xC1: case 0xC2: case 0xC3: case 0xC4: case 0xC5: return "A";
        case 0xE8: case 0xE9: case 0xEA: case 0xEB: return "e";
        case 0xC8: case 0xC9: case 0xCA: case 0xCB: return "E";
        case 0xEC: case 0xED: case 0xEE: case 0xEF: return "i";
        case 0xCC: case 0xCD: case 0xCE: case 0xCF: return "I";
        case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: return "o";
        case 0xD2: case 0xD3: case 0xD4: case 0xD5: case 0xD6: return "O";
        case 0xF9: case 0xFA: case 0xFB: case 0xFC: return "u";
        case 0xD9: case 0xDA: case 0xDB: case 0xDC: return "U";
        case 0xF1: return "ny";
        case 0xD1: return "Ny";
        case 0xE7: return "c";
        case 0xC7: return "C";
        default: {
            char b[16];
            std::snprintf(b, sizeof b, "u%X", cp);
            return b;
        }
    }
}

// UTF-8 -> ASCII (tildes y enie transliteradas; otros caracteres como uXXXX)
std::string traducir(const std::string& s) {
    std::string r;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { r += static_cast<char>(c); ++i; continue; }
        unsigned cp = c;
        int n = 0;
        if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 1; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 2; }
        else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 3; }
        ++i;
        for (int k = 0; k < n && i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80; ++k, ++i)
            cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
        r += traducirCp(cp);
    }
    return r;
}

// Nombre normalizado (sin tildes, minusculas) para reconocer funciones predefinidas
std::string norm(const std::string& s) {
    std::string t = traducir(s);
    for (char& c : t) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return t;
}

std::string identBase(const std::string& s) {
    std::string t = traducir(s), r;
    for (char c : t) r += (std::isalnum(static_cast<unsigned char>(c)) || c == '_') ? c : '_';
    if (r.empty()) r = "v";
    if (std::isdigit(static_cast<unsigned char>(r[0])) || r[0] == '_') r = "v" + r;
    if (r.compare(0, 3, "al_") == 0) r = "v" + r;
    return r;
}

const std::set<std::string>& reservadasCpp() {
    static const std::set<std::string> r = {
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
        "case", "catch", "char", "char16_t", "char32_t", "class", "compl", "concept", "const",
        "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return",
        "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum",
        "explicit", "export", "extern", "false", "final", "float", "for", "friend", "goto", "if",
        "inline", "int", "long", "main", "mutable", "namespace", "new", "noexcept", "not", "not_eq",
        "nullptr", "operator", "or", "or_eq", "override", "private", "protected", "public",
        "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static",
        "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local",
        "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using",
        "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq", "std", "string",
        "vector", "cout", "cin", "cerr", "endl", "size_t", "Val", "exit", "abs", "pow", "sqrt",
        "round", "floor", "trunc", "fmod", "fabs", "min", "max", "getline", "NULL", "EOF", "errno",
        "stdin", "stdout", "stderr", "printf", "scanf", "puts", "e", "i0", "linea"};
    return r;
}

const std::set<std::string>& reservadasPy() {
    static const std::set<std::string> r = {
        "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class",
        "continue", "def", "del", "elif", "else", "except", "finally", "for", "from", "global", "if",
        "import", "in", "is", "lambda", "nonlocal", "not", "or", "pass", "raise", "return", "try",
        "while", "with", "yield", "math", "random", "sys", "copy", "print", "input", "len", "int",
        "float", "str", "bool", "list", "range", "abs", "round", "min", "max", "sum", "type",
        "object", "principal", "isinstance", "float", "dict", "set", "tuple", "map", "filter"};
    return r;
}

// Asigna identificadores validos y sin colisiones a nombres Alglen
struct Namer {
    const std::set<std::string>* res = nullptr;
    std::set<std::string> usados;
    std::map<std::string, std::string> ids;
    std::string id(const std::string& orig) {
        auto it = ids.find(orig);
        if (it != ids.end()) return it->second;
        std::string b = identBase(orig);
        if (res->count(b)) b += "_";
        std::string c = b;
        int k = 2;
        while (usados.count(c) || res->count(c)) c = b + "_" + std::to_string(k++);
        usados.insert(c);
        ids[orig] = c;
        return c;
    }
};

std::string escCpp(const std::string& s) {
    std::string r;
    for (unsigned char c : s) {
        switch (c) {
            case '\\': r += "\\\\"; break;
            case '"': r += "\\\""; break;
            case '\n': r += "\\n"; break;
            case '\r': r += "\\r"; break;
            case '\t': r += "\\t"; break;
            case '?':  // evita trigrafos (??/ ...)
                r += (!r.empty() && r.back() == '?') ? "\\?" : "?";
                break;
            default:
                if (c < 0x20 || c == 0x7F) {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\%03o", c);
                    r += b;
                } else {
                    r += static_cast<char>(c);
                }
        }
    }
    return r;
}

std::string escPy(const std::string& s) {
    std::string r;
    for (unsigned char c : s) {
        switch (c) {
            case '\\': r += "\\\\"; break;
            case '"': r += "\\\""; break;
            case '\n': r += "\\n"; break;
            case '\r': r += "\\r"; break;
            case '\t': r += "\\t"; break;
            default:
                if (c < 0x20 || c == 0x7F) {
                    char b[8];
                    std::snprintf(b, sizeof b, "\\x%02x", c);
                    r += b;
                } else {
                    r += static_cast<char>(c);
                }
        }
    }
    return r;
}

// Texto seguro para un comentario de una linea
std::string paraComentario(const std::string& s) {
    std::string r;
    for (char c : s) r += (c == '\n' || c == '\r') ? ' ' : c;
    while (!r.empty() && (r.back() == '\\' || r.back() == ' ' || r.back() == '\t')) r.pop_back();
    return r;
}

bool esEntero(double v) { return std::floor(v) == v && std::fabs(v) < 1e15; }

// Representacion decimal mas corta que reconstruye exactamente v
std::string numCorto(double v) {
    char buf[40];
    for (int pr = 1; pr <= 17; ++pr) {
        std::snprintf(buf, sizeof buf, "%.*g", pr, v);
        if (std::strtod(buf, nullptr) == v) break;
    }
    return buf;
}

// Igual que Valor::aTexto para numeros
std::string textoNumero(double v) {
    char buf[64];
    if (esEntero(v))
        std::snprintf(buf, sizeof buf, "%.0f", v);
    else
        std::snprintf(buf, sizeof buf, "%.10g", v);
    return buf;
}


// Sangra todas las lineas no vacias
std::string sangrar(const std::string& t, int n) {
    std::string r, pad(static_cast<size_t>(n) * 4, ' ');
    size_t i = 0;
    while (i < t.size()) {
        size_t j = t.find('\n', i);
        if (j == std::string::npos) j = t.size();
        if (j > i) r += pad + t.substr(i, j - i);
        r += '\n';
        i = j + 1;
    }
    return r;
}

struct Sal {
    std::string s;
    void l(int ind, const std::string& t) {
        s.append(static_cast<size_t>(ind) * 4, ' ');
        s += t;
        s += '\n';
    }
    void coment(int ind, const Nodo& n, const char* marca) {
        if (!n.textoOriginal.empty()) l(ind, std::string(marca) + " " + paraComentario(n.textoOriginal));
    }
};

const ExprPtr& cero() {
    static const ExprPtr c = std::make_shared<Expr>();
    return c;
}
const ExprPtr& A(const Expr& e, size_t i) { return i < e.args.size() && e.args[i] ? e.args[i] : cero(); }
const ExprPtr& X(const Nodo& n, size_t i) { return i < n.exprs.size() && n.exprs[i] ? n.exprs[i] : cero(); }

// ===================================================================== analisis de tipos

enum class T { Unk, Num, Txt, Log, LUnk, LNum, LTxt, LLog, Dyn };

bool esLista(T t) { return t == T::LUnk || t == T::LNum || t == T::LTxt || t == T::LLog; }
bool numSimple(T t) { return t == T::Num || t == T::Unk; }

T unir(T a, T b) {
    if (a == b) return a;
    if (a == T::Unk) return b;
    if (b == T::Unk) return a;
    if (a == T::LUnk && esLista(b)) return b;
    if (b == T::LUnk && esLista(a)) return a;
    return T::Dyn;
}
T listaDe(T e) {
    switch (e) {
        case T::Num: return T::LNum;
        case T::Txt: return T::LTxt;
        case T::Log: return T::LLog;
        case T::Unk: return T::LUnk;
        default: return T::Dyn;
    }
}
T elemDe(T l) {
    switch (l) {
        case T::LNum: return T::Num;
        case T::LTxt: return T::Txt;
        case T::LLog: return T::Log;
        case T::LUnk: case T::Unk: return T::Unk;
        default: return T::Dyn;
    }
}

struct Ambito {
    std::map<std::string, T> var;
    std::vector<std::string> orden;
    std::set<std::string> leidas;
    std::set<std::string> params;
};

struct Fn {
    std::string clave;
    const Nodo* nodo = nullptr;
    Ambito amb;
    T ret = T::Unk;
    bool valorUsado = false;
};

enum class Pre { Ninguna, Raiz, Abs, Redondear, Entero, Longitud, Mayuscula, Minuscula, Aleatorio, Texto, Numero };

Pre predefinida(const std::string& nombre) {
    std::string n = norm(nombre);
    if (n == "raiz") return Pre::Raiz;
    if (n == "abs") return Pre::Abs;
    if (n == "redondear") return Pre::Redondear;
    if (n == "entero") return Pre::Entero;
    if (n == "longitud") return Pre::Longitud;
    if (n == "mayuscula" || n == "mayusculas") return Pre::Mayuscula;
    if (n == "minuscula" || n == "minusculas") return Pre::Minuscula;
    if (n == "aleatorio") return Pre::Aleatorio;
    if (n == "texto") return Pre::Texto;
    if (n == "numero") return Pre::Numero;
    return Pre::Ninguna;
}

bool esComparacion(const std::string& o) {
    return o == "==" || o == "!=" || o == "<" || o == "<=" || o == ">" || o == ">=";
}

class Analisis {
public:
    explicit Analisis(const Programa& p) : prog_(p) {
        for (auto& kv : p.funciones) agregarFn(kv.first, kv.second);
        for (auto& n : p.instrucciones)
            if (n.clase == Clase::DefinirFuncion && !fns.count(n.nombre)) agregarFn(n.nombre, n);
        for (auto& kv : fns) {
            for (auto& par : kv.second.nodo->params) {
                registrar(kv.second.amb, par);
                kv.second.amb.params.insert(par);
            }
        }
        punto_fijo();
        fase2_ = true;
        punto_fijo();
        valoresPorDefecto();
        punto_fijo();
    }

    Ambito global;
    std::map<std::string, Fn> fns;
    std::vector<std::string> ordenFns;

    Fn* hallar(const std::string& n) {
        auto it = fns.find(n);
        if (it != fns.end()) return &it->second;
        auto j = porNorm_.find(norm(n));
        return j == porNorm_.end() ? nullptr : &fns.find(j->second)->second;
    }
    const Fn* hallar(const std::string& n) const { return const_cast<Analisis*>(this)->hallar(n); }

    // Tipo de una expresion segun el estado actual (sin efectos laterales)
    T tipo(const Ambito& a, const ExprPtr& ep) const {
        const Expr& e = *ep;
        switch (e.op) {
            case Op::Num: return T::Num;
            case Op::Txt: return T::Txt;
            case Op::Log: return T::Log;
            case Op::Var: {
                auto it = a.var.find(e.nombre);
                return it == a.var.end() ? T::Unk : it->second;
            }
            case Op::Un:
                if (e.nombre == "no") return T::Log;
                return numSimple(tipo(a, A(e, 0))) ? T::Num : T::Dyn;
            case Op::Bin: {
                const std::string& o = e.nombre;
                if (o == "&") return T::Txt;
                if (o == "y" || o == "o" || esComparacion(o)) return T::Log;
                return numSimple(tipo(a, A(e, 0))) && numSimple(tipo(a, A(e, 1))) ? T::Num : T::Dyn;
            }
            case Op::Elemento: return elemDe(tipo(a, A(e, 0)));
            case Op::Longitud: return T::Num;
            case Op::Llamada: {
                if (const Fn* f = hallar(e.nombre)) return f->ret;
                switch (predefinida(e.nombre)) {
                    case Pre::Mayuscula: case Pre::Minuscula: case Pre::Texto: return T::Txt;
                    case Pre::Ninguna: return T::Dyn;
                    default: return T::Num;
                }
            }
        }
        return T::Dyn;
    }

private:
    const Programa& prog_;
    bool cambio_ = false;
    bool fase2_ = false;
    std::map<std::string, std::string> porNorm_;

    void agregarFn(const std::string& clave, const Nodo& n) {
        Fn f;
        f.clave = clave;
        f.nodo = &n;
        fns[clave] = f;
        ordenFns.push_back(clave);
        porNorm_[norm(clave)] = clave;
    }

    static void registrar(Ambito& a, const std::string& n) {
        if (!a.var.count(n)) {
            a.var[n] = T::Unk;
            a.orden.push_back(n);
        }
    }
    void setVar(Ambito& a, const std::string& n, T t) {
        registrar(a, n);
        if (t == T::Unk) return;
        T nuevo = unir(a.var[n], t);
        if (nuevo != a.var[n]) {
            a.var[n] = nuevo;
            cambio_ = true;
        }
    }
    void quiero(Ambito& a, const ExprPtr& e, T t) {
        if (e->op == Op::Var) {
            registrar(a, e->nombre);
            if (a.var[e->nombre] == T::Unk && t != T::Unk) {
                a.var[e->nombre] = t;
                cambio_ = true;
            }
        }
    }

    void punto_fijo() {
        for (int i = 0; i < 300; ++i) {
            cambio_ = false;
            bloque(global, nullptr, prog_.instrucciones);
            for (auto& kv : fns) bloque(kv.second.amb, &kv.second, kv.second.nodo->cuerpo);
            if (!cambio_) break;
        }
    }

    void valoresPorDefecto() {
        auto def = [&](Ambito& a) {
            for (auto& kv : a.var) {
                if (kv.second == T::Unk) {
                    bool leida = a.leidas.count(kv.first) && !a.params.count(kv.first);
                    kv.second = leida ? T::Txt : T::Dyn;
                } else if (kv.second == T::LUnk) {
                    kv.second = T::LNum;
                }
            }
        };
        def(global);
        for (auto& kv : fns) {
            def(kv.second.amb);
            if (kv.second.ret == T::Unk && kv.second.valorUsado) kv.second.ret = T::Dyn;
            if (kv.second.ret == T::LUnk) kv.second.ret = T::LNum;
        }
    }

    void llamarFn(Ambito& a, Fn& f, const std::vector<ExprPtr>& args, const std::vector<T>& ts) {
        const auto& ps = f.nodo->params;
        for (size_t i = 0; i < ps.size() && i < args.size(); ++i) {
            T pt = f.amb.var[ps[i]];
            if (ts[i] == T::Unk) {
                if (pt != T::Unk && pt != T::Dyn) quiero(a, args[i], pt);
            } else {
                setVar(f.amb, ps[i], ts[i]);
            }
        }
    }

    T expr(Ambito& a, const ExprPtr& ep) {
        const Expr& e = *ep;
        switch (e.op) {
            case Op::Num: case Op::Txt: case Op::Log: break;
            case Op::Var: registrar(a, e.nombre); break;
            case Op::Un: {
                T t = expr(a, A(e, 0));
                if (e.nombre != "no" && numSimple(t)) quiero(a, A(e, 0), T::Num);
                break;
            }
            case Op::Bin: {
                T ta = expr(a, A(e, 0)), tb = expr(a, A(e, 1));
                const std::string& o = e.nombre;
                if (o == "&" || o == "y" || o == "o") break;
                if (esComparacion(o)) {
                    auto simple = [](T t) { return t == T::Num || t == T::Txt || t == T::Log; };
                    if (ta == T::Unk && simple(tb)) quiero(a, A(e, 0), tb);
                    if (tb == T::Unk && simple(ta)) quiero(a, A(e, 1), ta);
                    if (fase2_ && ta == T::Unk && tb == T::Unk) {
                        // ordenar (<, >...) pide numeros; igualdad entre dos entradas: dinamico
                        T t = (o == "==" || o == "!=") ? T::Dyn : T::Num;
                        if (A(e, 0)->op == Op::Var) setVar(a, A(e, 0)->nombre, t);
                        if (A(e, 1)->op == Op::Var) setVar(a, A(e, 1)->nombre, t);
                    }
                } else {
                    if (numSimple(tb)) quiero(a, A(e, 0), T::Num);
                    if (numSimple(ta)) quiero(a, A(e, 1), T::Num);
                }
                break;
            }
            case Op::Elemento: {
                expr(a, A(e, 0));
                expr(a, A(e, 1));
                quiero(a, A(e, 1), T::Num);
                break;
            }
            case Op::Longitud: expr(a, A(e, 0)); break;
            case Op::Llamada: {
                std::vector<T> ts;
                for (auto& x : e.args) ts.push_back(expr(a, x));
                if (Fn* f = hallar(e.nombre)) {
                    f->valorUsado = true;
                    llamarFn(a, *f, e.args, ts);
                } else {
                    T pedido = T::Unk;
                    switch (predefinida(e.nombre)) {
                        case Pre::Raiz: case Pre::Abs: case Pre::Redondear: case Pre::Entero:
                        case Pre::Aleatorio: pedido = T::Num; break;
                        case Pre::Mayuscula: case Pre::Minuscula: case Pre::Numero: pedido = T::Txt; break;
                        default: break;
                    }
                    if (pedido != T::Unk)
                        for (auto& x : e.args) quiero(a, x, pedido);
                }
                break;
            }
        }
        return tipo(a, ep);
    }

    void comparar(Ambito& a, const ExprPtr& x, const ExprPtr& y) {
        T tx = tipo(a, x), ty = tipo(a, y);
        auto simple = [](T t) { return t == T::Num || t == T::Txt || t == T::Log; };
        if (tx == T::Unk && simple(ty)) quiero(a, x, ty);
        if (ty == T::Unk && simple(tx)) quiero(a, y, tx);
        if (fase2_ && tx == T::Unk && ty == T::Unk) {
            if (x->op == Op::Var) setVar(a, x->nombre, T::Dyn);
            if (y->op == Op::Var) setVar(a, y->nombre, T::Dyn);
        }
    }

    void bloque(Ambito& a, Fn* fn, const std::vector<Nodo>& b) {
        for (const Nodo& n : b) nodo(a, fn, n);
    }

    void nodo(Ambito& a, Fn* fn, const Nodo& n) {
        switch (n.clase) {
            case Clase::Leer:
                registrar(a, n.nombre);
                a.leidas.insert(n.nombre);
                if (!n.exprs.empty() && n.exprs[0]) expr(a, n.exprs[0]);
                if (esLista(a.var[n.nombre])) setVar(a, n.nombre, T::Dyn);
                break;
            case Clase::Escribir:
                for (auto& e : n.exprs) if (e) expr(a, e);
                break;
            case Clase::Asignar: {
                T t = expr(a, X(n, 0));
                setVar(a, n.nombre, t);
                // x = y con y sin tipo todavia: y toma el tipo que ya tenga x
                T tx = a.var[n.nombre];
                if (t == T::Unk && (tx == T::Num || tx == T::Txt || tx == T::Log)) quiero(a, X(n, 0), tx);
                break;
            }
            case Clase::AsignarElemento: {
                expr(a, X(n, 0));
                quiero(a, X(n, 0), T::Num);
                T tv = expr(a, X(n, 1));
                setVar(a, n.nombre, listaDe(tv));
                break;
            }
            case Clase::Si:
                expr(a, X(n, 0));
                bloque(a, fn, n.cuerpo);
                bloque(a, fn, n.sino);
                break;
            case Clase::Mientras:
                expr(a, X(n, 0));
                bloque(a, fn, n.cuerpo);
                break;
            case Clase::RepetirVeces:
                expr(a, X(n, 0));
                quiero(a, X(n, 0), T::Num);
                bloque(a, fn, n.cuerpo);
                break;
            case Clase::Para:
                setVar(a, n.nombre, T::Num);
                for (size_t i = 0; i < 3 && i < n.exprs.size(); ++i)
                    if (n.exprs[i]) {
                        expr(a, n.exprs[i]);
                        quiero(a, n.exprs[i], T::Num);
                    }
                bloque(a, fn, n.cuerpo);
                break;
            case Clase::RepetirHasta:
                bloque(a, fn, n.cuerpo);
                expr(a, X(n, 0));
                break;
            case Clase::Segun:
                expr(a, X(n, 0));
                for (auto& c : n.casos) {
                    if (c.valor) {
                        expr(a, c.valor);
                        comparar(a, X(n, 0), c.valor);
                    }
                    bloque(a, fn, c.cuerpo);
                }
                bloque(a, fn, n.sino);
                break;
            case Clase::CrearLista: {
                T tl = T::LUnk;
                for (auto& e : n.exprs) if (e) tl = unir(tl, listaDe(expr(a, e)));
                setVar(a, n.nombre, tl);
                break;
            }
            case Clase::AgregarLista: {
                T tv = expr(a, X(n, 0));
                T el = elemDe(a.var[n.nombre]);
                if (tv == T::Unk && (el == T::Num || el == T::Txt || el == T::Log)) quiero(a, X(n, 0), el);
                setVar(a, n.nombre, listaDe(tv));
                break;
            }
            case Clase::QuitarLista:
                expr(a, X(n, 0));
                quiero(a, X(n, 0), T::Num);
                setVar(a, n.nombre, T::LUnk);
                break;
            case Clase::InvertirLista:
                setVar(a, n.nombre, T::LUnk);
                break;
            case Clase::DefinirFuncion: break;
            case Clase::Llamar: {
                std::vector<T> ts;
                for (auto& e : n.exprs) ts.push_back(e ? expr(a, e) : T::Unk);
                Fn* f = hallar(n.nombre);
                if (f) {
                    if (!n.destino.empty()) f->valorUsado = true;
                    llamarFn(a, *f, n.exprs, ts);
                }
                if (!n.destino.empty()) setVar(a, n.destino, f ? f->ret : T::Dyn);
                break;
            }
            case Clase::Devolver:
                if (!n.exprs.empty() && n.exprs[0]) {
                    T t = expr(a, n.exprs[0]);
                    if (fn && t == T::Unk && (fn->ret == T::Num || fn->ret == T::Txt || fn->ret == T::Log))
                        quiero(a, n.exprs[0], fn->ret);
                    if (fn && t != T::Unk) {
                        T nuevo = unir(fn->ret, t);
                        if (nuevo != fn->ret) {
                            fn->ret = nuevo;
                            cambio_ = true;
                        }
                    }
                }
                break;
            case Clase::Detener: break;
        }
    }
};

// Variables que asigna un bloque (incluye bloques anidados)
void asignadas(const std::vector<Nodo>& b, std::set<std::string>& s) {
    for (const Nodo& n : b) {
        switch (n.clase) {
            case Clase::Leer: case Clase::Asignar: case Clase::AsignarElemento: case Clase::CrearLista:
            case Clase::AgregarLista: case Clase::QuitarLista: case Clase::InvertirLista: case Clase::Para:
                s.insert(n.nombre);
                break;
            case Clase::Llamar:
                if (!n.destino.empty()) s.insert(n.destino);
                break;
            default: break;
        }
        asignadas(n.cuerpo, s);
        asignadas(n.sino, s);
        for (auto& c : n.casos) asignadas(c.cuerpo, s);
    }
}

void varsDe(const ExprPtr& e, std::set<std::string>& s) {
    if (!e) return;
    if (e->op == Op::Var) s.insert(e->nombre);
    for (auto& a : e->args) varsDe(a, s);
}

// Expresion sin efectos ni resultados aleatorios (se puede evaluar varias veces)
bool pura(const ExprPtr& e, const Analisis& an) {
    if (!e) return true;
    if (e->op == Op::Llamada) {
        if (an.hallar(e->nombre) || predefinida(e->nombre) == Pre::Aleatorio ||
            predefinida(e->nombre) == Pre::Ninguna)
            return false;
    }
    for (auto& a : e->args)
        if (!pura(a, an)) return false;
    return true;
}

// Resultado de generar una expresion
struct R {
    std::string c;             // codigo
    T t = T::Dyn;              // tipo
    int p = 9;                 // precedencia (1 || ... 9 atomo)
    bool cst = false;          // literal Num/Txt/Log: raw = su texto
    std::string raw;
    bool lit = false;          // literal numerico entero (v)
    double v = 0;
    bool bare = false;         // C++: c es un literal "..." sin envolver en std::string
};

std::string par(const R& r, int need) { return r.p < need ? "(" + r.c + ")" : r.c; }

int precBin(const std::string& o) {
    if (o == "o") return 1;
    if (o == "y") return 2;
    if (esComparacion(o)) return 4;
    if (o == "+" || o == "-" || o == "&") return 5;
    return 6;
}

// ===================================================================== generador C++

struct HelperCpp {
    const char* nombre;
    std::vector<const char*> deps;
    const char* texto;
};

const std::vector<HelperCpp>& helpersCpp() {
    static const std::vector<HelperCpp> h = {
        {"fmt", {}, R"CPP(// Muestra un numero como Alglen: enteros sin decimales
inline std::string al_fmt(double x) {
    char buf[64];
    if (std::floor(x) == x && std::fabs(x) < 1e15)
        std::snprintf(buf, sizeof buf, "%.0f", x);
    else
        std::snprintf(buf, sizeof buf, "%.10g", x);
    return buf;
}
inline std::string al_fmt(bool b) { return b ? "verdadero" : "falso"; }
inline std::string al_fmt(const std::string& s) { return s; }
template <class X>
std::string al_fmt(const std::vector<X>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += ", ";
        s += al_fmt(static_cast<X>(v[i]));
    }
    return s + "]";
}
)CPP"},
        {"numero", {}, R"CPP(// Convierte texto a numero (devuelve false si no es un numero)
inline bool al_a_numero(const std::string& t, double& v) {
    std::string s = t;
    for (char& c : s) if (c == ',') c = '.';
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    s = s.substr(a, b - a);
    if (s.empty()) return false;
    for (char c : s)
        if (!(std::isdigit(static_cast<unsigned char>(c)) || c == '+' || c == '-' || c == '.' || c == 'e' || c == 'E'))
            return false;
    char* fin = nullptr;
    double x = std::strtod(s.c_str(), &fin);
    if (fin == s.c_str() || *fin != '\0' || !std::isfinite(x)) return false;
    v = x;
    return true;
}
inline double al_numero(const std::string& t) {
    double v = 0;
    return al_a_numero(t, v) ? v : 0;
}
)CPP"},
        {"leer", {}, R"CPP(// Lee una linea de la entrada
inline std::string al_leer() {
    std::string s;
    std::getline(std::cin, s);
    if (!s.empty() && s.back() == '\r') s.pop_back();
    return s;
}
)CPP"},
        {"u8", {}, R"CPP(// Textos UTF-8: se cuentan y se indexan caracteres, no bytes
inline std::vector<std::string> al_caracteres(const std::string& s) {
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
inline double al_longitud_txt(const std::string& s) { return static_cast<double>(al_caracteres(s).size()); }
inline std::string al_caracter(const std::string& s, double i) {
    std::vector<std::string> cs = al_caracteres(s);
    if (i < 1 || i >= static_cast<double>(cs.size()) + 1) throw std::out_of_range("indice fuera de rango");
    return cs[static_cast<size_t>(i) - 1];
}
inline std::string al_caja(const std::string& s, bool mayus) {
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
)CPP"},
        {"val", {"fmt", "numero", "u8"}, R"CPP(// Valor dinamico (numero, texto, logico o lista) para variables que cambian de tipo
struct Val {
    enum Tipo { Nulo, Numero, Texto, Logico, Lista };
    Tipo tipo = Nulo;
    double n = 0;
    std::string s;
    bool b = false;
    std::vector<Val> l;
    Val() {}
    Val(double x) : tipo(Numero), n(x) {}
    Val(int x) : tipo(Numero), n(x) {}
    Val(bool x) : tipo(Logico), b(x) {}
    Val(const char* x) : tipo(Texto), s(x) {}
    Val(const std::string& x) : tipo(Texto), s(x) {}
    template <class X>
    Val(const std::vector<X>& v) : tipo(Lista) {
        for (const auto& e : v) l.push_back(Val(e));
    }
    static Val lista() { Val v; v.tipo = Lista; return v; }
    double num() const {
        switch (tipo) {
            case Numero: return n;
            case Logico: return b ? 1 : 0;
            case Texto: return al_numero(s);
            default: return 0;
        }
    }
    bool cond() const {
        switch (tipo) {
            case Numero: return n != 0;
            case Logico: return b;
            case Texto: return !s.empty();
            case Lista: return !l.empty();
            default: return false;
        }
    }
    std::string str() const {
        switch (tipo) {
            case Numero: return al_fmt(n);
            case Texto: return s;
            case Logico: return al_fmt(b);
            case Lista: {
                std::string r = "[";
                for (size_t i = 0; i < l.size(); ++i) {
                    if (i) r += ", ";
                    r += l[i].str();
                }
                return r + "]";
            }
            default: return "";
        }
    }
    double longitud() const { return tipo == Lista ? static_cast<double>(l.size()) : al_longitud_txt(str()); }
    Val ver(double i) const {
        if (tipo == Texto) return Val(al_caracter(s, i));
        if (tipo != Lista || i < 1 || i > static_cast<double>(l.size())) throw std::out_of_range("indice fuera de rango");
        return l[static_cast<size_t>(i) - 1];
    }
    Val& en(double i) {
        if (tipo != Lista || i < 1 || i > static_cast<double>(l.size())) throw std::out_of_range("indice fuera de rango");
        return l[static_cast<size_t>(i) - 1];
    }
    void agregar(const Val& v) { tipo = Lista; l.push_back(v); }
    void quitar(double i) {
        en(i);
        l.erase(l.begin() + static_cast<long>(i - 1));
    }
    void invertir() { std::reverse(l.begin(), l.end()); }
};
inline Val operator+(const Val& a, const Val& b) {
    if (a.tipo == Val::Texto || b.tipo == Val::Texto) return Val(a.str() + b.str());
    return Val(a.num() + b.num());
}
inline Val operator-(const Val& a, const Val& b) { return Val(a.num() - b.num()); }
inline Val operator*(const Val& a, const Val& b) { return Val(a.num() * b.num()); }
inline Val operator/(const Val& a, const Val& b) { return Val(a.num() / b.num()); }
inline Val operator-(const Val& a) { return Val(-a.num()); }
inline Val al_mod(const Val& a, const Val& b) { return Val(std::fmod(a.num(), b.num())); }
inline Val al_pot(const Val& a, const Val& b) { return Val(std::pow(a.num(), b.num())); }
inline bool operator==(const Val& a, const Val& b) {
    if (a.tipo != b.tipo) return false;
    switch (a.tipo) {
        case Val::Numero: return a.n == b.n;
        case Val::Texto: return a.s == b.s;
        case Val::Logico: return a.b == b.b;
        case Val::Lista: return a.str() == b.str();
        default: return true;
    }
}
inline bool operator!=(const Val& a, const Val& b) { return !(a == b); }
inline bool operator<(const Val& a, const Val& b) {
    if (a.tipo == Val::Texto && b.tipo == Val::Texto) return a.s < b.s;
    return a.num() < b.num();
}
inline bool operator>(const Val& a, const Val& b) { return b < a; }
inline bool operator<=(const Val& a, const Val& b) { return !(b < a); }
inline bool operator>=(const Val& a, const Val& b) { return !(a < b); }
)CPP"},
        {"leerval", {"leer", "val"}, R"CPP(// Lee una linea: numero si lo parece, texto si no
inline Val al_leer_val() {
    std::string s = al_leer();
    double v = 0;
    if (al_a_numero(s, v)) return Val(v);
    return Val(s);
}
)CPP"},
        {"indef", {"val"}, R"CPP(inline Val al_indefinida(const std::string& nombre) {
    throw std::runtime_error("la funcion '" + nombre + "' no esta definida");
}
)CPP"},
        {"aleat", {}, R"CPP(// Entero al azar entre a y b (ambos incluidos)
inline double al_aleatorio(double a, double b) {
    static std::mt19937 gen{std::random_device{}()};
    long long lo = static_cast<long long>(std::floor(a)), hi = static_cast<long long>(std::floor(b));
    if (lo > hi) std::swap(lo, hi);
    return static_cast<double>(std::uniform_int_distribution<long long>(lo, hi)(gen));
}
)CPP"},
        {"redondear", {}, R"CPP(// Redondea a 'dec' decimales
inline double al_redondear(double x, double dec) {
    double m = std::pow(10.0, dec);
    return std::round(x * m) / m;
}
)CPP"},
        {"mayus", {"u8"}, R"CPP(inline std::string al_mayus(const std::string& s) {
    return al_caja(s, true);
}
)CPP"},
        {"minus", {"u8"}, R"CPP(inline std::string al_minus(const std::string& s) {
    return al_caja(s, false);
}
)CPP"},
        {"quitar", {}, R"CPP(// Quita el elemento i (base 1) de una lista
template <class X>
void al_quitar(std::vector<X>& v, double i) {
    if (i < 1 || i > static_cast<double>(v.size())) throw std::out_of_range("indice fuera de rango");
    v.erase(v.begin() + static_cast<long>(i - 1));
}
)CPP"},
    };
    return h;
}

struct Ctx {
    Ambito* amb = nullptr;
    Fn* fn = nullptr;
    Namer namer;
    int cont = 0;
    bool principal = false;
};

class GenCpp {
public:
    explicit GenCpp(const Programa& p) : prog_(p), an_(p) {}

    std::string generar() {
        // identificadores de funciones
        fnNamer_.res = &reservadasCpp();
        for (auto& clave : an_.ordenFns) fnIds_[clave] = fnNamer_.id(clave);
        for (auto& kv : fnIds_) resLocal_.insert(kv.second);
        resLocal_.insert(reservadasCpp().begin(), reservadasCpp().end());

        std::string protos, defs;
        for (auto& clave : an_.ordenFns) {
            Fn& f = an_.fns[clave];
            Ctx cx;
            cx.amb = &f.amb;
            cx.fn = &f;
            cx.namer.res = &resLocal_;
            std::string firma = tipoRet(f.ret) + " " + fnIds_[clave] + "(";
            for (size_t i = 0; i < f.nodo->params.size(); ++i) {
                if (i) firma += ", ";
                firma += tipoC(f.amb.var[f.nodo->params[i]]) + " " + cx.namer.id(f.nodo->params[i]);
            }
            firma += ")";
            protos += firma + ";\n";
            Sal s;
            if (!f.nodo->textoOriginal.empty()) s.l(0, "// " + paraComentario(f.nodo->textoOriginal));
            s.l(0, firma + " {");
            declarar(cx, s, 1, true);
            bloque(cx, f.nodo->cuerpo, s, 1);
            const auto& cu = f.nodo->cuerpo;
            if (f.ret != T::Unk && (cu.empty() || cu.back().clase != Clase::Devolver)) s.l(1, "return {};");
            s.l(0, "}");
            defs += s.s + "\n";
        }

        Ctx mc;
        mc.amb = &an_.global;
        mc.namer.res = &resLocal_;
        mc.principal = true;
        Sal vars, cuerpo;
        declarar(mc, vars, 1, false);
        bloque(mc, prog_.instrucciones, cuerpo, 1);
        std::string cu = cuerpo.s;
        if (lanza_) cu = sangrar(cu, 1);

        std::string main = "int main() {\n" + vars.s;
        if (lanza_) {
            main += "    try {\n" + cu +
                    "    } catch (const std::exception& e) {\n"
                    "        std::cerr << \"Error: \" << e.what() << \"\\n\";\n"
                    "        return 1;\n"
                    "    }\n";
        } else {
            main += cu;
        }
        main += "    return 0;\n}\n";

        std::string ayudas = ayudasUsadas();
        std::string codigo = "// Programa generado por Alglen (C++17)\n";
        if (!prog_.titulo.empty()) codigo += "// Algoritmo: " + paraComentario(prog_.titulo) + "\n";
        codigo += "// Compilar:  g++ -std=c++17 -o programa programa.cpp\n";
        std::string todo = ayudas + protos + defs + main;
        codigo += incluir(todo) + "\n";
        if (!ayudas.empty()) codigo += ayudas + "\n";
        if (!protos.empty()) codigo += protos + "\n" + defs;
        codigo += main;
        return codigo;
    }

private:
    const Programa& prog_;
    Analisis an_;
    Namer fnNamer_;
    std::map<std::string, std::string> fnIds_;
    std::set<std::string> resLocal_;
    std::set<std::string> usos_;
    bool lanza_ = false;

    void uso(const char* n) { usos_.insert(n); }

    // ---------------------------------------------------------------- tipos C++
    std::string tipoC(T t) {
        switch (t) {
            case T::Num: return "double";
            case T::Txt: return "std::string";
            case T::Log: return "bool";
            case T::LNum: case T::LUnk: return "std::vector<double>";
            case T::LTxt: return "std::vector<std::string>";
            case T::LLog: return "std::vector<bool>";
            default: uso("val"); return "Val";
        }
    }
    std::string tipoRet(T t) { return t == T::Unk ? "void" : tipoC(t); }

    std::string incluir(const std::string& t) {
        std::vector<std::string> inc = {"cmath", "iostream", "string", "vector"};
        auto si = [&](const char* tok, const char* h) {
            if (t.find(tok) != std::string::npos) inc.push_back(h);
        };
        si("std::snprintf", "cstdio");
        si("std::strtod", "cstdlib");
        si("std::exit", "cstdlib");
        si("std::isdigit", "cctype");
        si("std::toupper", "cctype");
        si("std::tolower", "cctype");
        si("std::mt19937", "random");
        si("std::swap", "utility");
        si("std::reverse", "algorithm");
        si("std::out_of_range", "stdexcept");
        si("std::runtime_error", "stdexcept");
        si("std::exception", "exception");
        std::sort(inc.begin(), inc.end());
        inc.erase(std::unique(inc.begin(), inc.end()), inc.end());
        std::string r;
        for (auto& h : inc) r += "#include <" + h + ">\n";
        return r;
    }

    std::string ayudasUsadas() {
        const auto& hs = helpersCpp();
        std::set<std::string> uso = usos_;
        bool crece = true;
        while (crece) {
            crece = false;
            for (auto& h : hs)
                if (uso.count(h.nombre))
                    for (auto d : h.deps)
                        if (uso.insert(d).second) crece = true;
        }
        std::string r;
        for (auto& h : hs)
            if (uso.count(h.nombre)) r += std::string(h.texto) + "\n";
        if (!r.empty()) r.pop_back();
        return r;
    }

    // ---------------------------------------------------------------- declaraciones
    void declarar(Ctx& cx, Sal& s, int ind, bool omitirParams) {
        std::vector<T> ordenT;
        std::map<T, std::vector<std::string>> porTipo;
        for (auto& n : cx.amb->orden) {
            if (omitirParams && cx.amb->params.count(n)) continue;
            T t = cx.amb->var.at(n);
            if (!porTipo.count(t)) ordenT.push_back(t);
            porTipo[t].push_back(n);
        }
        if (ordenT.empty()) return;
        s.l(ind, "// Variables");
        for (T t : ordenT) {
            std::string l = tipoC(t) + " ";
            bool primero = true;
            for (auto& n : porTipo[t]) {
                if (!primero) l += ", ";
                primero = false;
                l += cx.namer.id(n);
                if (t == T::Num) l += " = 0";
                if (t == T::Log) l += " = false";
            }
            s.l(ind, l + ";");
        }
    }

    // ---------------------------------------------------------------- conversiones
    R asVal(const R& r) {
        uso("val");
        if (r.t == T::Dyn || r.t == T::Unk) return r;
        R o;
        o.t = T::Dyn;
        o.c = "Val(" + r.c + ")";
        return o;
    }
    R aTxt(const R& r, bool bareOk) {
        R o;
        o.t = T::Txt;
        o.p = 9;
        if (r.cst) {
            o.cst = true;
            o.raw = r.raw;
            if (bareOk) {
                o.c = "\"" + escCpp(r.raw) + "\"";
                o.bare = true;
            } else {
                o.c = "std::string(\"" + escCpp(r.raw) + "\")";
            }
            return o;
        }
        switch (r.t) {
            case T::Txt: return r;
            case T::Num: case T::Log: case T::LNum: case T::LTxt: case T::LLog: case T::LUnk:
                uso("fmt");
                o.c = "al_fmt(" + r.c + ")";
                return o;
            default:
                o.c = par(r, 9) + ".str()";
                uso("val");
                return o;
        }
    }
    R aNum(const R& r) {
        if (r.t == T::Num) return r;
        R o;
        o.t = T::Num;
        o.p = 9;
        switch (r.t) {
            case T::Txt: {
                uso("numero");
                o.c = "al_numero(" + aTxt(r, false).c + ")";
                return o;
            }
            case T::Log:
                o.c = "(" + r.c + " ? 1.0 : 0.0)";
                return o;
            case T::Dyn: case T::Unk:
                uso("val");
                o.c = par(r, 9) + ".num()";
                return o;
            default:
                uso("val");
                o.c = "Val(" + r.c + ").num()";
                return o;
        }
    }
    R aLog(const R& r) {
        if (r.t == T::Log) return r;
        R o;
        o.t = T::Log;
        switch (r.t) {
            case T::Num:
                o.c = par(r, 5) + " != 0";
                o.p = 4;
                break;
            case T::Txt:
                o.c = "!" + par(aTxt(r, false), 9) + ".empty()";
                o.p = 7;
                break;
            case T::LNum: case T::LTxt: case T::LLog: case T::LUnk:
                o.c = "!" + par(r, 9) + ".empty()";
                o.p = 7;
                break;
            default:
                uso("val");
                o.c = par(r, 9) + ".cond()";
                o.p = 9;
        }
        return o;
    }
    // Valor para asignar a algo de tipo 'dest'
    std::string conv(const R& r, T dest) {
        if (dest == T::Dyn || dest == T::Unk) return r.c;
        if (dest == r.t) return r.c;
        switch (dest) {
            case T::Num: return aNum(r).c;
            case T::Txt: return aTxt(r, true).c;
            case T::Log: return aLog(r).c;
            default: return r.c;
        }
    }

    std::string indice(const R& i) {
        if (i.lit && i.v >= 1) return textoNumero(i.v - 1);
        return "static_cast<size_t>(" + aNum(i).c + ") - 1";
    }

    R longitudDe(const R& x) {
        R o;
        o.t = T::Num;
        if (x.t == T::Dyn || x.t == T::Unk) {
            uso("val");
            o.c = par(x, 9) + ".longitud()";
        } else if (x.t == T::Txt || esLista(x.t)) {
            if (esLista(x.t)) {
                o.c = "static_cast<double>(" + par(x, 9) + ".size())";
            } else {
                uso("u8");
                o.c = "al_longitud_txt(" + aTxt(x, false).c + ")";
            }
        } else {
            uso("val");
            o.c = "Val(" + x.c + ").longitud()";
        }
        return o;
    }

    // ---------------------------------------------------------------- expresiones
    R comparar(const std::string& op, const R& a, const R& b) {
        R o;
        o.t = T::Log;
        o.p = 4;
        bool escalaresIguales = a.t == b.t && (a.t == T::Num || a.t == T::Log);
        bool listasIguales = a.t == b.t && esLista(a.t) && a.t != T::LUnk;
        if (escalaresIguales || listasIguales) {
            o.c = par(a, 5) + " " + op + " " + par(b, 5);
        } else if (a.t == T::Txt && b.t == T::Txt) {
            o.c = par(aTxt(a, false), 5) + " " + op + " " + par(aTxt(b, true), 5);
        } else {
            R x = asVal(a);
            o.c = par(x, 5) + " " + op + " " + par(b, 5);
        }
        return o;
    }

    R gen(Ctx& cx, const ExprPtr& ep) {
        const Expr& e = *ep;
        R r;
        switch (e.op) {
            case Op::Num: {
                r.t = T::Num;
                r.cst = true;
                r.raw = textoNumero(e.num);
                if (esEntero(e.num)) {
                    r.lit = true;
                    r.v = e.num;
                    r.c = textoNumero(std::fabs(e.num));
                    if (e.num < 0) { r.c = "-" + r.c; r.p = 7; }
                } else {
                    r.c = numCorto(std::fabs(e.num));
                    if (e.num < 0) { r.c = "-" + r.c; r.p = 7; }
                }
                return r;
            }
            case Op::Txt:
                r.t = T::Txt;
                r.cst = true;
                r.bare = true;
                r.raw = e.txt;
                r.c = "\"" + escCpp(e.txt) + "\"";
                return r;
            case Op::Log:
                r.t = T::Log;
                r.cst = true;
                r.raw = e.log ? "verdadero" : "falso";
                r.c = e.log ? "true" : "false";
                return r;
            case Op::Var:
                r.t = an_.tipo(*cx.amb, ep);
                if (r.t == T::Unk) r.t = T::Dyn;
                r.c = cx.namer.id(e.nombre);
                return r;
            case Op::Un: {
                R a = gen(cx, A(e, 0));
                if (e.nombre == "no") {
                    r.t = T::Log;
                    r.p = 7;
                    r.c = "!" + par(aLog(a), 7);
                    return r;
                }
                if (a.lit) {
                    r = a;
                    r.v = -a.v;
                    r.raw = textoNumero(r.v);
                    r.c = textoNumero(std::fabs(r.v));
                    if (r.v < 0) { r.c = "-" + r.c; r.p = 7; } else { r.p = 9; }
                    return r;
                }
                if (a.t == T::Num || a.t == T::Unk) {
                    r.t = T::Num;
                    r.p = 7;
                    std::string c = par(a, 7);
                    if (!c.empty() && c[0] == '-') c = "(" + c + ")";
                    r.c = "-" + c;
                    return r;
                }
                R v = asVal(a);
                r.t = T::Dyn;
                r.p = 7;
                r.c = "-" + par(v, 7);
                return r;
            }
            case Op::Bin: return binario(cx, e);
            case Op::Elemento: {
                R l = gen(cx, A(e, 0)), i = gen(cx, A(e, 1));
                r.p = 9;
                if (esLista(l.t) && l.t != T::LUnk) {
                    lanza_ = true;
                    r.t = elemDe(l.t);
                    r.c = par(l, 9) + ".at(" + indice(i) + ")";
                } else {
                    lanza_ = true;
                    r.t = T::Dyn;
                    r.c = par(asVal(l), 9) + ".ver(" + aNum(i).c + ")";
                }
                return r;
            }
            case Op::Longitud: return longitudDe(gen(cx, A(e, 0)));
            case Op::Llamada: return llamada(cx, e, ep);
        }
        return r;
    }

    R binario(Ctx& cx, const Expr& e) {
        const std::string& o = e.nombre;
        R a = gen(cx, A(e, 0)), b = gen(cx, A(e, 1));
        R r;
        r.p = 9;
        if (esComparacion(o)) return comparar(o, a, b);
        if (o == "y" || o == "o") {
            r.t = T::Log;
            r.p = precBin(o);
            std::string op = o == "y" ? " && " : " || ";
            r.c = par(aLog(a), r.p) + op + par(aLog(b), r.p);
            return r;
        }
        if (o == "&") {
            r.t = T::Txt;
            r.p = 5;
            R x = aTxt(a, false), y = aTxt(b, true);
            r.c = par(x, 5) + " + " + par(y, 6);
            return r;
        }
        // aritmetica
        bool numerica = numSimple(a.t) && numSimple(b.t);
        if (numerica || (a.t == T::Num && b.t == T::Num)) {
            r.t = T::Num;
            if (a.lit && b.lit) {  // evita aritmetica entera de C++
                if (a.c.find('.') == std::string::npos) a.c += ".0";
                a.lit = false;
            }
            if (o == "%") { r.c = "std::fmod(" + a.c + ", " + b.c + ")"; return r; }
            if (o == "^") { r.c = "std::pow(" + a.c + ", " + b.c + ")"; return r; }
            r.p = precBin(o);
            r.c = par(a, r.p) + " " + o + " " + par(b, r.p + 1);
            return r;
        }
        // dinamico
        r.t = T::Dyn;
        R x = asVal(a);
        if (o == "%") { r.c = "al_mod(" + x.c + ", " + b.c + ")"; return r; }
        if (o == "^") { r.c = "al_pot(" + x.c + ", " + b.c + ")"; return r; }
        r.p = precBin(o);
        r.c = par(x, r.p) + " " + o + " " + par(b, r.p + 1);
        return r;
    }

    R llamada(Ctx& cx, const Expr& e, const ExprPtr& ep) {
        std::vector<R> a;
        for (auto& x : e.args) a.push_back(gen(cx, x));
        R r;
        r.p = 9;
        if (Fn* f = an_.hallar(e.nombre)) {
            r.t = f->ret == T::Unk ? T::Dyn : f->ret;
            r.c = fnIds_[f->clave] + "(" + argumentos(*f, a) + ")";
            return r;
        }
        auto arg = [&](size_t i) -> R { return i < a.size() ? a[i] : gen(cx, cero()); };
        switch (predefinida(e.nombre)) {
            case Pre::Raiz: r.t = T::Num; r.c = "std::sqrt(" + aNum(arg(0)).c + ")"; return r;
            case Pre::Abs: r.t = T::Num; r.c = "std::fabs(" + aNum(arg(0)).c + ")"; return r;
            case Pre::Redondear:
                r.t = T::Num;
                if (a.size() > 1) {
                    uso("redondear");
                    r.c = "al_redondear(" + aNum(arg(0)).c + ", " + aNum(arg(1)).c + ")";
                } else {
                    r.c = "std::round(" + aNum(arg(0)).c + ")";
                }
                return r;
            case Pre::Entero: r.t = T::Num; r.c = "std::trunc(" + aNum(arg(0)).c + ")"; return r;
            case Pre::Longitud: return longitudDe(arg(0));
            case Pre::Mayuscula: uso("mayus"); r.t = T::Txt; r.c = "al_mayus(" + aTxt(arg(0), true).c + ")"; return r;
            case Pre::Minuscula: uso("minus"); r.t = T::Txt; r.c = "al_minus(" + aTxt(arg(0), true).c + ")"; return r;
            case Pre::Aleatorio:
                uso("aleat");
                r.t = T::Num;
                r.c = a.size() > 1 ? "al_aleatorio(" + aNum(arg(0)).c + ", " + aNum(arg(1)).c + ")"
                                   : "al_aleatorio(1, " + aNum(arg(0)).c + ")";
                return r;
            case Pre::Texto: return aTxt(arg(0), false);
            case Pre::Numero:
                uso("numero");
                r.t = T::Num;
                r.c = "al_numero(" + aTxt(arg(0), true).c + ")";
                return r;
            case Pre::Ninguna: break;
        }
        (void)ep;
        uso("indef");
        lanza_ = true;
        r.t = T::Dyn;
        r.c = "al_indefinida(\"" + escCpp(e.nombre) + "\")";
        return r;
    }

    std::string argumentos(Fn& f, const std::vector<R>& a) {
        std::string s;
        const auto& ps = f.nodo->params;
        for (size_t i = 0; i < ps.size(); ++i) {
            if (i) s += ", ";
            if (i < a.size()) {
                T pt = f.amb.var[ps[i]];
                s += conv(a[i], pt);
            } else {
                s += "{}";
            }
        }
        return s;
    }

    // ---------------------------------------------------------------- instrucciones
    void bloque(Ctx& cx, const std::vector<Nodo>& b, Sal& s, int ind) {
        for (const Nodo& n : b) nodo(cx, n, s, ind);
    }

    std::string idv(Ctx& cx, const std::string& n) { return cx.namer.id(n); }

    void nodo(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        if (n.clase == Clase::DefinirFuncion) return;
        s.coment(ind, n, "//");
        switch (n.clase) {
            case Clase::Leer: {
                T t = cx.amb->var.at(n.nombre);
                std::string v = idv(cx, n.nombre);
                if (!n.exprs.empty() && n.exprs[0]) {
                    R q = aTxt(gen(cx, n.exprs[0]), true);
                    s.l(ind, "std::cout << " + par(q, 5) + " << \" \";");
                }
                uso("leer");
                if (t == T::Num) { uso("numero"); s.l(ind, v + " = al_numero(al_leer());"); }
                else if (t == T::Txt) s.l(ind, v + " = al_leer();");
                else if (t == T::Log) s.l(ind, v + " = (al_leer() == \"verdadero\");");
                else { uso("leerval"); s.l(ind, v + " = al_leer_val();"); }
                break;
            }
            case Clase::Escribir: escribir(cx, n, s, ind); break;
            case Clase::Asignar: {
                R r = gen(cx, X(n, 0));
                s.l(ind, idv(cx, n.nombre) + " = " + conv(r, cx.amb->var.at(n.nombre)) + ";");
                break;
            }
            case Clase::AsignarElemento: {
                R i = gen(cx, X(n, 0)), v = gen(cx, X(n, 1));
                T t = cx.amb->var.at(n.nombre);
                lanza_ = true;
                if (esLista(t)) s.l(ind, idv(cx, n.nombre) + ".at(" + indice(i) + ") = " + conv(v, elemDe(t)) + ";");
                else { uso("val"); s.l(ind, idv(cx, n.nombre) + ".en(" + aNum(i).c + ") = " + v.c + ";"); }
                break;
            }
            case Clase::Si: si(cx, n, s, ind); break;
            case Clase::Mientras: {
                s.l(ind, "while (" + aLog(gen(cx, X(n, 0))).c + ") {");
                bloque(cx, n.cuerpo, s, ind + 1);
                s.l(ind, "}");
                break;
            }
            case Clase::RepetirVeces: repetirVeces(cx, n, s, ind); break;
            case Clase::Para: para(cx, n, s, ind); break;
            case Clase::RepetirHasta: {
                s.l(ind, "do {");
                bloque(cx, n.cuerpo, s, ind + 1);
                s.l(ind, "} while (!(" + aLog(gen(cx, X(n, 0))).c + "));");
                break;
            }
            case Clase::Segun: segun(cx, n, s, ind); break;
            case Clase::CrearLista: {
                T t = cx.amb->var.at(n.nombre);
                std::string v = idv(cx, n.nombre);
                if (n.exprs.empty()) {
                    if (esLista(t)) s.l(ind, v + ".clear();");
                    else { uso("val"); s.l(ind, v + " = Val::lista();"); }
                    break;
                }
                std::string items;
                for (size_t i = 0; i < n.exprs.size(); ++i) {
                    if (i) items += ", ";
                    R r = gen(cx, X(n, i));
                    items += esLista(t) ? conv(r, elemDe(t)) : r.c;
                }
                if (esLista(t)) s.l(ind, v + " = {" + items + "};");
                else { uso("val"); s.l(ind, v + " = std::vector<Val>{" + items + "};"); }
                break;
            }
            case Clase::AgregarLista: {
                T t = cx.amb->var.at(n.nombre);
                R r = gen(cx, X(n, 0));
                if (esLista(t)) s.l(ind, idv(cx, n.nombre) + ".push_back(" + conv(r, elemDe(t)) + ");");
                else { uso("val"); s.l(ind, idv(cx, n.nombre) + ".agregar(" + r.c + ");"); }
                break;
            }
            case Clase::QuitarLista: {
                T t = cx.amb->var.at(n.nombre);
                R i = gen(cx, X(n, 0));
                lanza_ = true;
                if (esLista(t)) { uso("quitar"); s.l(ind, "al_quitar(" + idv(cx, n.nombre) + ", " + aNum(i).c + ");"); }
                else { uso("val"); s.l(ind, idv(cx, n.nombre) + ".quitar(" + aNum(i).c + ");"); }
                break;
            }
            case Clase::InvertirLista: {
                T t = cx.amb->var.at(n.nombre);
                if (esLista(t)) s.l(ind, "std::reverse(" + idv(cx, n.nombre) + ".begin(), " + idv(cx, n.nombre) + ".end());");
                else { uso("val"); s.l(ind, idv(cx, n.nombre) + ".invertir();"); }
                break;
            }
            case Clase::Llamar: {
                std::vector<R> a;
                for (auto& x : n.exprs) a.push_back(x ? gen(cx, x) : gen(cx, cero()));
                Fn* f = an_.hallar(n.nombre);
                std::string call;
                if (f) {
                    call = fnIds_[f->clave] + "(" + argumentos(*f, a) + ")";
                } else {
                    uso("indef");
                    lanza_ = true;
                    call = "al_indefinida(\"" + escCpp(n.nombre) + "\")";
                }
                if (!n.destino.empty()) s.l(ind, idv(cx, n.destino) + " = " + call + ";");
                else s.l(ind, call + ";");
                break;
            }
            case Clase::Devolver: {
                if (cx.principal) { s.l(ind, "return 0;"); break; }
                T ret = cx.fn ? cx.fn->ret : T::Unk;
                if (ret == T::Unk) s.l(ind, "return;");
                else if (n.exprs.empty() || !n.exprs[0]) s.l(ind, "return {};");
                else s.l(ind, "return " + conv(gen(cx, n.exprs[0]), ret) + ";");
                break;
            }
            case Clase::Detener:
                if (cx.principal) s.l(ind, "return 0;");
                else s.l(ind, "std::exit(0);");
                break;
            case Clase::DefinirFuncion: break;
        }
    }

    void escribir(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        struct Pieza { bool k; std::string s; };
        std::vector<Pieza> ps;
        bool primero = true;
        for (auto& ex : n.exprs) {
            if (!ex) continue;
            if (!primero) ps.push_back({true, " "});
            primero = false;
            R r = gen(cx, ex);
            if (r.cst) ps.push_back({true, r.raw});
            else if (r.t == T::Txt) ps.push_back({false, par(r, 5)});
            else ps.push_back({false, par(aTxt(r, false), 5)});
        }
        ps.push_back({true, "\n"});
        std::vector<Pieza> m;
        for (auto& p : ps) {
            if (p.k && !m.empty() && m.back().k) m.back().s += p.s;
            else m.push_back(p);
        }
        std::string l = "std::cout";
        for (auto& p : m) l += " << " + (p.k ? "\"" + escCpp(p.s) + "\"" : p.s);
        s.l(ind, l + ";");
    }

    void si(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        s.l(ind, "if (" + aLog(gen(cx, X(n, 0))).c + ") {");
        bloque(cx, n.cuerpo, s, ind + 1);
        const std::vector<Nodo>* sino = &n.sino;
        while (sino->size() == 1 && (*sino)[0].clase == Clase::Si) {
            const Nodo& m = (*sino)[0];
            std::string c = m.textoOriginal.empty() ? "" : "  // " + paraComentario(m.textoOriginal);
            s.l(ind, "} else if (" + aLog(gen(cx, X(m, 0))).c + ") {" + c);
            bloque(cx, m.cuerpo, s, ind + 1);
            sino = &m.sino;
        }
        if (!sino->empty()) {
            s.l(ind, "} else {");
            bloque(cx, *sino, s, ind + 1);
        }
        s.l(ind, "}");
    }

    void repetirVeces(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        std::set<std::string> mod, usadas;
        asignadas(n.cuerpo, mod);
        varsDe(X(n, 0), usadas);
        bool seguro = pura(X(n, 0), an_);
        for (auto& u : usadas) if (mod.count(u)) seguro = false;
        R q = gen(cx, X(n, 0));
        std::string lim = par(aNum(q), 5);
        std::string k = std::to_string(++cx.cont);
        if (!q.cst && !seguro) {
            s.l(ind, "const double al_veces" + k + " = " + aNum(q).c + ";");
            lim = "al_veces" + k;
        }
        // como el interprete: parte entera (con un margen minimo para errores de redondeo)
        if (!(q.lit && q.v == std::floor(q.v))) lim = "std::floor(" + lim + " + 1e-9)";
        std::string c = "al_rep" + k;
        s.l(ind, "for (int " + c + " = 0; " + c + " < " + lim + "; ++" + c + ") {");
        bloque(cx, n.cuerpo, s, ind + 1);
        s.l(ind, "}");
    }

    void para(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        // Como el interprete: desde, hasta y paso se evaluan una sola vez; un contador entero oculto
        // da el valor desde + k*paso (con tolerancia) y el contador visible solo se asigna al entrar
        // en cada vuelta, asi que modificarlo en el cuerpo no cambia el numero de vueltas.
        std::string k = std::to_string(++cx.cont);
        T tc = cx.amb->var.at(n.nombre);
        std::string c = idv(cx, n.nombre);
        if (tc != T::Num) uso("val");
        bool hayPaso = n.exprs.size() > 2 && n.exprs[2];
        std::string d = "al_desde" + k, h = "al_hasta" + k, p = "al_paso" + k, i = "al_k" + k, v = "al_val" + k;
        s.l(ind, "{");
        s.l(ind + 1, "const double " + d + " = " + aNum(gen(cx, X(n, 0))).c + ";");
        s.l(ind + 1, "const double " + h + " = " + aNum(gen(cx, X(n, 1))).c + ";");
        s.l(ind + 1, "const double " + p + " = " + (hayPaso ? aNum(gen(cx, n.exprs[2])).c : std::string("1")) + ";");
        lanza_ = true;
        s.l(ind + 1, "if (" + p + " == 0) throw std::runtime_error(\"el paso del bucle 'Para' no puede ser cero\");");
        s.l(ind + 1, "for (long long " + i + " = 0;; ++" + i + ") {");
        s.l(ind + 2, "const double " + v + " = " + d + " + static_cast<double>(" + i + ") * " + p + ";");
        s.l(ind + 2, "const double al_eps" + k + " = 1e-9 * std::fabs(" + p + ");");
        s.l(ind + 2, "if (!(" + p + " > 0 ? " + v + " <= " + h + " + al_eps" + k + " : " + v + " >= " + h + " - al_eps" + k + ")) break;");
        s.l(ind + 2, c + " = " + v + ";");
        bloque(cx, n.cuerpo, s, ind + 2);
        s.l(ind + 1, "}");
        s.l(ind + 1, "(void)" + c + ";");  // evita el aviso si el contador no se lee
        s.l(ind, "}");
    }

    void segun(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        R v = gen(cx, X(n, 0));
        std::string tmp = "al_valor" + std::to_string(++cx.cont);
        R t;
        t.c = tmp;
        t.t = v.t == T::Unk ? T::Dyn : v.t;
        std::string tipo = tipoC(t.t);
        s.l(ind, "const " + tipo + " " + tmp + " = " + conv(v, t.t) + ";");
        bool primero = true;
        for (auto& c : n.casos) {
            R cv = gen(cx, c.valor ? c.valor : cero());
            std::string cond = comparar("==", t, cv).c;
            s.l(ind, std::string(primero ? "if (" : "} else if (") + cond + ") {");
            primero = false;
            bloque(cx, c.cuerpo, s, ind + 1);
        }
        if (primero) {
            if (!n.sino.empty()) {
                s.l(ind, "{");
                bloque(cx, n.sino, s, ind + 1);
                s.l(ind, "}");
            }
            return;
        }
        if (!n.sino.empty()) {
            s.l(ind, "} else {");
            bloque(cx, n.sino, s, ind + 1);
        }
        s.l(ind, "}");
    }
};

// ===================================================================== generador Python

struct HelperPy {
    const char* nombre;
    std::vector<const char*> deps;
    std::vector<const char*> imports;
    const char* texto;
};

const std::vector<HelperPy>& helpersPy() {
    static const std::vector<HelperPy> h = {
        {"t", {}, {"math"}, R"PY(def _t(x):
    """Convierte un valor a texto como lo hace Alglen."""
    if isinstance(x, bool):
        return "verdadero" if x else "falso"
    if isinstance(x, (int, float)):
        x = float(x)
        if math.isfinite(x) and x == math.floor(x) and abs(x) < 1e15:
            return "%.0f" % x
        return "%.10g" % x
    if isinstance(x, list):
        return "[" + ", ".join(_t(e) for e in x) + "]"
    if x is None:
        return ""
    return str(x)
)PY"},
        {"anum", {}, {"math"}, R"PY(def _a_num(s):
    """Devuelve el numero que representa el texto, o None si no es un numero."""
    if not isinstance(s, str):
        return None
    s = s.replace(",", ".").strip()
    if not s or any(c not in "0123456789+-.eE" for c in s):
        return None
    try:
        v = float(s)
    except ValueError:
        return None
    if not math.isfinite(v):
        return None
    return int(v) if v == math.floor(v) and abs(v) < 1e15 else v
)PY"},
        {"leer", {"anum"}, {}, R"PY(def _leer(pregunta=""):
    """Pide una linea; devuelve un numero si lo parece, texto si no."""
    try:
        s = input(pregunta + " " if pregunta else "")
    except EOFError:
        return ""
    n = _a_num(s)
    return s if n is None else n
)PY"},
        {"num", {"anum"}, {}, R"PY(def _num(x):
    """numero(x): convierte a numero (0 si no se puede)."""
    if isinstance(x, (int, float)) and not isinstance(x, bool):
        return x
    n = _a_num(x)
    return 0 if n is None else n
)PY"},
        {"rango", {}, {}, R"PY(def _rango(desde, hasta, paso=1):
    """Valores de desde a hasta (incluido), de paso en paso; el paso puede ser negativo."""
    if paso == 0:
        raise ValueError("el paso no puede ser 0")
    eps = 1e-9 * abs(paso)
    k = 0
    while True:
        v = desde + k * paso
        if not ((v <= hasta + eps) if paso > 0 else (v >= hasta - eps)):
            return
        yield v
        k += 1
)PY"},
        {"veces", {}, {"math"}, R"PY(def _veces(n):
    """Numero de vueltas de 'Repetir n veces': parte entera (0 si es negativo)."""
    return max(0, int(math.floor(n + 1e-9)))
)PY"},
        {"indef", {}, {}, R"PY(def _indefinida(nombre):
    raise NameError("la funcion '" + nombre + "' no esta definida")
)PY"},
        {"ix", {}, {}, R"PY(def _ix(i):
    """Indice base 1 de Alglen -> base 0 de Python."""
    k = int(i)
    if k < 1:
        raise IndexError("indice fuera de rango")
    return k - 1
)PY"},
        {"redondear", {}, {"math"}, R"PY(def _redondear(x, decimales=0):
    """Redondea (la mitad se aleja de cero, como en C++)."""
    m = 10 ** decimales
    y = abs(x) * m
    r = math.floor(y + 0.5) / m
    return -r if x < 0 else r
)PY"},
    };
    return h;
}

class GenPy {
public:
    explicit GenPy(const Programa& p) : prog_(p), an_(p) {}

    std::string generar() {
        fnNamer_.res = &reservadasPy();
        for (auto& clave : an_.ordenFns) fnIds_[clave] = fnNamer_.id(clave);
        for (auto& kv : fnIds_) resLocal_.insert(kv.second);
        resLocal_.insert(reservadasPy().begin(), reservadasPy().end());

        Sal defs;
        for (auto& clave : an_.ordenFns) {
            Fn& f = an_.fns[clave];
            Ctx cx;
            cx.amb = &f.amb;
            cx.fn = &f;
            cx.namer.res = &resLocal_;
            std::string firma = "def " + fnIds_[clave] + "(";
            for (size_t i = 0; i < f.nodo->params.size(); ++i) {
                if (i) firma += ", ";
                firma += cx.namer.id(f.nodo->params[i]);
            }
            firma += "):";
            if (!f.nodo->textoOriginal.empty()) defs.l(0, "# " + paraComentario(f.nodo->textoOriginal));
            defs.l(0, firma);
            cuerpo(cx, f.nodo->cuerpo, defs, 1);
            defs.l(0, "");
            defs.l(0, "");
        }
        Ctx mc;
        mc.amb = &an_.global;
        mc.namer.res = &resLocal_;
        mc.principal = true;
        Sal mainS;
        mainS.l(0, "def principal():");
        cuerpo(mc, prog_.instrucciones, mainS, 1);
        mainS.l(0, "");
        mainS.l(0, "");
        mainS.l(0, "if __name__ == \"__main__\":");
        mainS.l(1, "principal()");

        // ayudas e imports
        const auto& hs = helpersPy();
        std::set<std::string> uso = usos_;
        bool crece = true;
        while (crece) {
            crece = false;
            for (auto& h : hs)
                if (uso.count(h.nombre))
                    for (auto d : h.deps)
                        if (uso.insert(d).second) crece = true;
        }
        std::set<std::string> imports = imports_;
        std::string ayudas;
        for (auto& h : hs)
            if (uso.count(h.nombre)) {
                for (auto i : h.imports) imports.insert(i);
                ayudas += std::string(h.texto) + "\n\n";
            }
        std::string r = "# Programa generado por Alglen (Python 3)\n";
        if (!prog_.titulo.empty()) r += "# Algoritmo: " + paraComentario(prog_.titulo) + "\n";
        r += "\n";
        for (auto& i : imports) r += "import " + i + "\n";
        if (!imports.empty()) r += "\n\n";
        if (!ayudas.empty()) r += ayudas + "\n";
        r += defs.s + mainS.s;
        return r;
    }

private:
    struct Ctx {
        Ambito* amb = nullptr;
        Fn* fn = nullptr;
        Namer namer;
        int cont = 0;
        bool principal = false;
    };

    const Programa& prog_;
    Analisis an_;
    Namer fnNamer_;
    std::map<std::string, std::string> fnIds_;
    std::set<std::string> resLocal_;
    std::set<std::string> usos_, imports_;

    void uso(const char* n) { usos_.insert(n); }
    void imp(const char* n) { imports_.insert(n); }

    // Texto de un numero literal en Python
    static std::string litNum(double v) {
        return esEntero(v) ? textoNumero(std::fabs(v)) : numCorto(std::fabs(v));
    }

    R ts(const R& r, const ExprPtr& e) {
        // fuerza a texto (cadena) para concatenar o mostrar
        R o;
        o.t = T::Txt;
        if (r.cst && e->op == Op::Txt) return r;
        if (r.t == T::Txt && e->op == Op::Bin && e->nombre == "&") return r;
        if (r.t == T::Txt && e->op == Op::Llamada && predefinida(e->nombre) == Pre::Texto) return r;
        uso("t");
        o.c = "_t(" + r.c + ")";
        return o;
    }

    R gen(Ctx& cx, const ExprPtr& ep) {
        const Expr& e = *ep;
        R r;
        switch (e.op) {
            case Op::Num:
                r.t = T::Num;
                r.cst = true;
                r.c = litNum(e.num);
                if (esEntero(e.num)) { r.lit = true; r.v = e.num; }
                r.raw = textoNumero(e.num);
                if (e.num < 0) { r.c = "-" + r.c; r.p = 7; }
                return r;
            case Op::Txt:
                r.t = T::Txt;
                r.cst = true;
                r.raw = e.txt;
                r.c = "\"" + escPy(e.txt) + "\"";
                return r;
            case Op::Log:
                r.t = T::Log;
                r.cst = true;
                r.raw = e.log ? "verdadero" : "falso";
                r.c = e.log ? "True" : "False";
                return r;
            case Op::Var:
                r.t = an_.tipo(*cx.amb, ep);
                if (r.t == T::Unk) r.t = T::Dyn;
                r.c = cx.namer.id(e.nombre);
                return r;
            case Op::Un: {
                R a = gen(cx, A(e, 0));
                if (e.nombre == "no") {
                    r.t = T::Log;
                    r.p = 3;
                    r.c = "not " + par(a, 3);
                    return r;
                }
                r.t = T::Num;
                r.p = 7;
                std::string c = par(a, 7);
                if (!c.empty() && c[0] == '-') c = "(" + c + ")";
                r.c = "-" + c;
                return r;
            }
            case Op::Bin: {
                const std::string& o = e.nombre;
                R a = gen(cx, A(e, 0)), b = gen(cx, A(e, 1));
                if (esComparacion(o)) {
                    r.t = T::Log;
                    r.p = 4;
                    r.c = par(a, 5) + " " + o + " " + par(b, 5);
                    return r;
                }
                if (o == "y" || o == "o") {
                    r.t = T::Log;
                    r.p = precBin(o);
                    r.c = par(a, r.p) + (o == "y" ? " and " : " or ") + par(b, r.p);
                    return r;
                }
                if (o == "&") {
                    r.t = T::Txt;
                    r.p = 5;
                    r.c = par(ts(a, A(e, 0)), 5) + " + " + par(ts(b, A(e, 1)), 6);
                    return r;
                }
                r.t = (numSimple(a.t) && numSimple(b.t)) ? T::Num : T::Dyn;
                if (o == "%") { imp("math"); r.c = "math.fmod(" + a.c + ", " + b.c + ")"; return r; }
                if (o == "^") { r.p = 8; r.c = par(a, 9) + " ** " + par(b, 7); return r; }
                r.p = precBin(o);
                r.c = par(a, r.p) + " " + o + " " + par(b, r.p + 1);
                return r;
            }
            case Op::Elemento: {
                R l = gen(cx, A(e, 0)), i = gen(cx, A(e, 1));
                r.t = elemDe(l.t);
                if (r.t == T::Unk) r.t = T::Dyn;
                r.c = par(l, 9) + "[" + indice(i) + "]";
                return r;
            }
            case Op::Longitud:
                r.t = T::Num;
                r.c = "len(" + gen(cx, A(e, 0)).c + ")";
                return r;
            case Op::Llamada: return llamada(cx, e);
        }
        return r;
    }

    std::string indice(const R& i) {
        if (i.lit && i.v >= 1) return textoNumero(i.v - 1);
        uso("ix");
        return "_ix(" + i.c + ")";
    }

    // Copia las listas al asignarlas o pasarlas (en Alglen las listas se copian por valor)
    std::string copia(const ExprPtr& e, const R& r) {
        if ((e->op == Op::Var || e->op == Op::Elemento) && (esLista(r.t) || r.t == T::Dyn)) {
            imp("copy");
            return "copy.deepcopy(" + r.c + ")";
        }
        return r.c;
    }

    R llamada(Ctx& cx, const Expr& e) {
        std::vector<R> a;
        for (auto& x : e.args) a.push_back(gen(cx, x));
        R r;
        if (Fn* f = an_.hallar(e.nombre)) {
            r.t = f->ret == T::Unk ? T::Dyn : f->ret;
            std::string s;
            const auto& ps = f->nodo->params;
            for (size_t i = 0; i < ps.size(); ++i) {
                if (i) s += ", ";
                s += i < a.size() ? copia(e.args[i], a[i]) : "None";
            }
            r.c = fnIds_[f->clave] + "(" + s + ")";
            return r;
        }
        auto arg = [&](size_t i) -> R { return i < a.size() ? a[i] : gen(cx, cero()); };
        auto argE = [&](size_t i) -> const ExprPtr& { return A(e, i); };
        switch (predefinida(e.nombre)) {
            case Pre::Raiz: imp("math"); r.t = T::Num; r.c = "math.sqrt(" + arg(0).c + ")"; return r;
            case Pre::Abs: r.t = T::Num; r.c = "abs(" + arg(0).c + ")"; return r;
            case Pre::Redondear:
                uso("redondear");
                r.t = T::Num;
                r.c = "_redondear(" + arg(0).c + (a.size() > 1 ? ", " + arg(1).c : "") + ")";
                return r;
            case Pre::Entero: r.t = T::Num; r.c = "int(" + arg(0).c + ")"; return r;
            case Pre::Longitud: r.t = T::Num; r.c = "len(" + arg(0).c + ")"; return r;
            case Pre::Mayuscula: case Pre::Minuscula: {
                r.t = T::Txt;
                R x = arg(0);
                std::string b = x.t == T::Txt ? par(x, 9) : par(ts(x, argE(0)), 9);
                r.c = b + (predefinida(e.nombre) == Pre::Mayuscula ? ".upper()" : ".lower()");
                return r;
            }
            case Pre::Aleatorio:
                imp("random");
                r.t = T::Num;
                r.c = a.size() > 1 ? "random.randint(int(" + arg(0).c + "), int(" + arg(1).c + "))"
                                   : "random.randint(1, int(" + arg(0).c + "))";
                return r;
            case Pre::Texto: uso("t"); r.t = T::Txt; r.c = "_t(" + arg(0).c + ")"; return r;
            case Pre::Numero: uso("num"); r.t = T::Num; r.c = "_num(" + arg(0).c + ")"; return r;
            case Pre::Ninguna: break;
        }
        uso("indef");
        r.t = T::Dyn;
        r.c = "_indefinida(\"" + escPy(e.nombre) + "\")";
        return r;
    }

    void cuerpo(Ctx& cx, const std::vector<Nodo>& b, Sal& s, int ind) {
        bool algo = false;
        for (const Nodo& n : b) {
            if (n.clase == Clase::DefinirFuncion) continue;
            nodo(cx, n, s, ind);
            algo = true;
        }
        if (!algo) s.l(ind, "pass");
    }

    void nodo(Ctx& cx, const Nodo& n, Sal& s, int ind) {
        s.coment(ind, n, "#");
        switch (n.clase) {
            case Clase::Leer: {
                uso("leer");
                std::string q;
                if (!n.exprs.empty() && n.exprs[0]) q = ts(gen(cx, n.exprs[0]), n.exprs[0]).c;
                s.l(ind, cx.namer.id(n.nombre) + " = _leer(" + q + ")");
                break;
            }
            case Clase::Escribir: {
                std::string l = "print(";
                bool primero = true;
                for (auto& ex : n.exprs) {
                    if (!ex) continue;
                    if (!primero) l += ", ";
                    primero = false;
                    R r = gen(cx, ex);
                    if (ex->op == Op::Txt || (r.lit && r.v >= 0)) l += r.c;
                    else if (r.t == T::Txt && ex->op == Op::Bin) l += r.c;
                    else l += ts(r, ex).c;
                }
                s.l(ind, l + ")");
                break;
            }
            case Clase::Asignar: {
                R r = gen(cx, X(n, 0));
                s.l(ind, cx.namer.id(n.nombre) + " = " + copia(X(n, 0), r));
                break;
            }
            case Clase::AsignarElemento: {
                R i = gen(cx, X(n, 0)), v = gen(cx, X(n, 1));
                s.l(ind, cx.namer.id(n.nombre) + "[" + indice(i) + "] = " + copia(X(n, 1), v));
                break;
            }
            case Clase::Si: {
                s.l(ind, "if " + gen(cx, X(n, 0)).c + ":");
                cuerpo(cx, n.cuerpo, s, ind + 1);
                const std::vector<Nodo>* sino = &n.sino;
                while (sino->size() == 1 && (*sino)[0].clase == Clase::Si) {
                    const Nodo& m = (*sino)[0];
                    std::string c = m.textoOriginal.empty() ? "" : "  # " + paraComentario(m.textoOriginal);
                    s.l(ind, "elif " + gen(cx, X(m, 0)).c + ":" + c);
                    cuerpo(cx, m.cuerpo, s, ind + 1);
                    sino = &m.sino;
                }
                if (!sino->empty()) {
                    s.l(ind, "else:");
                    cuerpo(cx, *sino, s, ind + 1);
                }
                break;
            }
            case Clase::Mientras:
                s.l(ind, "while " + gen(cx, X(n, 0)).c + ":");
                cuerpo(cx, n.cuerpo, s, ind + 1);
                break;
            case Clase::RepetirVeces: {
                R q = gen(cx, X(n, 0));
                std::string c = q.lit && q.v >= 0 && q.v == std::floor(q.v) ? q.c : "_veces(" + q.c + ")";
                if (c[0] == '_') uso("veces");
                s.l(ind, "for _ in range(" + c + "):");
                cuerpo(cx, n.cuerpo, s, ind + 1);
                break;
            }
            case Clase::Para: {
                R d = gen(cx, X(n, 0)), h = gen(cx, X(n, 1));
                bool hayPaso = n.exprs.size() > 2 && n.exprs[2];
                R p;
                if (hayPaso) p = gen(cx, n.exprs[2]);
                std::string v = cx.namer.id(n.nombre), it;
                auto ent = [](const R& x) { return x.lit && x.v == std::floor(x.v); };
                if (ent(d) && ent(h) && (!hayPaso || (ent(p) && p.v != 0))) {
                    double st = hayPaso ? p.v : 1;
                    std::string fin = textoNumero(st > 0 ? h.v + 1 : h.v - 1);
                    it = "range(" + d.c + ", " + fin + (st == 1 ? "" : ", " + textoNumero(st)) + ")";
                } else {
                    uso("rango");
                    it = "_rango(" + d.c + ", " + h.c + (hayPaso ? ", " + p.c : "") + ")";
                }
                s.l(ind, "for " + v + " in " + it + ":");
                cuerpo(cx, n.cuerpo, s, ind + 1);
                break;
            }
            case Clase::RepetirHasta:
                s.l(ind, "while True:");
                cuerpoSinPass(cx, n.cuerpo, s, ind + 1);
                s.l(ind + 1, "if " + gen(cx, X(n, 0)).c + ":");
                s.l(ind + 2, "break");
                break;
            case Clase::Segun: {
                R v = gen(cx, X(n, 0));
                std::string tmp = "_s" + std::to_string(++cx.cont);
                s.l(ind, tmp + " = " + v.c);
                bool primero = true;
                for (auto& c : n.casos) {
                    R cv = gen(cx, c.valor ? c.valor : cero());
                    s.l(ind, std::string(primero ? "if " : "elif ") + tmp + " == " + par(cv, 5) + ":");
                    primero = false;
                    cuerpo(cx, c.cuerpo, s, ind + 1);
                }
                if (!n.sino.empty()) {
                    if (primero) {
                        cuerpo(cx, n.sino, s, ind);
                    } else {
                        s.l(ind, "else:");
                        cuerpo(cx, n.sino, s, ind + 1);
                    }
                }
                break;
            }
            case Clase::CrearLista: {
                std::string items;
                for (size_t i = 0; i < n.exprs.size(); ++i) {
                    if (i) items += ", ";
                    items += copia(X(n, i), gen(cx, X(n, i)));
                }
                s.l(ind, cx.namer.id(n.nombre) + " = [" + items + "]");
                break;
            }
            case Clase::AgregarLista: {
                R r = gen(cx, X(n, 0));
                s.l(ind, cx.namer.id(n.nombre) + ".append(" + copia(X(n, 0), r) + ")");
                break;
            }
            case Clase::QuitarLista: {
                R i = gen(cx, X(n, 0));
                s.l(ind, "del " + cx.namer.id(n.nombre) + "[" + indice(i) + "]");
                break;
            }
            case Clase::InvertirLista:
                s.l(ind, cx.namer.id(n.nombre) + ".reverse()");
                break;
            case Clase::Llamar: {
                Expr e;
                e.op = Op::Llamada;
                e.nombre = n.nombre;
                for (auto& x : n.exprs) e.args.push_back(x ? x : cero());
                std::string call;
                if (an_.hallar(n.nombre)) {
                    call = llamada(cx, e).c;
                } else {
                    uso("indef");
                    call = "_indefinida(\"" + escPy(n.nombre) + "\")";
                }
                s.l(ind, (n.destino.empty() ? "" : cx.namer.id(n.destino) + " = ") + call);
                break;
            }
            case Clase::Devolver: {
                if (cx.principal || n.exprs.empty() || !n.exprs[0]) { s.l(ind, "return"); break; }
                R r = gen(cx, n.exprs[0]);
                s.l(ind, "return " + r.c);
                break;
            }
            case Clase::Detener:
                if (cx.principal) {
                    s.l(ind, "return");
                } else {
                    imp("sys");
                    s.l(ind, "sys.exit(0)");
                }
                break;
            case Clase::DefinirFuncion: break;
        }
    }

    void cuerpoSinPass(Ctx& cx, const std::vector<Nodo>& b, Sal& s, int ind) {
        for (const Nodo& n : b)
            if (n.clase != Clase::DefinirFuncion) nodo(cx, n, s, ind);
    }
};

}  // namespace

std::string exportarCpp(const Programa& p) {
    GenCpp g(p);
    return g.generar();
}

std::string exportarPython(const Programa& p) {
    GenPy g(p);
    return g.generar();
}

}  // namespace alglen
