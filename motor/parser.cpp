// Alglen - analizador de frases en espanol natural (Task 2)
#include "parser.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "catalogo.h"
#include "lexer.h"

namespace alglen {

namespace {

using analisis::LineaFuente;
using analisis::Token;
using Tipo = Token::Tipo;
using Clase = Nodo::Clase;
using Op = Expr::Op;

struct ErrorParse {
    std::string msg;  // vacio = "No entiendo la frase"
};

// ---------------------------------------------------------------- constructores de Expr
ExprPtr nuevaExpr(Op op) {
    auto e = std::make_shared<Expr>();
    e->op = op;
    return e;
}
ExprPtr eNum(double v) { auto e = nuevaExpr(Op::Num); e->num = v; return e; }
ExprPtr eTxt(const std::string& s) { auto e = nuevaExpr(Op::Txt); e->txt = s; return e; }
ExprPtr eLog(bool b) { auto e = nuevaExpr(Op::Log); e->log = b; return e; }
ExprPtr eVar(const std::string& n) { auto e = nuevaExpr(Op::Var); e->nombre = n; return e; }
ExprPtr eBin(const std::string& op, ExprPtr a, ExprPtr b) {
    auto e = nuevaExpr(Op::Bin);
    e->nombre = op;
    e->args = {std::move(a), std::move(b)};
    return e;
}
ExprPtr eUn(const std::string& op, ExprPtr a) {
    if (op == "-" && a->op == Op::Num) return eNum(-a->num);
    auto e = nuevaExpr(Op::Un);
    e->nombre = op;
    e->args = {std::move(a)};
    return e;
}
ExprPtr eLlamada(const std::string& n, std::vector<ExprPtr> args) {
    auto e = nuevaExpr(Op::Llamada);
    e->nombre = n;
    e->args = std::move(args);
    return e;
}
ExprPtr eElemento(ExprPtr lista, ExprPtr indice) {
    auto e = nuevaExpr(Op::Elemento);
    e->args = {std::move(lista), std::move(indice)};
    return e;
}
ExprPtr eLongitud(ExprPtr x) {
    auto e = nuevaExpr(Op::Longitud);
    e->args = {std::move(x)};
    return e;
}

bool empiezaPor(const std::string& s, const char* pref) {
    return s.compare(0, std::char_traits<char>::length(pref), pref) == 0;
}

bool enConjunto(const std::string& k, std::initializer_list<const char*> l) {
    for (const char* x : l)
        if (k == x) return true;
    return false;
}

// Palabras que cierran un operando (para decidir si "lista"/"valor" son relleno o variable).
bool finOperando(const std::string& k) {
    return enConjunto(k, {"es", "esta", "y", "o", "mas", "menos", "por", "entre", "de", "a", "al",
                          "que", "igual", "mayor", "menor", "distinto", "diferente", "no", "unido",
                          "concatenado", "elevado", "veces", "hasta", "entonces", "como", "en",
                          "con", "desde", "hacer", "vale", "son", "sea", "mod", "modulo", "dividido",
                          "multiplicado", "junto", "seguido", "el", "la"});
}

// Verbos que inician una frase (para no tragarse una frase completa como argumento).
bool esVerboFrase(const std::string& k) {
    return enConjunto(k, {"leer", "pedir", "preguntar", "solicitar", "ingresar", "capturar", "mostrar",
                          "escribir", "imprimir", "decir", "visualizar", "poner", "guardar", "asignar",
                          "calcular", "sumar", "restar", "multiplicar", "dividir", "incrementar",
                          "aumentar", "disminuir", "decrementar", "reducir", "establecer", "inicializar",
                          "acumular", "elevar", "duplicar", "triplicar", "cambiar", "reemplazar",
                          "modificar", "actualizar", "si", "sino", "segun", "repetir", "hacer",
                          "mientras", "para", "hasta", "terminar", "detener", "parar", "finalizar",
                          "crear", "declarar", "agregar", "anadir", "insertar", "quitar", "eliminar",
                          "borrar", "remover", "invertir", "revertir", "definir", "devolver", "retornar", "regresar", "llamar",
                          "invocar", "ejecutar", "salir"});
}

const std::set<std::string>& funcionesPredefinidas() {
    static const std::set<std::string> f = {"raiz", "abs", "redondear", "entero", "aleatorio",
                                            "texto", "numero", "mayuscula", "minuscula"};
    return f;
}

// Nombre de funcion predefinida a partir de la palabra escrita ("" si no es predefinida).
std::string funcionPredefinida(const std::string& k) {
    if (enConjunto(k, {"raiz", "raiz_cuadrada", "sqrt"})) return "raiz";
    if (enConjunto(k, {"abs", "absoluto"})) return "abs";
    if (enConjunto(k, {"redondear", "redondeo", "round"})) return "redondear";
    if (enConjunto(k, {"entero", "parte_entera", "trunc", "int"})) return "entero";
    if (enConjunto(k, {"aleatorio", "random", "azar"})) return "aleatorio";
    if (enConjunto(k, {"texto", "cadena"})) return "texto";
    if (enConjunto(k, {"numero", "number"})) return "numero";
    if (enConjunto(k, {"mayuscula", "mayusculas", "upper"})) return "mayuscula";
    if (enConjunto(k, {"minuscula", "minusculas", "lower"})) return "minuscula";
    return "";
}

struct EstadoSi {
    int idx = -1;   // posicion del ultimo Si en el bloque actual
    int prof = 0;   // cuantos "Si no, si" se han encadenado
};

// ------------------------------------------------------------------ el analizador
class Analizador {
public:
    Analizador(std::vector<LineaFuente> lineas, std::vector<Diagnostico>& diag)
        : L_(std::move(lineas)), diag_(diag) {}

    Programa ejecutar() {
        try {
            prog_.instrucciones = parseBloque(-1);
            // Llamadas a funciones que no existen (aviso; el interprete dara el error real)
            std::set<std::string> avisadas;
            for (const auto& c : llamadas_) {
                if (funcionesPredefinidas().count(c.first)) continue;
                if (prog_.funciones.count(c.first)) continue;
                if (!avisadas.insert(c.first + "#" + std::to_string(c.second)).second) continue;
                Diagnostico d;
                d.linea = c.second;
                d.mensaje = "La función «" + c.first + "» no está definida en este programa.";
                d.esError = false;
                diag_.push_back(d);
            }
        } catch (const std::exception&) {
            Diagnostico d;
            d.linea = 0;
            d.mensaje = "El programa es demasiado grande o complejo para analizarlo.";
            diag_.push_back(d);
        } catch (...) {
            Diagnostico d;
            d.linea = 0;
            d.mensaje = "Ocurrió un problema inesperado al analizar el programa.";
            diag_.push_back(d);
        }
        return std::move(prog_);
    }

private:
    std::vector<LineaFuente> L_;
    size_t idx_ = 0;
    std::vector<Diagnostico>& diag_;
    Programa prog_;
    std::vector<std::pair<std::string, int>> llamadas_;

    // cursor sobre los tokens de la frase actual
    const std::vector<Token>* T_ = nullptr;
    size_t p_ = 0;
    const LineaFuente* ln_ = nullptr;
    bool stopY_ = false, stopO_ = false;
    ExprPtr sujeto_;
    int profExpr_ = 0;
    int nOps_ = 0;     // operadores encadenados en la linea actual (limita los arboles planos enormes)
    int nErrSug_ = 0;  // errores a los que ya se les busco sugerencia
    int profBloque_ = 0;
    int profFrase_ = 0;

    struct Cursor {
        Analizador& a;
        const std::vector<Token>* T;
        size_t p;
        const LineaFuente* ln;
        bool sy, so;
        explicit Cursor(Analizador& an) : a(an), T(an.T_), p(an.p_), ln(an.ln_), sy(an.stopY_), so(an.stopO_) {}
        ~Cursor() {
            a.T_ = T;
            a.p_ = p;
            a.ln_ = ln;
            a.stopY_ = sy;
            a.stopO_ = so;
        }
    };

    struct ProfGuard {
        int& r;
        explicit ProfGuard(int& x) : r(x) { ++r; }
        ~ProfGuard() { --r; }
    };

    // ---------------------------------------------------------------- utilidades de cursor
    [[noreturn]] void falla(const std::string& msg = "") const { throw ErrorParse{msg}; }

    // Cada operador binario encadenado cuenta: una expresion plana muy larga crearia un arbol de
    // profundidad enorme (desborde de pila al recorrerlo o destruirlo).
    void cuentaOp() {
        if (++nOps_ > 300)
            falla("La expresión es demasiado larga. Divídela en varios pasos con variables intermedias.");
    }

    const Token* tk(size_t k = 0) const {
        return (T_ && p_ + k < T_->size()) ? &(*T_)[p_ + k] : nullptr;
    }
    bool fin() const { return !T_ || p_ >= T_->size(); }
    size_t restantes() const { return T_ ? T_->size() - p_ : 0; }
    bool pal(const char* c, size_t k = 0) const {
        const Token* t = tk(k);
        return t && t->tipo == Tipo::Palabra && t->clave == c;
    }
    bool esPal(size_t k = 0) const {
        const Token* t = tk(k);
        return t && t->tipo == Tipo::Palabra;
    }
    bool sim(const char* s, size_t k = 0) const {
        const Token* t = tk(k);
        return t && t->tipo == Tipo::Simbolo && t->texto == s;
    }
    bool tomaPal(const char* c) {
        if (pal(c)) { ++p_; return true; }
        return false;
    }
    bool tomaSim(const char* s) {
        if (sim(s)) { ++p_; return true; }
        return false;
    }
    bool tomaFrase(std::initializer_list<const char*> l) {
        size_t k = 0;
        for (const char* c : l) {
            if (!pal(c, k)) return false;
            ++k;
        }
        p_ += k;
        return true;
    }
    bool hayFrase(std::initializer_list<const char*> l) const {
        size_t k = 0;
        for (const char* c : l) {
            if (!pal(c, k)) return false;
            ++k;
        }
        return true;
    }
    void exigePal(const char* c, const std::string& msg) {
        if (!tomaPal(c)) falla(msg);
    }
    void exigeSim(const char* s, const std::string& msg) {
        if (!tomaSim(s)) falla(msg);
    }
    void finalizar() {
        if (!fin()) {
            const Token* t = tk();
            if (t->tipo == Tipo::Error) falla(t->texto + ".");
            falla("No entiendo esta parte de la frase: «" + restoTexto() + "»");
        }
    }
    std::string restoTexto() const {
        if (fin()) return "";
        const Token& a = (*T_)[p_];
        const Token& b = T_->back();
        return ln_->texto.substr(static_cast<size_t>(a.ini), static_cast<size_t>(b.fin - a.ini));
    }
    std::string textoEntre(size_t desde, size_t hasta) const {  // tokens [desde, hasta)
        if (desde >= hasta || hasta > T_->size()) return "";
        const Token& a = (*T_)[desde];
        const Token& b = (*T_)[hasta - 1];
        return ln_->texto.substr(static_cast<size_t>(a.ini), static_cast<size_t>(b.fin - a.ini));
    }

    Nodo nodo(Clase c, size_t desde = 0) const {
        Nodo n;
        n.clase = c;
        n.linea = ln_->numero;
        if (T_ && !T_->empty() && desde < T_->size()) n.textoOriginal = textoEntre(desde, T_->size());
        return n;
    }

    std::string nombreVar(const Token& t) const { return analisis::aMinusculas(t.texto); }

    // Lee un nombre de variable (saltando articulos como "la"/"el"/"variable").
    std::string leerVariable(const char* queFalta = "Falta el nombre de la variable.") {
        while (esPal() && enConjunto(tk()->clave, {"el", "la", "los", "las", "variable"}) && esPal(1) &&
               !finOperando(tk(1)->clave))
            ++p_;
        if (!esPal()) falla(queFalta);
        std::string n = nombreVar(*tk());
        ++p_;
        return n;
    }

    // ----------------------------------------------------------------------- expresiones
    ExprPtr parseExpr() { return parseO(); }

    ExprPtr parseO() {
        ExprPtr l = parseY();
        while (!stopO_ && pal("o")) {
            ExprPtr suj = sujeto_;
            ++p_;
            cuentaOp();
            ExprPtr r;
            if (suj && empiezaComparacion()) r = intentaComparacion(suj);
            if (!r) r = parseY();
            l = eBin("o", l, r);
            sujeto_ = suj;
        }
        return l;
    }

    ExprPtr parseY() {
        ExprPtr l = parseNo();
        while (!stopY_ && pal("y")) {
            ExprPtr suj = sujeto_;
            ++p_;
            cuentaOp();
            ExprPtr r;
            if (suj && empiezaComparacion()) r = intentaComparacion(suj);
            if (!r) r = parseNo();
            l = eBin("y", l, r);
            sujeto_ = suj;
        }
        return l;
    }

    ExprPtr parseNo() {
        ProfGuard g(profExpr_);
        if (profExpr_ > 150) falla("La expresión es demasiado profunda.");
        if (pal("no") && !(esPal(1) && enConjunto(tk(1)->clave, {"es", "esta", "son", "estan", "sea"}) && false)) {
            ++p_;
            ExprPtr e = eUn("no", parseNo());
            sujeto_ = nullptr;
            return e;
        }
        return parseComparacion();
    }

    bool simboloComparacion() const {
        const Token* t = tk();
        return t && t->tipo == Tipo::Simbolo &&
               enConjunto(t->texto, {"==", "=", "!=", "<", "<=", ">", ">="});
    }

    bool empiezaComparacion() const {
        if (simboloComparacion()) return true;
        const Token* t = tk();
        if (!t || t->tipo != Tipo::Palabra) return false;
        if (pal("no")) return esPal(1) && enConjunto(tk(1)->clave, {"es", "esta", "son"});
        if (pal("esta")) return pal("entre", 1);
        return enConjunto(t->clave, {"es", "son", "mayor", "menor", "igual", "distinto", "diferente",
                                     "superior", "inferior"});
    }

    ExprPtr parseComparacion() {
        ExprPtr izq = parseConcat();
        sujeto_ = nullptr;
        ExprPtr c = intentaComparacion(izq);
        if (c) {
            sujeto_ = izq;
            return c;
        }
        return izq;
    }

    // Intenta leer "<operador> <derecha>" con 'sujeto' como lado izquierdo. nullptr si no hay.
    ExprPtr intentaComparacion(const ExprPtr& sujeto) {
        const size_t ini = p_;
        bool neg = false, es = false;
        if (pal("no") && esPal(1) && enConjunto(tk(1)->clave, {"es", "esta", "son", "estan", "sea"})) {
            neg = true;
            ++p_;
        }
        if (esPal() && enConjunto(tk()->clave, {"es", "son", "sea", "estan"})) {
            es = true;
            ++p_;
        } else if (pal("esta")) {
            if (pal("entre", 1)) { es = true; ++p_; }
            else { p_ = ini; return nullptr; }
        }
        ExprPtr res;
        const Token* t = tk();
        if (t && t->tipo == Tipo::Simbolo && simboloComparacion()) {
            const std::string s = t->texto;
            ++p_;
            ExprPtr der = parseConcat();
            std::string op = (s == "=") ? "==" : s;
            res = eBin(op, sujeto, der);
        } else if (t && t->tipo == Tipo::Palabra) {
            const std::string k = t->clave;
            if (k == "igual") {
                ++p_;
                if (!tomaPal("a")) tomaPal("que");
                res = eBin("==", sujeto, parseConcat());
            } else if (k == "distinto" || k == "diferente") {
                ++p_;
                if (!tomaPal("de") && !tomaPal("a")) tomaPal("que");
                res = eBin("!=", sujeto, parseConcat());
            } else if (k == "mayor" || k == "menor" || k == "superior" || k == "inferior") {
                ++p_;
                bool incl = false;
                if (pal("o") && pal("igual", 1)) { p_ += 2; incl = true; }
                if (!tomaPal("que") && !tomaPal("a")) tomaPal("de");
                const bool mayor = (k == "mayor" || k == "superior");
                std::string op = mayor ? (incl ? ">=" : ">") : (incl ? "<=" : "<");
                res = eBin(op, sujeto, parseConcat());
            } else if (k == "al" && pal("menos", 1)) {
                p_ += 2;
                res = eBin(">=", sujeto, parseConcat());
            } else if (k == "como" && (pal("maximo", 1) || pal("mucho", 1))) {
                p_ += 2;
                res = eBin("<=", sujeto, parseConcat());
            } else if (k == "multiplo") {
                ++p_;
                exigePal("de", "Después de «múltiplo» falta «de» y un número.");
                res = eBin("==", eBin("%", sujeto, parseConcat()), eNum(0));
            } else if (k == "divisible") {
                ++p_;
                if (!tomaPal("entre")) tomaPal("por");
                res = eBin("==", eBin("%", sujeto, parseConcat()), eNum(0));
            } else if (k == "par") {
                ++p_;
                res = eBin("==", eBin("%", sujeto, eNum(2)), eNum(0));
            } else if (k == "impar") {
                ++p_;
                res = eBin("!=", eBin("%", sujeto, eNum(2)), eNum(0));
            } else if (k == "positivo" || k == "positiva") {
                ++p_;
                res = eBin(">", sujeto, eNum(0));
            } else if (k == "negativo" || k == "negativa") {
                ++p_;
                res = eBin("<", sujeto, eNum(0));
            } else if (k == "entre") {
                ++p_;
                ExprPtr a = parseConcat();
                exigePal("y", "Falta la «y» en «está entre A y B».");
                ExprPtr b = parseConcat();
                res = eBin("y", eBin(">=", sujeto, a), eBin("<=", sujeto, b));
            }
        }
        if (!res) {
            if (es) {
                // "x es 5": igualdad
                if (fin()) falla("Falta algo después de «es».");
                res = eBin("==", sujeto, parseConcat());
            } else {
                p_ = ini;
                return nullptr;
            }
        }
        if (neg) res = eUn("no", res);
        return res;
    }

    ExprPtr parseConcat() {
        ExprPtr l = parseSuma();
        for (;;) {
            if (sim("&") || hayFrase({"unido", "con"}) || hayFrase({"unida", "con"}) ||
                hayFrase({"concatenado", "con"}) || hayFrase({"concatenada", "con"}) ||
                hayFrase({"junto", "con"}) || hayFrase({"seguido", "de"}) || hayFrase({"unido", "a"})) {
                if (sim("&")) ++p_; else p_ += 2;
                cuentaOp();
                l = eBin("&", l, parseSuma());
            } else {
                break;
            }
        }
        return l;
    }

    ExprPtr parseSuma() {
        ExprPtr l = parseMul();
        for (;;) {
            if (sim("+") || pal("mas")) {
                ++p_;
                cuentaOp();
                l = eBin("+", l, parseMul());
            } else if (sim("-") || pal("menos")) {
                ++p_;
                cuentaOp();
                l = eBin("-", l, parseMul());
            } else {
                break;
            }
        }
        return l;
    }

    ExprPtr parseMul() {
        ExprPtr l = parseUnario();
        for (;;) {
            if (sim("*") || pal("por")) {
                ++p_;
                cuentaOp();
                l = eBin("*", l, parseUnario());
            } else if (sim("/") || pal("entre")) {
                ++p_;
                cuentaOp();
                l = eBin("/", l, parseUnario());
            } else if (sim("%") || pal("mod") || pal("modulo")) {
                ++p_;
                cuentaOp();
                l = eBin("%", l, parseUnario());
            } else if (pal("dividido") && (pal("entre", 1) || pal("por", 1))) {
                p_ += 2;
                cuentaOp();
                l = eBin("/", l, parseUnario());
            } else if (pal("multiplicado") && pal("por", 1)) {
                p_ += 2;
                cuentaOp();
                l = eBin("*", l, parseUnario());
            } else {
                break;
            }
        }
        return l;
    }

    ExprPtr parseUnario() {
        ProfGuard g(profExpr_);
        if (profExpr_ > 150) falla("La expresión es demasiado profunda.");
        if (sim("-") || pal("menos")) {
            ++p_;
            return eUn("-", parseUnario());
        }
        if (sim("+")) {
            ++p_;
            return parseUnario();
        }
        return parsePotencia();
    }

    ExprPtr parsePotencia() {
        ExprPtr base = parsePrimario();
        if (sim("^")) {
            ++p_;
            return eBin("^", base, parseUnario());
        }
        if (pal("elevado") || pal("elevada")) {
            ++p_;
            if (tomaPal("al")) {
                if (tomaPal("cuadrado")) return eBin("^", base, eNum(2));
                if (tomaPal("cubo")) return eBin("^", base, eNum(3));
                return eBin("^", base, parseUnario());
            }
            exigePal("a", "Después de «elevado» falta «a» y el exponente.");
            tomaPal("la");
            return eBin("^", base, parseUnario());
        }
        if (pal("al") && pal("cuadrado", 1)) { p_ += 2; return eBin("^", base, eNum(2)); }
        if (pal("al") && pal("cubo", 1)) { p_ += 2; return eBin("^", base, eNum(3)); }
        return base;
    }

    // operando "apretado" que debe ser una lista o un texto: salta "la lista", "el texto"...
    ExprPtr parseOperandoLista() {
        while (esPal() && enConjunto(tk()->clave, {"el", "la", "los", "las"}) && esPal(1)) ++p_;
        if (esPal() && enConjunto(tk()->clave, {"lista", "texto", "cadena", "variable"}) && esPal(1) &&
            !finOperando(tk(1)->clave))
            ++p_;
        return parsePrimario();
    }

    std::vector<ExprPtr> parseArgsParentesis() {
        std::vector<ExprPtr> args;
        const bool sy = stopY_, so = stopO_;
        stopY_ = stopO_ = false;
        exigeSim("(", "Falta abrir el paréntesis.");
        if (!tomaSim(")")) {
            for (;;) {
                args.push_back(parseExpr());
                if (tomaSim(",")) continue;
                break;
            }
            if (!tomaSim(")")) falla("Falta cerrar el paréntesis.");
        }
        stopY_ = sy;
        stopO_ = so;
        return args;
    }

    ExprPtr crearLlamada(const std::string& textoNombre, std::vector<ExprPtr> args) {
        const std::string clave = analisis::sinTildes(textoNombre);
        if (clave == "longitud" || clave == "largo" || clave == "len" || clave == "tamano") {
            if (args.size() != 1) falla("«" + textoNombre + "» necesita un solo valor.");
            return eLongitud(args[0]);
        }
        if (clave == "resto" && args.size() == 2) return eBin("%", args[0], args[1]);
        if (clave == "potencia" && args.size() == 2) return eBin("^", args[0], args[1]);
        std::string pre = funcionPredefinida(clave);
        if (!pre.empty()) return eLlamada(pre, std::move(args));
        const std::string nombre = analisis::aMinusculas(textoNombre);
        llamadas_.emplace_back(nombre, ln_->numero);
        return eLlamada(nombre, std::move(args));
    }

    ExprPtr parsePrimario() {
        ProfGuard g(profExpr_);
        if (profExpr_ > 150) falla("La expresión es demasiado profunda.");
        const Token* t = tk();
        if (!t) falla("Falta un valor o una expresión.");
        if (t->tipo == Tipo::Error) falla(t->texto + ".");
        if (t->tipo == Tipo::Numero) { ++p_; return eNum(t->num); }
        if (t->tipo == Tipo::Cadena) { ++p_; return eTxt(t->texto); }
        if (t->tipo == Tipo::Simbolo) {
            if (t->texto == "(") {
                ++p_;
                const bool sy = stopY_, so = stopO_;
                stopY_ = stopO_ = false;
                ExprPtr e = parseExpr();
                stopY_ = sy;
                stopO_ = so;
                if (!tomaSim(")")) falla("Falta cerrar el paréntesis.");
                sujeto_ = nullptr;
                return e;
            }
            falla("No entiendo «" + t->texto + "» en esta posición.");
        }
        // Palabra
        const std::string k = t->clave;
        const Token& tok = *t;

        if (k == "entonces" || k == "veces" || k == "hasta" || k == "desde")
            falla("Falta un valor antes de «" + tok.texto + "».");
        if (k == "verdadero" || k == "cierto") { ++p_; return eLog(true); }
        if (k == "falso") { ++p_; return eLog(false); }

        // articulos delante de otra palabra
        if (enConjunto(k, {"el", "la", "los", "las", "un", "una"}) && esPal(1) && !finOperando(tk(1)->clave)) {
            ++p_;
            return parsePrimario();
        }

        // nombre(args)
        if (sim("(", 1) && k != "elemento") {
            ++p_;
            std::vector<ExprPtr> args = parseArgsParentesis();
            return crearLlamada(tok.texto, std::move(args));
        }
        // nombre[indice]
        if (sim("[", 1)) {
            p_ += 2;
            const bool sy = stopY_, so = stopO_;
            stopY_ = stopO_ = false;
            ExprPtr idx = parseExpr();
            stopY_ = sy;
            stopO_ = so;
            if (!tomaSim("]")) falla("Falta cerrar el corchete «]».");
            return eElemento(eVar(nombreVar(tok)), idx);
        }

        // formas prefijas
        if (k == "raiz" || k == "valor" || k == "absoluto" || k == "abs" || k == "parte" ||
            k == "entero" || k == "redondeo" || k == "redondear") {
            const size_t ini = p_;
            std::string fn;
            if (k == "raiz") { ++p_; tomaPal("cuadrada"); fn = "raiz"; }
            else if (k == "valor" && pal("absoluto", 1)) { p_ += 2; fn = "abs"; }
            else if (k == "absoluto" || k == "abs") { ++p_; fn = "abs"; }
            else if (k == "parte" && pal("entera", 1)) { p_ += 2; fn = "entero"; }
            else if (k == "entero") { ++p_; fn = "entero"; }
            else if (k == "redondeo" || k == "redondear") { ++p_; fn = "redondear"; }
            if (!fn.empty() && (pal("de") || pal("del"))) {
                ++p_;
                ExprPtr x = parseSuma();
                return eLlamada(fn, {x});
            }
            p_ = ini;
        }
        if (k == "resto" && pal("de", 1)) {
            p_ += 2;
            tomaPal("dividir");
            ExprPtr a = parseUnario();
            if (!tomaPal("entre") && !tomaPal("y") && !tomaPal("por") && !tomaSim("/"))
                falla("En «resto de A entre B» falta «entre».");
            ExprPtr b = parseUnario();
            return eBin("%", a, b);
        }
        // "suma de A y B", "producto de A, B y C", "resta de A y B", "cociente de A entre B"
        if (enConjunto(k, {"suma", "producto", "resta", "cociente", "division"}) && pal("de", 1)) {
            p_ += 2;
            const bool div = k == "cociente" || k == "division";
            const char* op = k == "suma" ? "+" : k == "producto" ? "*" : k == "resta" ? "-" : "/";
            auto operando = [&] { return div ? parseUnario() : parseMul(); };   // «entre» no se come el divisor
            ExprPtr r = operando();
            bool hay = false;
            while (tomaSim(",") || tomaPal("y") || (div && tomaPal("entre"))) {
                hay = true;
                r = eBin(op, r, operando());
            }
            if (!hay) falla("En «" + tok.texto + " de A y B» falta el segundo valor.");
            return r;
        }
        if (enConjunto(k, {"longitud", "largo", "tamano"}) && (pal("de", 1) || pal("del", 1))) {
            p_ += 2;
            return eLongitud(parseOperandoLista());
        }
        if ((k == "cantidad" || k == "numero") && pal("de", 1) &&
            enConjunto(esPal(2) ? tk(2)->clave : "", {"elementos", "caracteres", "letras", "items", "valores"}) &&
            (pal("de", 3) || pal("del", 3))) {
            p_ += 4;
            return eLongitud(parseOperandoLista());
        }
        if ((k == "mayusculas" || k == "minusculas" || k == "mayuscula" || k == "minuscula") &&
            (pal("de", 1) || pal("del", 1))) {
            p_ += 2;
            return eLlamada(k[1] == 'a' ? "mayuscula" : "minuscula",
                            {parseOperandoLista()});
        }
        if ((k == "primer" || k == "primero" || k == "ultimo") && pal("elemento", 1) &&
            (pal("de", 2) || pal("del", 2))) {
            p_ += 3;
            ExprPtr lista = parseOperandoLista();
            return eElemento(lista, k == "ultimo" ? eLongitud(lista) : eNum(1));
        }
        if (k == "elemento") {
            const size_t ini = p_;
            try {
                ++p_;
                tomaPal("numero");
                ExprPtr idx = parseSuma();
                if (pal("de") || pal("del")) {
                    ++p_;
                    ExprPtr lista = parseOperandoLista();
                    return eElemento(lista, idx);
                }
            } catch (const ErrorParse&) {
            }
            p_ = ini;
        }
        if (k == "resultado" && (pal("de", 1) || pal("del", 1))) {
            p_ += 2;
            tomaPal("la");
            tomaPal("funcion");
            if (!esPal()) falla("Falta el nombre de la función en «resultado de …».");
            const Token nombreTok = *tk();
            ++p_;
            std::vector<ExprPtr> args;
            if (sim("(")) {
                args = parseArgsParentesis();
            } else if (pal("con") || pal("usando")) {
                ++p_;
                for (;;) {
                    args.push_back(parseExpr());
                    if (sim(",") && !(esPal(1) && esVerboFrase(tk(1)->clave))) { ++p_; continue; }
                    break;
                }
            }
            return crearLlamada(nombreTok.texto, std::move(args));
        }
        if (k == "aleatorio" || (k == "numero" && pal("aleatorio", 1))) {
            const size_t ini = p_;
            p_ += (k == "numero") ? 2 : 1;
            if (pal("entre")) {
                ++p_;
                ExprPtr a = parseSuma();
                exigePal("y", "En «aleatorio entre A y B» falta la «y».");
                ExprPtr b = parseSuma();
                return eLlamada("aleatorio", {a, b});
            }
            p_ = ini;
        }

        // variable
        ++p_;
        return eVar(nombreVar(tok));
    }

    // Lista de expresiones separadas por coma o "y" (la "y" no es el operador logico aqui).
    std::vector<ExprPtr> parseListaValores(bool paraLlamada = false) {
        std::vector<ExprPtr> v;
        const bool sy = stopY_, so = stopO_;
        stopY_ = true;
        if (paraLlamada) stopO_ = false;
        for (;;) {
            v.push_back(parseExpr());
            if (tomaSim(",")) continue;
            if (pal("y") && !(esPal(1) && (empiezaPor(tk(1)->clave, "guardar") ||
                                           empiezaPor(tk(1)->clave, "almacenar")))) {
                ++p_;
                continue;
            }
            break;
        }
        stopY_ = sy;
        stopO_ = so;
        return v;
    }

    // ------------------------------------------------------------ sufijo "y guardarlo en X"
    bool hayGuardar(size_t k) const {
        return esPal(k) && (empiezaPor(tk(k)->clave, "guard") || empiezaPor(tk(k)->clave, "almacen"));
    }

    // Lee "[y] guardar(lo|la) [el resultado] en X". Devuelve false si no hay sufijo.
    bool parseSufijoGuardar(std::string& destino) {
        const size_t ini = p_;
        if (pal("y") || sim(",")) ++p_;
        if (!hayGuardar(0)) { p_ = ini; return false; }
        ++p_;
        while (esPal() && enConjunto(tk()->clave, {"lo", "la", "los", "las", "el", "valor", "resultado",
                                                   "respuesta", "dato", "texto", "numero", "eso", "esto"}) &&
               restantes() > 2)
            ++p_;
        if (!(pal("en") || pal("como") || pal("a")))
            falla("Falta decir dónde guardarlo: «… y guardarlo en X».");
        ++p_;
        while (esPal() && enConjunto(tk()->clave, {"la", "el", "variable"}) && restantes() > 1) ++p_;
        if (!esPal()) falla("Falta el nombre de la variable donde guardar.");
        destino = nombreVar(*tk());
        ++p_;
        return true;
    }

    // ------------------------------------------------------------------- frases simples
    void hLeer(std::vector<Nodo>& out) {
        ++p_;  // verbo
        tomaFrase({"al", "usuario"}) || tomaFrase({"del", "usuario"}) || tomaFrase({"del", "teclado"}) ||
            tomaFrase({"por", "teclado"});
        // buscar "y guardar..."
        size_t g = restantes();
        for (size_t k = 0; k < restantes(); ++k) {
            if ((pal("y", k) || sim(",", k)) && hayGuardar(k + 1)) { g = k; break; }
            if (hayGuardar(k) && k > 0) { g = k; break; }
        }
        if (g < restantes()) {
            const size_t iniP = p_;
            const size_t finP = p_ + g;
            if (finP == iniP) falla("Falta la pregunta que se le hace al usuario.");
            std::string pregunta;
            if (finP - iniP == 1 && (*T_)[iniP].tipo == Tipo::Cadena) pregunta = (*T_)[iniP].texto;
            else {
                for (size_t k = iniP; k < finP; ++k)
                    if ((*T_)[k].tipo == Tipo::Error) falla((*T_)[k].texto + ".");
                pregunta = textoEntre(iniP, finP);
            }
            p_ = finP;
            std::string destino;
            if (!parseSufijoGuardar(destino)) falla("Falta decir dónde guardar la respuesta.");
            finalizar();
            Nodo n = nodo(Clase::Leer);
            n.nombre = destino;
            n.exprs.push_back(eTxt(pregunta));
            out.push_back(std::move(n));
            return;
        }
        // Leer A, B y C
        if (fin()) falla("Falta el nombre de la variable en la que guardar lo leído.");
        std::vector<std::string> nombres;
        for (;;) {
            nombres.push_back(leerVariable());
            if (tomaSim(",") || tomaPal("y")) continue;
            break;
        }
        finalizar();
        for (const auto& nm : nombres) {
            Nodo n = nodo(Clase::Leer);
            n.nombre = nm;
            out.push_back(std::move(n));
        }
    }

    void hMostrar(std::vector<Nodo>& out) {
        ++p_;
        tomaFrase({"en", "pantalla"}) || tomaFrase({"por", "pantalla"}) || tomaFrase({"en", "la", "pantalla"}) ||
            tomaFrase({"por", "consola"}) || tomaFrase({"en", "consola"});
        if ((pal("mensaje") || pal("texto")) && tk(1) && tk(1)->tipo == Tipo::Cadena) ++p_;
        if (fin()) falla("Falta lo que se quiere mostrar.");
        Nodo n = nodo(Clase::Escribir);
        n.exprs = parseListaValores();
        finalizar();
        out.push_back(std::move(n));
    }

    Nodo asignar(const std::string& var, ExprPtr valor) {
        Nodo n = nodo(Clase::Asignar);
        n.nombre = var;
        n.exprs.push_back(std::move(valor));
        return n;
    }

    // "V <conector> X" : valor y variable al final
    void hValorYVariable(std::vector<Nodo>& out, std::initializer_list<const char*> conectores,
                         const char* verbo, const char* op /*nullptr = asignar directo*/) {
        ++p_;
        if (fin()) falla(std::string("Falta el valor después de «") + verbo + "».");
        ExprPtr v = parseExpr();
        bool ok = false;
        for (const char* c : conectores)
            if (tomaPal(c)) { ok = true; break; }
        if (!ok) falla(std::string("En «") + verbo + "» falta «" + *conectores.begin() + "» y la variable.");
        const std::string x = leerVariable();
        finalizar();
        if (op) out.push_back(asignar(x, eBin(op, eVar(x), v)));
        else out.push_back(asignar(x, v));
    }

    // "VERBO X [por|entre|en] V" con operacion sobre X
    void hVariableYValor(std::vector<Nodo>& out, std::initializer_list<const char*> conectores,
                         const char* verbo, const char* op) {
        ++p_;
        const std::string x = leerVariable(("Falta la variable después de «" + std::string(verbo) + "».").c_str());
        bool ok = false;
        for (const char* c : conectores)
            if (tomaPal(c)) { ok = true; break; }
        if (!ok) falla(std::string("En «") + verbo + "» falta «" + *conectores.begin() + "» y un valor.");
        ExprPtr v = parseExpr();
        finalizar();
        out.push_back(asignar(x, eBin(op, eVar(x), v)));
    }

    // "VERBO X [en V]"  (incrementar/disminuir)
    void hIncremento(std::vector<Nodo>& out, const char* verbo, const char* op) {
        ++p_;
        const std::string x = leerVariable(("Falta la variable después de «" + std::string(verbo) + "».").c_str());
        ExprPtr v = eNum(1);
        if (tomaPal("en") || tomaPal("a") || tomaPal("de")) v = parseExpr();
        while (esPal() && enConjunto(tk()->clave, {"unidad", "unidades", "vez", "veces"})) ++p_;
        finalizar();
        out.push_back(asignar(x, eBin(op, eVar(x), v)));
    }

    // "Poner X en V", "Establecer X en V", "Definir X como V" ...
    void hPoner(std::vector<Nodo>& out, const char* verbo) {
        ++p_;
        const std::string x = leerVariable(("Falta la variable después de «" + std::string(verbo) + "».").c_str());
        if (tomaPal("igual")) {
            tomaPal("a");
        } else if (!(tomaPal("en") || tomaPal("como") || tomaPal("con") || tomaPal("a") || tomaSim("=") ||
                     tomaSim("<-"))) {
            falla(std::string("En «") + verbo + "» falta «en» y el valor. Ejemplo: " + verbo + " suma en 0");
        }
        ExprPtr v = parseExpr();
        finalizar();
        out.push_back(asignar(x, v));
    }
    void hAsignar(std::vector<Nodo>& out) {
        // Asignar a X el valor V  |  Asignar V a X
        if (pal("al", 1) && (pal("elemento", 2) || pal("indice", 2) || pal("posicion", 2))) {
            ++p_;
            hElementoAsignar(out);
            return;
        }
        if (pal("a", 1) && esPal(2) && !finOperando(tk(2)->clave)) {
            p_ += 2;
            const std::string x = leerVariable();
            while (esPal() && enConjunto(tk()->clave, {"el", "valor", "como", "con", "de"}) && restantes() > 1) ++p_;
            tomaSim("=");
            ExprPtr v = parseExpr();
            finalizar();
            out.push_back(asignar(x, v));
            return;
        }
        hValorYVariable(out, {"a", "en"}, "Asignar", nullptr);
    }

    // Tras el verbo: "[el|la] [elemento|posicion] I de [la lista] L [el valor|por|con|=] V"
    void hElementoAsignar(std::vector<Nodo>& out) {
        if (pal("al") || pal("en")) ++p_;
        while (pal("el") || pal("la")) ++p_;
        if (pal("elemento") || pal("posicion") || pal("lugar") || pal("indice") || pal("casilla")) ++p_;
        ExprPtr idx = parseSuma();
        if (!(tomaPal("de") || tomaPal("del"))) falla("Falta «de» y el nombre de la lista después del número de elemento.");
        while ((pal("la") || pal("el")) && restantes() > 1) ++p_;
        if (pal("lista") && restantes() > 1 && esPal(1) && !finOperando(tk(1)->clave)) ++p_;
        if (!esPal()) falla("Falta el nombre de la lista.");
        const std::string lista = nombreVar(*tk());
        ++p_;
        while (esPal() && enConjunto(tk()->clave, {"el", "valor", "con", "por", "a", "como", "la", "de", "nuevo"}) &&
               restantes() > 1)
            ++p_;
        tomaSim("=") || tomaSim(":") || tomaSim("<-");
        if (fin()) falla("Falta el valor que se quiere poner en el elemento.");
        ExprPtr v = parseExpr();
        finalizar();
        Nodo n = nodo(Clase::AsignarElemento);
        n.nombre = lista;
        n.exprs = {idx, v};
        out.push_back(std::move(n));
    }

    bool hayElementoAdelante(size_t desde = 0) const {
        size_t k = desde;
        while (pal("el", k) || pal("la", k) || pal("al", k) || pal("en", k)) ++k;
        return pal("elemento", k) || pal("posicion", k) || pal("lugar", k) || pal("indice", k) || pal("casilla", k);
    }

    // X vale V | X = V | X toma el valor V | X es V ...
    bool esAsignacionDirecta() const {
        if (!esPal()) return false;
        if (esPal(1) && enConjunto(tk(1)->clave, {"vale", "valdra", "toma", "queda"})) return true;
        if (pal("pasa", 1) && pal("a", 2)) return true;
        if (sim("=", 1) || sim("<-", 1)) return true;
        if (pal("es", 1) && !esVerboFrase(tk()->clave)) return true;
        return false;
    }

    void hAsignacionDirecta(std::vector<Nodo>& out) {
        const std::string x = nombreVar(*tk());
        ++p_;
        if (tomaPal("pasa")) { exigePal("a", "Falta «a valer»."); tomaPal("valer"); }
        else if (tomaPal("toma") || tomaPal("queda")) {
            while (esPal() && enConjunto(tk()->clave, {"el", "valor", "de", "en", "como"}) && restantes() > 1) ++p_;
        } else if (!(tomaPal("vale") || tomaPal("valdra") || tomaPal("es") || tomaSim("=") || tomaSim("<-"))) {
            falla();
        }
        ExprPtr v = parseExpr();
        finalizar();
        out.push_back(asignar(x, v));
    }

    void hCalcular(std::vector<Nodo>& out) {
        ++p_;
        const std::string x = leerVariable("Falta la variable después de «Calcular».");
        if (tomaPal("igual")) {
            tomaPal("a");
        } else if (!(tomaPal("como") || tomaPal("es") || tomaSim("=") || tomaSim(":") || tomaSim("<-"))) {
            falla("En «Calcular» falta «como» y la expresión. Ejemplo: Calcular area como base * altura");
        }
        ExprPtr v = parseExpr();
        finalizar();
        out.push_back(asignar(x, v));
    }

    // ------------------------------------------------------------------------- listas
    void hCrearLista(std::vector<Nodo>& out) {
        ++p_;  // crear / declarar / definir
        while (pal("la") || pal("una") || pal("nueva")) ++p_;
        exigePal("lista", "Después de «Crear» falta la palabra «lista». Ejemplo: Crear la lista notas");
        while (pal("vacia") || pal("llamada") || pal("de") || pal("nombre") || pal("que") || pal("se") ||
               pal("llama"))
            ++p_;
        if (!esPal()) falla("Falta el nombre de la lista.");
        Nodo n = nodo(Clase::CrearLista);
        n.nombre = nombreVar(*tk());
        ++p_;
        if (tomaPal("vacia")) {
        } else if (pal("con") || pal("de") || sim("=")) {
            ++p_;
            while (esPal() && enConjunto(tk()->clave, {"los", "las", "elementos", "valores", "numeros", "datos", "el", "la"}) &&
                   restantes() > 1)
                ++p_;
            if (tomaPal("nada") || tomaPal("vacia")) {
            } else {
                n.exprs = parseListaValores();
            }
        }
        finalizar();
        out.push_back(std::move(n));
    }

    void hAgregar(std::vector<Nodo>& out) {
        ++p_;
        if (fin()) falla("Falta el valor que se quiere agregar.");
        ExprPtr v = parseExpr();
        while (esPal() && enConjunto(tk()->clave, {"a", "al", "en", "final", "de", "la", "lista", "el", "del", "ultimo", "fin"}) &&
               restantes() > 1)
            ++p_;
        if (!esPal()) falla("Falta el nombre de la lista. Ejemplo: Agregar 5 a notas");
        Nodo n = nodo(Clase::AgregarLista);
        n.nombre = nombreVar(*tk());
        ++p_;
        finalizar();
        n.exprs.push_back(v);
        out.push_back(std::move(n));
    }

    void hQuitar(std::vector<Nodo>& out) {
        ++p_;
        while (pal("el") || pal("la")) ++p_;
        ExprPtr idx;
        bool ultimo = false;
        if (pal("ultimo") || pal("ultima")) { ++p_; ultimo = true; tomaPal("elemento"); }
        else if (pal("primer") || pal("primero") || pal("primera")) { ++p_; idx = eNum(1); tomaPal("elemento"); }
        else {
            if (pal("elemento") || pal("posicion") || pal("lugar") || pal("indice")) ++p_;
            idx = parseSuma();
        }
        if (!(tomaPal("de") || tomaPal("del") || tomaPal("en")))
            falla("Falta «de» y el nombre de la lista. Ejemplo: Quitar el elemento 2 de notas");
        while ((pal("la") || pal("el")) && restantes() > 1) ++p_;
        if (pal("lista") && restantes() > 1 && esPal(1) && !finOperando(tk(1)->clave)) ++p_;
        if (!esPal()) falla("Falta el nombre de la lista.");
        Nodo n = nodo(Clase::QuitarLista);
        n.nombre = nombreVar(*tk());
        ++p_;
        finalizar();
        n.exprs.push_back(ultimo ? eLongitud(eVar(n.nombre)) : idx);
        out.push_back(std::move(n));
    }

    // Invertir la lista notas / Invertir el orden de la lista notas / Invertir notas
    void hInvertir(std::vector<Nodo>& out) {
        ++p_;
        while ((pal("el") || pal("la")) && restantes() > 1) ++p_;
        if (pal("orden") && restantes() > 1) {
            ++p_;
            if (pal("de") || pal("del")) ++p_;
            while ((pal("la") || pal("el") || pal("los") || pal("las")) && restantes() > 1) ++p_;
            if (pal("elementos") && restantes() > 1) {
                ++p_;
                if (pal("de") || pal("del")) ++p_;
                while ((pal("la") || pal("el")) && restantes() > 1) ++p_;
            }
        }
        if (pal("lista") && restantes() > 1 && esPal(1) && !finOperando(tk(1)->clave)) ++p_;
        if (!esPal()) falla("Falta el nombre de la lista. Ejemplo: Invertir la lista notas");
        Nodo n = nodo(Clase::InvertirLista);
        n.nombre = nombreVar(*tk());
        ++p_;
        finalizar();
        out.push_back(std::move(n));
    }

    // ----------------------------------------------------------------------- funciones
    void hLlamar(std::vector<Nodo>& out) {
        ++p_;
        while (pal("a") || pal("la") || pal("al") || pal("funcion") || pal("procedimiento") || pal("el")) {
            if (restantes() <= 1) break;
            ++p_;
        }
        if (!esPal() || (restantes() == 1 && enConjunto(tk()->clave, {"a", "la", "al", "el", "funcion", "procedimiento"}))) falla("Falta el nombre de la función. Ejemplo: Llamar a saludar");
        Nodo n = nodo(Clase::Llamar);
        const std::string textoNombre = tk()->texto;
        n.nombre = analisis::aMinusculas(textoNombre);
        ++p_;
        if (sim("(")) {
            n.exprs = parseArgsParentesis();
        } else if (pal("con") || pal("usando") || pal("pasando") || pal("dando")) {
            ++p_;
            while (esPal() && enConjunto(tk()->clave, {"los", "las", "argumentos", "parametros", "valores", "el", "la"}) &&
                   restantes() > 1)
                ++p_;
            n.exprs = parseListaValores(true);
        }
        parseSufijoGuardar(n.destino);
        finalizar();
        llamadas_.emplace_back(n.nombre, ln_->numero);
        out.push_back(std::move(n));
    }

    void hDevolver(std::vector<Nodo>& out) {
        ++p_;
        Nodo n = nodo(Clase::Devolver);
        if (!fin()) n.exprs.push_back(parseExpr());
        finalizar();
        out.push_back(std::move(n));
    }

    void hDetener(std::vector<Nodo>& out) {
        ++p_;
        while (esPal() && enConjunto(tk()->clave, {"el", "la", "del", "programa", "algoritmo", "todo", "ejecucion",
                                                   "aqui", "ahora", "ya", "de", "inmediato"}))
            ++p_;
        finalizar();
        out.push_back(nodo(Clase::Detener));
    }

    // ---------------------------------------------------------------- bloques y cabeceras
    // Despues de la cabecera: bloque (":" al final) o frase en la misma linea.
    // Devuelve true si se espera un bloque en las lineas siguientes.
    bool cierreDeCabecera(std::vector<Nodo>& cuerpo, bool enLinea) {
        tomaPal("entonces");
        tomaSim(",");
        tomaPal("entonces");
        if (fin() || (sim(":") && restantes() == 1)) {
            tomaSim(":");
            if (enLinea) falla("No puedo abrir un bloque en medio de una línea; escribe la frase completa o usa líneas separadas.");
            if (p_ > 0 && !(T_->back().tipo == Tipo::Simbolo && T_->back().texto == ":")) {
                // sin ":" -> solo vale si la siguiente linea esta mas sangrada
                const bool hay = idx_ + 1 < L_.size() && L_[idx_ + 1].sangria > ln_->sangria;
                if (!hay) falla("Esta frase abre un bloque, pero falta «:» al final de la línea.");
            }
            return true;
        }
        tomaSim(":");
        if (fin()) return true;
        // frase en la misma linea
        std::vector<Token> resto(T_->begin() + static_cast<long>(p_), T_->end());
        p_ = T_->size();
        EstadoSi st;
        frase(*ln_, resto, cuerpo, st, true);
        return false;
    }

    void abrirBloque(const LineaFuente& ln, std::vector<Nodo>& cuerpo, const char* nombre) {
        ++idx_;
        cuerpo = parseBloque(ln.sangria);
        if (cuerpo.empty()) avisar(ln.numero, std::string("El bloque «") + nombre + "» está vacío: escribe debajo, con sangría, lo que se debe hacer.");
    }

    void avisar(int linea, const std::string& msg) {
        Diagnostico d;
        d.linea = linea;
        d.mensaje = msg;
        d.esError = false;
        diag_.push_back(d);
    }

    void saltarHijos(int sangria) {
        while (idx_ < L_.size() && L_[idx_].sangria > sangria) ++idx_;
    }

    // Si ... (el cursor esta en "si")
    Nodo parseSi(const LineaFuente& ln, bool enLinea) {
        Nodo n = nodo(Clase::Si, p_);
        ++p_;
        if (fin()) falla("Falta la condición después de «Si».");
        n.exprs.push_back(parseExpr());
        if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Si");
        return n;
    }

    Nodo* cadenaSi(std::vector<Nodo>& out, const EstadoSi& st) {
        Nodo* n = &out[static_cast<size_t>(st.idx)];
        for (int i = 0; i < st.prof; ++i) n = &n->sino[0];
        return n;
    }

    bool esSinoAhora() const {
        if (pal("si") && pal("no", 1)) {
            if (restantes() == 2) return true;
            return sim(",", 2) || sim(":", 2) || pal("entonces", 2) || pal("si", 2);
        }
        if (pal("sino")) return true;
        if (hayFrase({"de", "lo", "contrario"}) || hayFrase({"en", "caso", "contrario"}) ||
            hayFrase({"caso", "contrario"}) || hayFrase({"en", "otro", "caso"}) ||
            hayFrase({"en", "cualquier", "otro", "caso"}))
            return true;
        return false;
    }

    void hSino(const LineaFuente& ln, std::vector<Nodo>& out, EstadoSi& st, bool enLinea) {
        if (pal("si")) p_ += 2;
        else if (pal("sino")) ++p_;
        else if (hayFrase({"en", "cualquier", "otro", "caso"})) p_ += 4;
        else if (hayFrase({"de", "lo", "contrario"}) || hayFrase({"en", "caso", "contrario"}) ||
                 hayFrase({"en", "otro", "caso"}))
            p_ += 3;
        else p_ += 2;
        if (st.idx < 0)
            falla("Hay un «Si no» sin un «Si» justo antes. Debe ir debajo de un «Si …» y con la misma sangría.");
        Nodo* c = cadenaSi(out, st);
        if (!c->sino.empty()) falla("Este «Si» ya tiene su «Si no». No puede haber dos seguidos.");
        tomaSim(",");
        if (pal("si")) {
            if (st.prof >= 300)
                falla("Hay demasiados «Si no, si» encadenados. Usa «Según» para elegir entre muchos casos.");
            Nodo n2 = parseSi(ln, enLinea);
            c = cadenaSi(out, st);
            c->sino.push_back(std::move(n2));
            ++st.prof;
        } else {
            std::vector<Nodo> cuerpo;
            if (cierreDeCabecera(cuerpo, enLinea)) abrirBloque(ln, cuerpo, "Si no");
            c = cadenaSi(out, st);
            c->sino = std::move(cuerpo);
            st.idx = -1;
        }
    }

    void hMientras(const LineaFuente& ln, std::vector<Nodo>& out, bool enLinea) {
        Nodo n = nodo(Clase::Mientras);
        ++p_;
        tomaPal("que");
        if (fin()) falla("Falta la condición después de «Mientras».");
        n.exprs.push_back(parseExpr());
        tomaPal("hacer");
        if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Mientras");
        out.push_back(std::move(n));
    }

    ExprPtr parsePaso() {
        static const std::pair<const char*, double> numeros[] = {
            {"uno", 1}, {"una", 1}, {"dos", 2}, {"tres", 3}, {"cuatro", 4}, {"cinco", 5}, {"seis", 6},
            {"siete", 7}, {"ocho", 8}, {"nueve", 9}, {"diez", 10}};
        if (esPal() && pal("en", 1)) {
            for (const auto& nu : numeros)
                if (pal(nu.first)) { ++p_; return eNum(nu.second); }
        }
        return parseSuma();
    }

    void hPara(const LineaFuente& ln, std::vector<Nodo>& out, bool enLinea) {
        Nodo n = nodo(Clase::Para);
        ++p_;
        if (pal("cada")) {
            ++p_;
            if ((pal("elemento") || pal("valor") || pal("item") || pal("numero") || pal("nota")) && esPal(1) &&
                (pal("en", 2) || pal("de", 2) || pal("dentro", 2)))
                ++p_;
            if (!esPal()) falla("Falta el nombre de la variable. Ejemplo: Para cada nota en notas:");
            const std::string x = nombreVar(*tk());
            ++p_;
            if (!(tomaPal("en") || tomaPal("de") || tomaFrase({"dentro", "de"})))
                falla("En «Para cada» falta «en» y la lista. Ejemplo: Para cada nota en notas:");
            ExprPtr lista = parseOperandoLista();
            n.nombre = "_posicion_" + x;
            n.exprs = {eNum(1), eLongitud(lista)};
            if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Para cada");
            Nodo tomar;
            tomar.clase = Clase::Asignar;
            tomar.linea = ln.numero;
            tomar.nombre = x;
            tomar.exprs.push_back(eElemento(lista, eVar(n.nombre)));
            tomar.textoOriginal = "Tomar el siguiente elemento: " + x;
            n.cuerpo.insert(n.cuerpo.begin(), std::move(tomar));
            out.push_back(std::move(n));
            return;
        }
        n.nombre = leerVariable("Falta el contador. Ejemplo: Para i desde 1 hasta 10:");
        if (!(tomaPal("desde") || tomaPal("de") || tomaSim("=") || tomaSim("<-")))
            falla("En «Para» falta «desde». Ejemplo: Para i desde 1 hasta 10:");
        ExprPtr desde = parseSuma();
        if (!(tomaPal("hasta") || tomaPal("a"))) falla("En «Para» falta «hasta». Ejemplo: Para i desde 1 hasta 10:");
        tomaPal("que") ;
        ExprPtr hasta = parseSuma();
        ExprPtr paso;
        while (esPal() && enConjunto(tk()->clave, {"avanzando", "saltando", "yendo", "incrementando", "contando"})) ++p_;
        if (pal("bajando") || pal("descendiendo") || pal("decreciendo")) {
            ++p_;
            paso = eNum(-1);
        } else if (pal("de")) {
            ++p_;
            paso = parsePaso();
            if (tomaPal("en")) parsePaso();
        } else if (pal("con") && pal("paso", 1)) {
            p_ += 2;
            paso = parseSuma();
        } else if (pal("paso")) {
            ++p_;
            paso = parseSuma();
        } else if (pal("cada")) {
            ++p_;
            paso = parseSuma();
        }
        n.exprs = {desde, hasta};
        if (paso) n.exprs.push_back(paso);
        tomaPal("hacer");
        if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Para");
        out.push_back(std::move(n));
    }

    void hRepetir(const LineaFuente& ln, std::vector<Nodo>& out, bool enLinea) {
        ++p_;
        if (fin() || (sim(":") && restantes() == 1)) {
            // Repetir: ... Hasta que COND
            if (enLinea) falla("«Repetir:» necesita un bloque debajo y «Hasta que …» al final.");
            Nodo n = nodo(Clase::RepetirHasta);
            ++idx_;
            n.cuerpo = parseBloque(ln.sangria);
            if (n.cuerpo.empty()) avisar(ln.numero, "El bloque «Repetir» está vacío: escribe debajo, con sangría, lo que se debe repetir.");
            if (idx_ < L_.size() && L_[idx_].sangria <= ln.sangria && L_[idx_].sangria > blocPadre_ &&
                !L_[idx_].tokens.empty() && L_[idx_].tokens[0].tipo == Tipo::Palabra &&
                L_[idx_].tokens[0].clave == "hasta") {
                const LineaFuente& lh = L_[idx_];
                ++idx_;
                try {
                    Cursor g(*this);
                    T_ = &lh.tokens;
                    p_ = 1;
                    ln_ = &lh;
                    stopY_ = stopO_ = false;
                    tomaPal("que");
                    if (fin()) falla("Falta la condición después de «Hasta que».");
                    n.exprs.push_back(parseExpr());
                    finalizar();
                } catch (const ErrorParse& e) {
                    reportar(lh, e);
                    return;
                }
                out.push_back(std::move(n));
                return;
            }
            falla("Falta «Hasta que …» para cerrar este «Repetir:». Va después del bloque, con la misma sangría que «Repetir:».");
        }
        if (pal("hasta")) {
            ++p_;
            tomaPal("que");
            Nodo n = nodo(Clase::RepetirHasta);
            n.exprs.push_back(parseExpr());
            if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Repetir hasta que");
            out.push_back(std::move(n));
            return;
        }
        if (pal("mientras")) {
            Nodo n = nodo(Clase::Mientras);
            ++p_;
            tomaPal("que");
            n.exprs.push_back(parseExpr());
            if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Repetir mientras");
            out.push_back(std::move(n));
            return;
        }
        Nodo n = nodo(Clase::RepetirVeces);
        n.exprs.push_back(parseExpr());
        if (!(tomaPal("veces") || tomaPal("vez")))
            falla("En «Repetir» falta la palabra «veces». Ejemplo: Repetir 3 veces:");
        if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Repetir");
        out.push_back(std::move(n));
    }
    int blocPadre_ = -1;

    void hSegun(const LineaFuente& ln, std::vector<Nodo>& out, bool enLinea) {
        if (enLinea) falla("«Según» necesita un bloque con sus casos debajo.");
        Nodo n = nodo(Clase::Segun);
        if (hayFrase({"en", "caso", "de"})) p_ += 3;
        else ++p_;
        while (esPal() && enConjunto(tk()->clave, {"sea", "dependiendo", "de", "del", "el", "valor", "la"}) &&
               restantes() > 1 && !sim(":", 1))
            ++p_;
        if (fin()) falla("Falta el valor que se compara. Ejemplo: Según opcion:");
        n.exprs.push_back(parseExpr());
        tomaPal("hacer");
        const bool dosPuntos = tomaSim(":");
        if (!fin()) finalizar();
        if (!dosPuntos && !(idx_ + 1 < L_.size() && L_[idx_ + 1].sangria > ln.sangria))
            falla("Falta «:» al final de «Según …».");
        ++idx_;
        bool hayDefecto = false;
        int casos = 0;
        while (idx_ < L_.size() && L_[idx_].sangria > ln.sangria) {
            const LineaFuente& cl = L_[idx_];
            const size_t mio = idx_;
            try {
                casoSegun(cl, n, hayDefecto, casos);
            } catch (const ErrorParse& e) {
                reportar(cl, e);
                if (idx_ == mio) { ++idx_; saltarHijos(cl.sangria); }
            }
        }
        if (casos == 0 && n.sino.empty())
            avisar(ln.numero, "El «Según» no tiene casos: escribe debajo «Si es VALOR:» con sangría.");
        out.push_back(std::move(n));
    }

    void casoSegun(const LineaFuente& cl, Nodo& segun, bool& hayDefecto, int& casos) {
        Cursor g(*this);
        T_ = &cl.tokens;
        p_ = 0;
        ln_ = &cl;
        stopY_ = stopO_ = false;
        bool defecto = false;
        if (hayFrase({"en", "otro", "caso"}) || hayFrase({"en", "cualquier", "otro", "caso"}) ||
            hayFrase({"de", "lo", "contrario"}) || hayFrase({"en", "caso", "contrario"}) ||
            hayFrase({"por", "defecto"}) || hayFrase({"si", "no"}) || hayFrase({"otro", "caso"}) ||
            hayFrase({"caso", "contrario"}) || pal("sino") || pal("otros") || pal("defecto")) {
            defecto = true;
            if (hayFrase({"en", "cualquier", "otro", "caso"})) p_ += 4;
            else if (hayFrase({"en", "otro", "caso"}) || hayFrase({"de", "lo", "contrario"}) ||
                     hayFrase({"en", "caso", "contrario"}))
                p_ += 3;
            else if (pal("sino") || pal("otros") || pal("defecto")) p_ += 1;
            else p_ += 2;
        } else if (pal("si") || pal("cuando") || pal("caso")) {
            if (hayFrase({"en", "el", "caso", "de"})) p_ += 4;
            ++p_;
            while (esPal() && enConjunto(tk()->clave, {"es", "vale", "sea", "fuera", "igual", "a", "de", "el", "valor", "ser", "son", "esta"}) &&
                   restantes() > 1 && !sim(":", 1))
                ++p_;
        } else if (hayFrase({"en", "el", "caso", "de"})) {
            p_ += 4;
        } else {
            falla("Dentro de «Según» solo puede haber casos: «Si es VALOR:» y «En otro caso:».");
        }
        std::vector<ExprPtr> valores;
        if (!defecto) {
            const bool sy = stopY_, so = stopO_;
            stopY_ = stopO_ = true;
            for (;;) {
                valores.push_back(parseExpr());
                if (tomaSim(",") || tomaPal("o") || tomaPal("y")) continue;
                break;
            }
            stopY_ = sy;
            stopO_ = so;
        } else {
            tomaSim(",");
        }
        std::vector<Nodo> cuerpo;
        // cierre: bloque o frase en la misma linea
        tomaSim(",");
        if (fin() || (sim(":") && restantes() == 1)) {
            tomaSim(":");
            const bool hay = idx_ + 1 < L_.size() && L_[idx_ + 1].sangria > cl.sangria;
            if (!hay && !(T_->back().tipo == Tipo::Simbolo && T_->back().texto == ":"))
                falla("Falta «:» al final del caso.");
            ++idx_;
            cuerpo = parseBloque(cl.sangria);
            if (cuerpo.empty()) avisar(cl.numero, "Este caso está vacío: escribe debajo, con sangría, lo que se debe hacer.");
        } else {
            tomaSim(":");
            std::vector<Token> resto(T_->begin() + static_cast<long>(p_), T_->end());
            p_ = T_->size();
            EstadoSi st;
            frase(cl, resto, cuerpo, st, true);
            ++idx_;
        }
        if (defecto) {
            if (hayDefecto) falla("Ya hay un «En otro caso» en este «Según».");
            hayDefecto = true;
            segun.sino = std::move(cuerpo);
        } else {
            for (auto& v : valores) {
                Nodo::Caso c;
                c.valor = v;
                c.cuerpo = cuerpo;
                segun.casos.push_back(std::move(c));
                ++casos;
            }
        }
    }

    void hFuncion(const LineaFuente& ln, bool enLinea) {
        if (enLinea) falla("Una función se define en líneas aparte, con su bloque debajo.");
        Nodo n = nodo(Clase::DefinirFuncion);
        ++p_;  // definir/crear/declarar/funcion
        if (pal("funcion") || pal("procedimiento")) ++p_;
        if (!esPal()) falla("Falta el nombre de la función. Ejemplo: Definir función saludar:");
        n.nombre = nombreVar(*tk());
        {
            const std::string cl = analisis::sinTildes(n.nombre);
            if (!funcionPredefinida(cl).empty() || enConjunto(cl, {"longitud", "largo", "len", "tamano", "resto", "potencia"}))
                avisar(ln.numero, "El nombre '" + n.nombre + "' coincide con una función predefinida; elige otro");
        }
        ++p_;
        if (sim("(")) {
            ++p_;
            if (!tomaSim(")")) {
                for (;;) {
                    if (!esPal()) falla("Falta el nombre de un parámetro.");
                    n.params.push_back(nombreVar(*tk()));
                    ++p_;
                    if (tomaSim(",")) continue;
                    break;
                }
                if (!tomaSim(")")) falla("Falta cerrar el paréntesis de los parámetros.");
            }
        } else {
            while (esPal() && enConjunto(tk()->clave, {"que", "recibe", "recibir", "recibiendo", "con", "los", "el",
                                                       "parametro", "parametros", "argumento", "argumentos", "de", "entrada", "usando", "toma", "tiene"}) &&
                   restantes() > 1 && !sim(":", 1))
                ++p_;
            if (esPal() && !sim(":")) {
                for (;;) {
                    if (!esPal()) falla("Falta el nombre de un parámetro.");
                    n.params.push_back(nombreVar(*tk()));
                    ++p_;
                    if (tomaSim(",") || tomaPal("y")) continue;
                    break;
                }
            }
        }
        for (size_t i = 0; i < n.params.size(); ++i)
            for (size_t j = i + 1; j < n.params.size(); ++j)
                if (n.params[i] == n.params[j]) falla("El parámetro «" + n.params[i] + "» está repetido.");
        tomaPal("hacer");
        const bool dosPuntos = tomaSim(":");
        if (!fin()) finalizar();
        if (!dosPuntos && !(idx_ + 1 < L_.size() && L_[idx_ + 1].sangria > ln.sangria))
            falla("Falta «:» al final de la definición de la función.");
        auto it = prog_.funciones.find(n.nombre);
        if (it != prog_.funciones.end())
            falla("La función «" + n.nombre + "» ya fue definida en la línea " + std::to_string(it->second.linea) + ".");
        abrirBloque(ln, n.cuerpo, "función");
        prog_.funciones[n.nombre] = std::move(n);
    }

    void hTitulo() {
        // "Algoritmo: titulo libre"
        const std::string completo = ln_->texto;
        size_t desde = (*T_)[0].fin;
        if (T_->size() > 1 && ((*T_)[1].tipo == Tipo::Simbolo && (*T_)[1].texto == ":")) desde = (*T_)[1].fin;
        std::string t = completo.substr(std::min(desde, completo.size()));
        size_t a = t.find_first_not_of(" \t");
        t = (a == std::string::npos) ? "" : t.substr(a);
        if (prog_.titulo.empty()) prog_.titulo = t;
        else avisar(ln_->numero, "El título ya estaba definido; se ignora este.");
    }

    // ------------------------------------------------------------------ distribuidor
    void frase(const LineaFuente& ln, const std::vector<Token>& toks, std::vector<Nodo>& out, EstadoSi& st,
               bool enLinea) {
        ProfGuard pg(profFrase_);
        if (profFrase_ > 100) falla("Hay demasiadas frases anidadas en una misma línea.");
        if (toks.empty()) return;
        Cursor g(*this);
        T_ = &toks;
        p_ = 0;
        ln_ = &ln;
        stopY_ = stopO_ = false;
        sujeto_ = nullptr;
        despachar(ln, out, st, enLinea);
    }

    void despachar(const LineaFuente& ln, std::vector<Nodo>& out, EstadoSi& st, bool enLinea) {
        const Token* t0 = tk();
        if (!t0) return;
        if (t0->tipo == Tipo::Error) falla(t0->texto + ".");
        if (t0->tipo != Tipo::Palabra) {
            falla();
        }
        const std::string& k = t0->clave;

        // familia Si / Si no (mantiene el estado de la cadena)
        if (esSinoAhora()) {
            hSino(ln, out, st, enLinea);
            return;
        }
        if (k == "si") {
            Nodo n = parseSi(ln, enLinea);
            out.push_back(std::move(n));
            st.idx = static_cast<int>(out.size()) - 1;
            st.prof = 0;
            return;
        }
        st.idx = -1;

        if (k == "algoritmo" || (k == "programa" && sim(":", 1))) { hTitulo(); return; }
        if (enConjunto(k, {"leer", "pedir", "preguntar", "solicitar", "ingresar", "capturar"})) { hLeer(out); return; }
        if (enConjunto(k, {"mostrar", "escribir", "imprimir", "decir", "visualizar"})) { hMostrar(out); return; }

        if (k == "poner" || k == "establecer" || k == "inicializar" || k == "fijar") {
            if (k == "poner" && pal("en", 1) && hayElementoAdelante(1)) { ++p_; hElementoAsignar(out); return; }
            hPoner(out, k == "poner" ? "Poner" : k == "establecer" ? "Establecer" : k == "inicializar" ? "Inicializar" : "Fijar");
            return;
        }
        if (k == "definir" || k == "crear" || k == "declarar") {
            if (pal("funcion", 1) || pal("procedimiento", 1)) { hFuncion(ln, enLinea); return; }
            if (pal("lista", 1) || ((pal("la", 1) || pal("una", 1) || pal("nueva", 1)) && (pal("lista", 2) || pal("nueva", 2)))) {
                hCrearLista(out);
                return;
            }
            if (k == "definir") { hPoner(out, "Definir"); return; }
            falla();
        }
        if (k == "funcion" || k == "procedimiento") { hFuncion(ln, enLinea); return; }
        if (k == "guardar") { hValorYVariable(out, {"en", "como", "a"}, "Guardar", nullptr); return; }
        if (k == "asignar") { hAsignar(out); return; }
        if (k == "calcular") { hCalcular(out); return; }
        if (k == "sumar") { hValorYVariable(out, {"a", "en"}, "Sumar", "+"); return; }
        if (k == "acumular") { hValorYVariable(out, {"en", "a"}, "Acumular", "+"); return; }
        if (k == "restar") { hValorYVariable(out, {"de", "a"}, "Restar", "-"); return; }
        if (k == "multiplicar") { hVariableYValor(out, {"por", "con"}, "Multiplicar", "*"); return; }
        if (k == "dividir") { hVariableYValor(out, {"entre", "por", "en"}, "Dividir", "/"); return; }
        if (k == "elevar") { hVariableYValor(out, {"a", "al"}, "Elevar", "^"); return; }
        if (k == "incrementar" || k == "aumentar") { hIncremento(out, k == "aumentar" ? "Aumentar" : "Incrementar", "+"); return; }
        if (k == "disminuir" || k == "decrementar" || k == "reducir") {
            hIncremento(out, k == "disminuir" ? "Disminuir" : k == "reducir" ? "Reducir" : "Decrementar", "-");
            return;
        }
        if (k == "duplicar" || k == "triplicar") {
            ++p_;
            const std::string x = leerVariable();
            finalizar();
            out.push_back(asignar(x, eBin("*", eVar(x), eNum(k == "duplicar" ? 2 : 3))));
            return;
        }
        if (k == "cambiar" || k == "reemplazar" || k == "modificar" || k == "actualizar") {
            ++p_;
            if (hayElementoAdelante()) {
                hElementoAsignar(out);
                return;
            }
            const std::string x = leerVariable();
            if (!(tomaPal("por") || tomaPal("a") || tomaPal("con") || tomaPal("en"))) falla();
            ExprPtr v = parseExpr();
            finalizar();
            out.push_back(asignar(x, v));
            return;
        }
        if (k == "segun" || (k == "dependiendo" && pal("de", 1)) || hayFrase({"en", "caso", "de"})) {
            hSegun(ln, out, enLinea);
            return;
        }
        if (k == "mientras") { hMientras(ln, out, enLinea); return; }
        if (k == "para") { hPara(ln, out, enLinea); return; }
        if (k == "repetir") { hRepetir(ln, out, enLinea); return; }
        if (k == "hacer") {
            ++p_;
            Nodo n = nodo(Clase::RepetirVeces);
            n.exprs.push_back(parseExpr());
            if (!(tomaPal("veces") || tomaPal("vez"))) falla();
            if (cierreDeCabecera(n.cuerpo, enLinea)) abrirBloque(ln, n.cuerpo, "Hacer");
            out.push_back(std::move(n));
            return;
        }
        if (k == "hasta")
            falla("«Hasta que» solo se usa al final de un bloque «Repetir:», con la misma sangría que «Repetir:».");
        if (k == "terminar" || k == "detener" || k == "parar" || k == "finalizar" || k == "acabar") { hDetener(out); return; }
        if (k == "salir") {
            if (pal("del", 1) && (pal("programa", 2) || pal("algoritmo", 2))) { hDetener(out); return; }
            falla("«Salir del bucle» todavía no existe en Alglen. Usa una condición en «Mientras» o «Repetir … Hasta que».");
        }
        if (k == "agregar" || k == "anadir" || k == "insertar" || k == "meter") { hAgregar(out); return; }
        if (k == "quitar" || k == "eliminar" || k == "borrar" || k == "remover") { hQuitar(out); return; }
        if (k == "invertir" || k == "revertir") { hInvertir(out); return; }
        if (k == "devolver" || k == "retornar" || k == "regresar") { hDevolver(out); return; }
        if (k == "llamar" || k == "invocar" || k == "ejecutar") { hLlamar(out); return; }

        // x[i] = v
        if (sim("[", 1)) {
            const std::string lista = nombreVar(*tk());
            p_ += 2;
            ExprPtr idx = parseExpr();
            if (!tomaSim("]")) falla("Falta cerrar el corchete «]».");
            if (!(tomaSim("=") || tomaSim("<-") || tomaPal("vale"))) falla();
            ExprPtr v = parseExpr();
            finalizar();
            Nodo n = nodo(Clase::AsignarElemento);
            n.nombre = lista;
            n.exprs = {idx, v};
            out.push_back(std::move(n));
            return;
        }
        // X vale V
        if (esAsignacionDirecta()) { hAsignacionDirecta(out); return; }
        falla();
    }

    void reportar(const LineaFuente& ln, const ErrorParse& e) {
        Diagnostico d;
        d.linea = ln.numero;
        d.mensaje = e.msg.empty() ? "No entiendo la frase: «" + ln.texto + "»" : e.msg;
        if (nErrSug_ < 20) {
            ++nErrSug_;
            d.sugerencia = sugerir(ln.texto);
        }
        d.esError = true;
        diag_.push_back(d);
    }

    std::vector<Nodo> parseBloque(int padre) {
        std::vector<Nodo> out;
        ProfGuard pg(profBloque_);
        if (profBloque_ > 100) {
            if (idx_ < L_.size()) {
                Diagnostico d;
                d.linea = L_[idx_].numero;
                d.mensaje = "Hay demasiados bloques dentro de otros bloques.";
                diag_.push_back(d);
            }
            while (idx_ < L_.size() && L_[idx_].sangria > padre) ++idx_;
            return out;
        }
        EstadoSi st;
        int primera = -1;
        const int padreAnterior = blocPadre_;
        blocPadre_ = padre;
        while (idx_ < L_.size() && L_[idx_].sangria > padre) {
            const LineaFuente& ln = L_[idx_];
            const size_t mio = idx_;
            if (primera < 0) primera = ln.sangria;
            else if (ln.sangria > primera)
                avisar(ln.numero, "Esta línea tiene más sangría de la necesaria: no hay ningún bloque arriba que la use.");
            try {
                blocPadre_ = padre;
                nOps_ = 0;
                frase(ln, ln.tokens, out, st, false);
                if (idx_ == mio) ++idx_;
            } catch (const ErrorParse& e) {
                reportar(ln, e);
                if (idx_ == mio) {
                    ++idx_;
                    saltarHijos(ln.sangria);
                }
                st.idx = -1;
            }
        }
        blocPadre_ = padreAnterior;
        return out;
    }
};

// ------------------------------------------------------------------------ sugerir
std::string normalizarFrase(const std::string& f) {
    std::string s = analisis::sinTildes(f);
    std::string r;
    bool esp = false;
    for (char c : s) {
        if (c == ' ' || c == '\t') { esp = true; continue; }
        if (esp && !r.empty()) r += ' ';
        esp = false;
        r += c;
    }
    while (!r.empty() && (r.back() == '.' || r.back() == ':' || r.back() == ' ')) r.pop_back();
    return r;
}

std::string primeraPalabra(const std::string& s) {
    size_t i = 0;
    while (i < s.size() && s[i] != ' ' && s[i] != ':' && s[i] != ',') ++i;
    return s.substr(0, i);
}

}  // namespace

Programa parsear(const std::string& fuente, std::vector<Diagnostico>& diag) {
    try {
        std::vector<analisis::LineaFuente> lineas = analisis::dividirLineas(fuente);
        Analizador a(std::move(lineas), diag);
        return a.ejecutar();
    } catch (...) {
        Diagnostico d;
        d.mensaje = "Ocurrió un problema inesperado al analizar el programa.";
        try {
            diag.push_back(d);
        } catch (...) {
        }
        return Programa();
    }
}

std::string sugerir(const std::string& frase) {
    try {
        // Solo se compara el principio de la frase: la distancia de edicion es cuadratica.
        std::string f = normalizarFrase(frase.size() > 600 ? frase.substr(0, 600) : frase);
        if (f.size() > 120) f.resize(120);
        if (f.empty()) return "";
        const std::string fw = primeraPalabra(f);
        const auto& cat = catalogo();

        int mejor = -1, mejorD = 1 << 30;
        // 1) misma primera palabra
        for (size_t i = 0; i < cat.size(); ++i) {
            const std::string e = normalizarFrase(cat[i].ejemplo);
            if (primeraPalabra(e) != fw) continue;
            int d = analisis::distanciaEdicion(f, e);
            if (d < mejorD) { mejorD = d; mejor = static_cast<int>(i); }
        }
        if (mejor >= 0) return cat[static_cast<size_t>(mejor)].ejemplo;

        // 2) primera palabra con una errata
        int mejorFw = 1 << 30;
        const int tolerancia = fw.size() >= 6 ? 2 : (fw.size() >= 3 ? 1 : 0);
        for (size_t i = 0; i < cat.size(); ++i) {
            const std::string e = normalizarFrase(cat[i].ejemplo);
            int dw = analisis::distanciaEdicion(fw, primeraPalabra(e));
            if (dw > tolerancia) continue;
            int d = analisis::distanciaEdicion(f, e);
            if (dw < mejorFw || (dw == mejorFw && d < mejorD)) { mejorFw = dw; mejorD = d; mejor = static_cast<int>(i); }
        }
        if (mejor >= 0) return cat[static_cast<size_t>(mejor)].ejemplo;

        // 3) parecido global
        mejorD = 1 << 30;
        for (size_t i = 0; i < cat.size(); ++i) {
            const std::string e = normalizarFrase(cat[i].ejemplo);
            int d = analisis::distanciaEdicion(f, e);
            size_t mx = std::max(f.size(), e.size());
            if (mx == 0) continue;
            if (d * 100 / static_cast<int>(mx) > 40) continue;
            if (d < mejorD) { mejorD = d; mejor = static_cast<int>(i); }
        }
        if (mejor >= 0) return cat[static_cast<size_t>(mejor)].ejemplo;
    } catch (...) {
    }
    return "";
}

}  // namespace alglen
