#include "lexer.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <locale>
#include <sstream>

namespace alglen {
namespace analisis {

namespace {

int decodificar(const std::string& s, size_t i, uint32_t& cp) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) { cp = c; return 1; }
    int n = 0;
    if ((c & 0xE0) == 0xC0) { n = 2; cp = c & 0x1F; }
    else if ((c & 0xF0) == 0xE0) { n = 3; cp = c & 0x0F; }
    else if ((c & 0xF8) == 0xF0) { n = 4; cp = c & 0x07; }
    else { cp = 0xFFFD; return 1; }
    if (i + static_cast<size_t>(n) > s.size()) { cp = 0xFFFD; return 1; }
    for (int k = 1; k < n; ++k) {
        unsigned char d = static_cast<unsigned char>(s[i + k]);
        if ((d & 0xC0) != 0x80) { cp = 0xFFFD; return 1; }
        cp = (cp << 6) | (d & 0x3F);
    }
    return n;
}

void codificar(uint32_t cp, std::string& out) {
    if (cp < 0x80) out += static_cast<char>(cp);
    else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

uint32_t minuscula(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) return cp + 32;
    return cp;
}

uint32_t sinTilde(uint32_t cp) {
    switch (cp) {
        case 0xE0: case 0xE1: case 0xE2: case 0xE3: case 0xE4: case 0xE5: return 'a';
        case 0xE8: case 0xE9: case 0xEA: case 0xEB: return 'e';
        case 0xEC: case 0xED: case 0xEE: case 0xEF: return 'i';
        case 0xF2: case 0xF3: case 0xF4: case 0xF5: case 0xF6: return 'o';
        case 0xF9: case 0xFA: case 0xFB: case 0xFC: return 'u';
        case 0xF1: return 'n';
        case 0xE7: return 'c';
        default: return cp;
    }
}

bool esEspacio(uint32_t cp) {
    return cp == ' ' || cp == '\t' || cp == 0xA0 || (cp >= 0x2000 && cp <= 0x200B) ||
           cp == 0x202F || cp == 0x205F || cp == 0x3000 || cp == 0xFEFF;
}

bool esLetra(uint32_t cp) {
    if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || cp == '_') return true;
    if (cp < 0xC0 || cp == 0xD7 || cp == 0xF7 || cp == 0xFFFD) return false;
    if (cp >= 0x2000 && cp <= 0x2BFF) return false;
    if (cp >= 0x3000 && cp <= 0x303F) return false;
    if (cp >= 0xFE00 && cp <= 0xFE0F) return false;
    if (cp >= 0x1F000) return false;
    return true;
}

bool esDigito(uint32_t cp) { return cp >= '0' && cp <= '9'; }

double leerDecimal(const std::string& s) {
    std::istringstream iss(s);
    iss.imbue(std::locale::classic());
    double d = 0;
    iss >> d;
    return d;
}

Token simbolo(const std::string& s, int ini, int fin) {
    Token t;
    t.tipo = Token::Tipo::Simbolo;
    t.texto = s;
    t.clave = s;
    t.ini = ini;
    t.fin = fin;
    return t;
}

Token error(const std::string& msg, int ini, int fin) {
    Token t;
    t.tipo = Token::Tipo::Error;
    t.texto = msg;
    t.ini = ini;
    t.fin = fin;
    return t;
}

// Divide una linea ya sin sangria. finUtil = donde empieza el comentario (o el final).
std::vector<Token> tokenizar(const std::string& s) {
    std::vector<Token> res;
    const size_t n = s.size();
    size_t i = 0;
    while (i < n) {
        uint32_t cp = 0;
        int len = decodificar(s, i, cp);
        const int ini = static_cast<int>(i);
        if (esEspacio(cp)) { i += len; continue; }
        if (cp == '/' && i + 1 < n && s[i + 1] == '/') break;  // comentario

        // cadenas
        bool abre = (cp == '"' || cp == 0x201C || cp == 0xAB || cp == 0x201E);
        if (cp == '\'') {
            bool prevLetra = false;
            if (i > 0) {
                unsigned char pc = static_cast<unsigned char>(s[i - 1]);
                prevLetra = (pc >= 0x80) || std::isalnum(pc);
            }
            abre = !prevLetra;
        }
        if (abre) {
            std::string contenido;
            size_t j = i + len;
            bool cerrada = false;
            while (j < n) {
                uint32_t c2 = 0;
                int l2 = decodificar(s, j, c2);
                bool cierra = false;
                if (cp == '"' || cp == 0x201E) cierra = (c2 == '"' || c2 == 0x201D || c2 == 0x201C);
                else if (cp == 0x201C) cierra = (c2 == 0x201D || c2 == '"');
                else if (cp == 0xAB) cierra = (c2 == 0xBB);
                else cierra = (c2 == '\'');
                if (cierra) { j += l2; cerrada = true; break; }
                if (c2 == '\\' && j + 1 < n) {
                    char e = s[j + 1];
                    if (e == '"' || e == '\\' || e == '\'') { contenido += e; j += 2; continue; }
                    if (e == 'n') { contenido += '\n'; j += 2; continue; }
                    if (e == 't') { contenido += '\t'; j += 2; continue; }
                }
                contenido.append(s, j, l2);
                j += l2;
            }
            if (!cerrada) {
                res.push_back(error("Falta cerrar las comillas del texto", ini, static_cast<int>(n)));
                i = n;
                break;
            }
            Token t;
            t.tipo = Token::Tipo::Cadena;
            t.texto = contenido;
            t.ini = ini;
            t.fin = static_cast<int>(j);
            res.push_back(t);
            i = j;
            continue;
        }

        // numeros
        if (esDigito(cp)) {
            size_t j = i;
            while (j < n && esDigito(static_cast<unsigned char>(s[j]))) ++j;
            if (j + 1 < n && s[j] == '.' && esDigito(static_cast<unsigned char>(s[j + 1]))) {
                ++j;
                while (j < n && esDigito(static_cast<unsigned char>(s[j]))) ++j;
            }
            Token t;
            t.tipo = Token::Tipo::Numero;
            t.texto = s.substr(i, j - i);
            t.num = leerDecimal(t.texto);
            t.ini = ini;
            t.fin = static_cast<int>(j);
            res.push_back(t);
            i = j;
            continue;
        }

        // palabras
        if (esLetra(cp)) {
            size_t j = i;
            while (j < n) {
                uint32_t c2 = 0;
                int l2 = decodificar(s, j, c2);
                if (esLetra(c2) || esDigito(c2)) j += l2; else break;
            }
            Token t;
            t.tipo = Token::Tipo::Palabra;
            t.texto = s.substr(i, j - i);
            t.clave = sinTildes(t.texto);
            t.ini = ini;
            t.fin = static_cast<int>(j);
            res.push_back(t);
            i = j;
            continue;
        }

        // simbolos
        const char c1 = (i + 1 < n) ? s[i + 1] : '\0';
        int usado = len;
        std::string sim;
        switch (cp) {
            case '+': sim = "+"; break;
            case '-': sim = "-"; break;
            case 0x2212: case 0x2013: case 0x2014: sim = "-"; break;
            case '*':
                if (c1 == '*') { sim = "^"; usado = 2; } else sim = "*";
                break;
            case 0xD7: sim = "*"; break;
            case '/': sim = "/"; break;
            case 0xF7: sim = "/"; break;
            case '%': sim = "%"; break;
            case '^': sim = "^"; break;
            case '(': sim = "("; break;
            case ')': sim = ")"; break;
            case '[': sim = "["; break;
            case ']': sim = "]"; break;
            case ',': sim = ","; break;
            case ';': sim = ";"; break;
            case '.': sim = "."; break;
            case '&': sim = "&"; break;
            case ':':
                if (c1 == '=') { sim = "<-"; usado = 2; } else sim = ":";
                break;
            case '=':
                if (c1 == '=') { sim = "=="; usado = 2; } else sim = "=";
                break;
            case '!':
                if (c1 == '=') { sim = "!="; usado = 2; } else sim = "";
                break;
            case '<':
                if (c1 == '=') { sim = "<="; usado = 2; }
                else if (c1 == '>') { sim = "!="; usado = 2; }
                else if (c1 == '-') { sim = "<-"; usado = 2; }
                else sim = "<";
                break;
            case '>':
                if (c1 == '=') { sim = ">="; usado = 2; } else sim = ">";
                break;
            case 0x2260: sim = "!="; break;
            case 0x2264: sim = "<="; break;
            case 0x2265: sim = ">="; break;
            case '?': case 0xBF: case 0xA1: sim = ""; break;  // signos de pregunta/exclamacion: se ignoran
            default: break;
        }
        if (sim.empty() && (cp == '!' || cp == '?' || cp == 0xBF || cp == 0xA1)) {
            i += usado;
            continue;
        }
        if (sim.empty()) {
            std::string c;
            c.append(s, i, len);
            res.push_back(error("Carácter no reconocido: " + c, ini, ini + len));
            i += len;
            continue;
        }
        res.push_back(simbolo(sim, ini, ini + usado));
        i += usado;
    }
    return res;
}

}  // namespace

std::string aMinusculas(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        uint32_t cp = 0;
        int len = decodificar(s, i, cp);
        if (cp == 0xFFFD) { out.append(s, i, len); }
        else codificar(minuscula(cp), out);
        i += len;
    }
    return out;
}

std::string sinTildes(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    size_t i = 0;
    while (i < s.size()) {
        uint32_t cp = 0;
        int len = decodificar(s, i, cp);
        if (cp == 0xFFFD) { out.append(s, i, len); }
        else codificar(sinTilde(minuscula(cp)), out);
        i += len;
    }
    return out;
}

int distanciaEdicion(const std::string& a, const std::string& b) {
    const size_t n = a.size(), m = b.size();
    std::vector<int> prev(m + 1), cur(m + 1);
    for (size_t j = 0; j <= m; ++j) prev[j] = static_cast<int>(j);
    for (size_t i = 1; i <= n; ++i) {
        cur[0] = static_cast<int>(i);
        for (size_t j = 1; j <= m; ++j) {
            int sust = prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1);
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, sust});
        }
        std::swap(prev, cur);
    }
    return prev[m];
}

std::vector<LineaFuente> dividirLineas(const std::string& fuente) {
    std::vector<LineaFuente> res;
    size_t i = 0;
    if (fuente.size() >= 3 && static_cast<unsigned char>(fuente[0]) == 0xEF &&
        static_cast<unsigned char>(fuente[1]) == 0xBB && static_cast<unsigned char>(fuente[2]) == 0xBF)
        i = 3;
    int numero = 0;
    const size_t n = fuente.size();
    while (i <= n) {
        size_t j = i;
        while (j < n && fuente[j] != '\n' && fuente[j] != '\r') ++j;
        ++numero;
        std::string linea = fuente.substr(i, j - i);
        // salto de linea: \r\n, \n o \r suelto
        if (j < n) {
            if (fuente[j] == '\r' && j + 1 < n && fuente[j + 1] == '\n') j += 2; else j += 1;
        } else {
            j = n + 1;
        }
        i = j;

        // sangria
        size_t k = 0;
        int sangria = 0;
        while (k < linea.size()) {
            unsigned char c = static_cast<unsigned char>(linea[k]);
            if (c == ' ') { ++sangria; ++k; }
            else if (c == '\t') { sangria += 4; ++k; }
            else if (c == 0xC2 && k + 1 < linea.size() && static_cast<unsigned char>(linea[k + 1]) == 0xA0) { ++sangria; k += 2; }
            else if (c == 0x0C || c == 0x0B) { ++k; }
            else break;
        }
        std::string resto = linea.substr(k);
        std::vector<Token> toks = tokenizar(resto);
        while (!toks.empty() && toks.back().tipo == Token::Tipo::Simbolo &&
               (toks.back().texto == "." || toks.back().texto == ";"))
            toks.pop_back();
        if (toks.empty()) continue;
        LineaFuente lf;
        lf.numero = numero;
        lf.sangria = sangria;
        lf.texto = resto.substr(0, static_cast<size_t>(toks.back().fin));
        lf.tokens = std::move(toks);
        res.push_back(std::move(lf));
    }
    return res;
}

}  // namespace analisis
}  // namespace alglen
