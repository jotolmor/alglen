// Alglen - edicion estructural del texto fuente (ver edicion.h)
#include "edicion.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "lexer.h"

namespace alglen {
namespace {

using analisis::Token;
using Tipo = Token::Tipo;
using Toks = std::vector<Token>;

// ------------------------------------------------------------------ reconocimiento de cabeceras
bool pal(const Toks& t, size_t k, const char* c) { return k < t.size() && t[k].tipo == Tipo::Palabra && t[k].clave == c; }
bool sim(const Toks& t, size_t k, const char* s) { return k < t.size() && t[k].tipo == Tipo::Simbolo && t[k].texto == s; }
bool frase(const Toks& t, std::initializer_list<const char*> w) {
    size_t k = 0;
    for (const char* c : w) {
        if (!pal(t, k, c)) return false;
        ++k;
    }
    return true;
}

// Cuantos tokens ocupa el comienzo de un "Si no" (0 = la linea no es un "Si no"). Igual que Analizador::esSinoAhora.
int prefijoSino(const Toks& t) {
    if (pal(t, 0, "si") && pal(t, 1, "no")) {
        if (t.size() == 2) return 2;
        return (sim(t, 2, ",") || sim(t, 2, ":") || pal(t, 2, "entonces") || pal(t, 2, "si")) ? 2 : 0;
    }
    if (pal(t, 0, "sino")) return 1;
    if (frase(t, {"en", "cualquier", "otro", "caso"})) return 4;
    if (frase(t, {"de", "lo", "contrario"}) || frase(t, {"en", "caso", "contrario"}) || frase(t, {"en", "otro", "caso"})) return 3;
    if (frase(t, {"caso", "contrario"})) return 2;
    return 0;
}
bool esSino(const Toks& t) { return prefijoSino(t) > 0; }
bool esSinoSi(const Toks& t) {
    size_t k = static_cast<size_t>(prefijoSino(t));
    if (k == 0) return false;
    if (sim(t, k, ",")) ++k;
    return pal(t, k, "si");
}
bool esSi(const Toks& t) { return pal(t, 0, "si") && !esSino(t); }
bool esSegun(const Toks& t) {
    return pal(t, 0, "segun") || (pal(t, 0, "dependiendo") && pal(t, 1, "de")) || frase(t, {"en", "caso", "de"});
}
bool esHasta(const Toks& t) { return pal(t, 0, "hasta"); }
bool esRepetirBloque(const Toks& t) { return pal(t, 0, "repetir") && (t.size() == 1 || (t.size() == 2 && sim(t, 1, ":"))); }
bool esTitulo(const Toks& t) { return pal(t, 0, "algoritmo") || (pal(t, 0, "programa") && sim(t, 1, ":")); }
bool esFuncion(const Toks& t) {
    if (pal(t, 0, "funcion") || pal(t, 0, "procedimiento")) return true;
    return (pal(t, 0, "definir") || pal(t, 0, "crear") || pal(t, 0, "declarar")) && (pal(t, 1, "funcion") || pal(t, 1, "procedimiento"));
}
bool terminaEnDosPuntos(const Toks& t) { return !t.empty() && t.back().tipo == Tipo::Simbolo && t.back().texto == ":"; }

bool esCaracterSangria(const std::string& s, size_t k, size_t& largo) {
    unsigned char c = static_cast<unsigned char>(s[k]);
    if (c == ' ' || c == '\t' || c == 0x0C || c == 0x0B) { largo = 1; return true; }
    if (c == 0xC2 && k + 1 < s.size() && static_cast<unsigned char>(s[k + 1]) == 0xA0) { largo = 2; return true; }
    return false;
}

// ------------------------------------------------------------------ el documento por lineas
struct Unidad {
    int ini = 0, fin = 0;   // indices de linea (0-based) inclusive
};

struct Doc {
    bool bom = false;
    std::vector<std::string> txt, eol;     // contenido y terminador de cada linea (el terminador pertenece a la POSICION)
    bool eolFinal = false;
    std::string estilo = "\n";
    struct Info {
        bool util = false;
        int sangria = 0;
        size_t ws = 0;          // bytes de sangria
        size_t finCuerpo = 0;   // bytes hasta el final de la frase (sin punto final ni comentario)
        Toks tk;
    };
    std::vector<Info> inf;
    std::vector<int> padre;

    explicit Doc(const std::string& t) {
        size_t i = 0;
        const size_t n = t.size();
        if (n >= 3 && static_cast<unsigned char>(t[0]) == 0xEF && static_cast<unsigned char>(t[1]) == 0xBB &&
            static_cast<unsigned char>(t[2]) == 0xBF) {
            bom = true;
            i = 3;
        }
        bool estiloFijado = false;
        while (i < n) {
            size_t j = i;
            while (j < n && t[j] != '\n' && t[j] != '\r') ++j;
            std::string linea = t.substr(i, j - i), e;
            if (j < n) {
                if (t[j] == '\r' && j + 1 < n && t[j + 1] == '\n') { e = "\r\n"; j += 2; }
                else { e = std::string(1, t[j]); ++j; }
                if (!estiloFijado) { estilo = e; estiloFijado = true; }
            }
            txt.push_back(linea);
            eol.push_back(e);
            i = j;
        }
        eolFinal = !eol.empty() && !eol.back().empty();
        analizar(t);
    }

    int n() const { return static_cast<int>(txt.size()); }

    void analizar(const std::string& original) {
        inf.assign(txt.size(), Info());
        for (size_t i = 0; i < txt.size(); ++i) {
            size_t k = 0, l = 0;
            while (k < txt[i].size() && esCaracterSangria(txt[i], k, l)) k += l;
            inf[i].ws = k;
        }
        for (analisis::LineaFuente& lf : analisis::dividirLineas(original)) {
            const size_t i = static_cast<size_t>(lf.numero - 1);
            if (i >= txt.size()) continue;
            inf[i].util = true;
            inf[i].sangria = lf.sangria;
            inf[i].finCuerpo = inf[i].ws + lf.texto.size();
            inf[i].tk = std::move(lf.tokens);
        }
        padre.assign(txt.size(), -1);
        std::vector<int> pila;
        for (int i = 0; i < n(); ++i) {
            if (!inf[static_cast<size_t>(i)].util) continue;
            while (!pila.empty() && inf[static_cast<size_t>(pila.back())].sangria >= inf[static_cast<size_t>(i)].sangria) pila.pop_back();
            padre[static_cast<size_t>(i)] = pila.empty() ? -1 : pila.back();
            pila.push_back(i);
        }
    }

    bool ok(int i) const { return i >= 0 && i < n(); }
    bool util(int i) const { return ok(i) && inf[static_cast<size_t>(i)].util; }
    const Info& I(int i) const { return inf[static_cast<size_t>(i)]; }
    int sang(int i) const { return I(i).sangria; }
    std::string wsRaw(int i) const { return txt[static_cast<size_t>(i)].substr(0, I(i).ws); }

    int sig(int i) const {
        for (int j = i + 1; j < n(); ++j)
            if (util(j)) return j;
        return -1;
    }

    // Ultima linea util del bloque hijo de i (i misma si no tiene hijos).
    int finBloque(int i) const {
        int e = i;
        for (int j = i + 1; j < n(); ++j) {
            if (!util(j)) continue;
            if (sang(j) > sang(i)) e = j;
            else break;
        }
        return e;
    }

    bool tieneHijos(int i) const {
        int s = sig(i);
        return s >= 0 && sang(s) > sang(i);
    }

    bool esCabecera(int i) const { return util(i) && (terminaEnDosPuntos(I(i).tk) || tieneHijos(i)); }

    bool enSegun(int i) const {
        int p = padre[static_cast<size_t>(i)];
        return p >= 0 && esSegun(I(p).tk);
    }

    ClaseCabecera clase(int i) const {
        if (!util(i)) return ClaseCabecera::Ninguna;
        const Toks& t = I(i).tk;
        if (enSegun(i)) return ClaseCabecera::CasoSegun;
        if (esTitulo(t)) return ClaseCabecera::Titulo;
        if (esSino(t)) return ClaseCabecera::SiNo;
        if (esSi(t)) return ClaseCabecera::Si;
        if (esSegun(t)) return ClaseCabecera::Segun;
        if (esRepetirBloque(t) || (pal(t, 0, "repetir") && pal(t, 1, "hasta"))) return ClaseCabecera::RepetirHasta;
        if (pal(t, 0, "mientras") || pal(t, 0, "para") || pal(t, 0, "repetir") || pal(t, 0, "hacer")) return ClaseCabecera::Bucle;
        if (esFuncion(t)) return ClaseCabecera::Funcion;
        return ClaseCabecera::Ninguna;
    }

    // Una sentencia completa cuya cabeza es la linea i.
    Unidad unidad(int i) const {
        Unidad u{i, finBloque(i)};
        const Toks& t = I(i).tk;
        if (!enSegun(i) && esSi(t)) {
            for (;;) {
                int nx = sig(u.fin);
                if (nx < 0 || sang(nx) != sang(i) || !esSino(I(nx).tk)) break;
                u.fin = finBloque(nx);
                if (!esSinoSi(I(nx).tk)) break;
            }
        } else if (esRepetirBloque(t)) {
            int nx = sig(u.fin);
            if (nx >= 0 && sang(nx) == sang(i) && esHasta(I(nx).tk)) u.fin = nx;
        }
        return u;
    }

    // "Hasta que" -> su "Repetir:"; en el resto la propia linea.
    int resolver(int i) const {
        if (!util(i) || !esHasta(I(i).tk)) return i;
        for (int j = i - 1; j >= 0; --j) {
            if (!util(j)) continue;
            if (sang(j) < sang(i)) break;
            if (sang(j) == sang(i) && esRepetirBloque(I(j).tk) && unidad(j).fin == i) return j;
        }
        return i;
    }

    bool esMiembro(int i) const { return util(i) && esSino(I(i).tk) && !enSegun(i); }

    std::vector<Unidad> hermanas(int i) const {
        std::vector<Unidad> v;
        int p = padre[static_cast<size_t>(i)];
        int j = -1;
        if (p < 0) {
            for (int k = 0; k < n(); ++k)
                if (util(k)) { j = k; break; }
        } else {
            j = sig(p);
        }
        while (j >= 0 && (p < 0 || sang(j) > sang(p))) {
            Unidad u = unidad(j);
            v.push_back(u);
            j = sig(u.fin);
        }
        return v;
    }

    // Cadena Si abierta: se puede anadir otro "Si no" a continuacion.
    bool cadenaAbierta(int i) const {
        if (!util(i) || !esSi(I(i).tk) || enSegun(i)) return false;
        int fin = finBloque(i);
        for (;;) {
            int nx = sig(fin);
            if (nx < 0 || sang(nx) != sang(i) || !esSino(I(nx).tk)) return true;
            fin = finBloque(nx);
            if (!esSinoSi(I(nx).tk)) return false;
        }
    }

    bool hayDefectoEnSegun(int p) const {   // p = linea del Segun
        int j = sig(p);
        while (j >= 0 && sang(j) > sang(p)) {
            if (padre[static_cast<size_t>(j)] == p) {
                const Toks& t = I(j).tk;
                if (frase(t, {"en", "otro", "caso"}) || frase(t, {"en", "cualquier", "otro", "caso"}) ||
                    frase(t, {"de", "lo", "contrario"}) || frase(t, {"en", "caso", "contrario"}) ||
                    frase(t, {"por", "defecto"}) || frase(t, {"otro", "caso"}) || esSino(t) || pal(t, 0, "otros") || pal(t, 0, "defecto"))
                    return true;
            }
            j = sig(j);
        }
        return false;
    }

    // Unidad de sangria del documento (para lineas nuevas sin hermanas): la primera diferencia que se encuentre.
    std::string unidadSangria() const {
        int prev = -1;
        for (int i = 0; i < n(); ++i) {
            if (!util(i)) continue;
            if (prev >= 0 && sang(i) > sang(prev)) {
                std::string a = wsRaw(prev), b = wsRaw(i);
                if (b.size() > a.size() && b.compare(0, a.size(), a) == 0) return b.substr(a.size());
            }
            prev = i;
        }
        return "    ";
    }

    std::string construir() const {
        std::string r;
        if (bom) r = "\xEF\xBB\xBF";
        for (size_t i = 0; i < txt.size(); ++i) {
            r += txt[i];
            r += eol[i];
        }
        return r;
    }
};

// Edit minimo (sin cortar caracteres UTF-8 a la mitad).
Edit diferencia(const std::string& a, const std::string& b) {
    size_t pre = 0;
    const size_t m = std::min(a.size(), b.size());
    while (pre < m && a[pre] == b[pre]) ++pre;
    auto continuacion = [](unsigned char c) { return (c & 0xC0) == 0x80; };
    while (pre > 0 && ((pre < a.size() && continuacion(static_cast<unsigned char>(a[pre]))) ||
                       (pre < b.size() && continuacion(static_cast<unsigned char>(b[pre])))))
        --pre;
    size_t suf = 0;
    while (suf < m - pre && a[a.size() - 1 - suf] == b[b.size() - 1 - suf]) ++suf;
    for (;;) {
        bool corta = false;
        if (suf > 0) {
            const size_t ia = a.size() - suf, ib = b.size() - suf;
            if (continuacion(static_cast<unsigned char>(a[ia])) || continuacion(static_cast<unsigned char>(b[ib]))) corta = true;
        }
        if (!corta) break;
        --suf;
    }
    Edit e;
    e.inicio = pre;
    e.borrados = a.size() - pre - suf;
    e.nuevo = b.substr(pre, b.size() - pre - suf);
    return e;
}

ResultadoEdicion fallo(const std::string& m) {
    ResultadoEdicion r;
    r.error = m;
    return r;
}

ResultadoEdicion exito(const std::string& original, const Doc& d, int sel, int desde, int hasta) {
    ResultadoEdicion r;
    r.ok = true;
    r.texto = d.construir();
    r.edit = diferencia(original, r.texto);
    r.lineaSeleccion = sel;
    r.lineaDesde = desde;
    r.lineaHasta = hasta;
    return r;
}

std::string repetir(const std::string& s, int n) {
    std::string r;
    for (int i = 0; i < n; ++i) r += s;
    return r;
}

// Quita saltos de linea y espacios de los extremos.
std::string limpiarFrase(const std::string& s) {
    std::string r;
    for (char c : s) r += (c == '\n' || c == '\r') ? ' ' : c;
    size_t a = r.find_first_not_of(" \t");
    if (a == std::string::npos) return "";
    size_t b = r.find_last_not_of(" \t");
    return r.substr(a, b - a + 1);
}

}  // namespace

// ================================================================== consultas

RangoSentencia rangoSentencia(const std::string& texto, int linea) {
    RangoSentencia r;
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return r;
    const int h = d.resolver(i);
    r.valido = true;
    r.cabecera = h + 1;
    r.clase = d.clase(h);
    r.esCabecera = d.esCabecera(h);
    if (d.esMiembro(h)) {
        r.miembroDeCadena = true;
        r.desde = h + 1;
        r.hasta = d.finBloque(h) + 1;
        return r;
    }
    Unidad u = d.unidad(h);
    r.desde = u.ini + 1;
    r.hasta = u.fin + 1;
    if (r.clase == ClaseCabecera::Titulo) return r;
    std::vector<Unidad> hs = d.hermanas(h);
    for (size_t k = 0; k < hs.size(); ++k) {
        if (hs[k].ini != h) continue;
        if (k > 0) r.puedeSubir = d.clase(hs[k - 1].ini) != ClaseCabecera::Titulo;
        if (k + 1 < hs.size()) r.puedeBajar = d.clase(hs[k + 1].ini) != ClaseCabecera::Titulo;
    }
    return r;
}

bool esCabeceraDeBloque(const std::string& texto, int linea) {
    Doc d(texto);
    return d.esCabecera(linea - 1);
}

ClaseCabecera claseDeLinea(const std::string& texto, int linea) {
    Doc d(texto);
    return d.clase(linea - 1);
}

int lineaEditable(const std::string& texto, int linea) {
    Doc d(texto);
    int i = linea - 1;
    if (d.util(i) && esRepetirBloque(d.I(i).tk)) {
        int h = d.unidad(i).fin;
        if (h != i && d.util(h) && esHasta(d.I(h).tk)) return h + 1;
    }
    return linea;
}

std::string fraseDeLinea(const std::string& texto, int linea) {
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return "";
    const Doc::Info& f = d.I(i);
    std::string cuerpo = d.txt[static_cast<size_t>(i)].substr(f.ws, f.finCuerpo - f.ws);
    if (terminaEnDosPuntos(f.tk) && !cuerpo.empty() && cuerpo.back() == ':') {
        cuerpo.pop_back();
        while (!cuerpo.empty() && (cuerpo.back() == ' ' || cuerpo.back() == '\t')) cuerpo.pop_back();
    }
    return cuerpo;
}

// ================================================================== reemplazar frase

ResultadoEdicion reemplazarFrase(const std::string& texto, int linea, const std::string& nuevaFrase) {
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return fallo("Esa línea no tiene ninguna frase que editar.");
    std::string f = limpiarFrase(nuevaFrase);
    while (!f.empty() && (f.back() == '.' || f.back() == ';')) {
        f.pop_back();
        while (!f.empty() && (f.back() == ' ' || f.back() == '\t')) f.pop_back();
    }
    if (f.empty()) return fallo("La frase no puede estar vacía.");
    const Doc::Info& inf = d.I(i);
    const bool dosPuntos = terminaEnDosPuntos(inf.tk);
    if (dosPuntos && f.back() != ':') f += ':';
    std::string& l = d.txt[static_cast<size_t>(i)];
    l = l.substr(0, inf.ws) + f + l.substr(inf.finCuerpo);
    return exito(texto, d, linea, linea, linea);
}

// ================================================================== plantillas

std::vector<LineaNueva> lineasDePlantilla(const Plantilla& p) {
    const std::string hija = "Mostrar \"texto\".";
    std::vector<LineaNueva> r;
    r.push_back({0, p.ejemplo});
    if (p.id == "repetir_bloque") {
        r.push_back({1, hija});
        r.push_back({0, "Hasta que x >= 10"});
    } else if (p.id == "segun" || p.id == "segun_dependiendo") {
        r.push_back({1, "Si es 1:"});
        r.push_back({2, hija});
    } else if (p.patron.find("{bloque}") != std::string::npos) {
        r.push_back({1, hija});
    }
    return r;
}

namespace {

bool esFragmento(const std::string& id) { return id.compare(0, 5, "expr_") == 0; }
bool esCaso(const std::string& id) {
    return id == "segun_caso" || id == "cuando_caso" || id == "caso" || id == "segun_otro" || id == "por_defecto";
}
bool esSinoPlantilla(const std::string& id) {
    return id == "sino_linea" || id == "sino_bloque" || id == "sino_si" || id == "sino_palabra" || id == "de_lo_contrario" ||
           id == "en_caso_contrario";
}
bool esSinoOfrecida(const std::string& id) { return id == "sino_linea" || id == "sino_bloque" || id == "sino_si"; }

// Contexto de insercion: 0 normal, 1 dentro de un Segun (casos)
struct Contexto {
    bool casos = false;
    bool ofrecerSino = false;
    bool hayDefecto = false;
};

Contexto contextoDe(const Doc& d, int i, PosicionInsercion pos) {
    Contexto c;
    if (!d.util(i)) return c;
    if (pos == PosicionInsercion::Dentro) {
        if (esSegun(d.I(i).tk)) {
            c.casos = true;
            c.hayDefecto = d.hayDefectoEnSegun(i);
        }
    } else if (d.enSegun(i)) {
        c.casos = true;
        c.hayDefecto = d.hayDefectoEnSegun(d.padre[static_cast<size_t>(i)]);
    } else if (pos == PosicionInsercion::Despues && d.cadenaAbierta(i)) {
        c.ofrecerSino = true;
    }
    return c;
}

}  // namespace

std::string motivoNoInsertar(const std::string& texto, int linea, PosicionInsercion pos) {
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return "Esa línea no es una sentencia.";
    const Toks& t = d.I(i).tk;
    if (pos == PosicionInsercion::Dentro) {
        if (esHasta(t)) return "«Hasta que» cierra un bloque «Repetir:»: no se puede insertar dentro.";
        if (!d.esCabecera(i)) return "Esa frase no abre un bloque: no se puede insertar dentro.";
        return "";
    }
    if (esHasta(t) || d.esMiembro(i))
        return "Las líneas «Si no» y «Hasta que» forman parte de su bloque: inserta antes o después de la sentencia completa.";
    if (d.clase(i) == ClaseCabecera::Titulo && pos == PosicionInsercion::Antes)
        return "No se puede insertar antes del título del algoritmo.";
    return "";
}

std::vector<const Plantilla*> plantillasInsertables(const std::string& texto, int linea, PosicionInsercion pos) {
    std::vector<const Plantilla*> r;
    Doc d(texto);
    int i = linea - 1;
    Contexto c = contextoDe(d, i, pos);
    for (const Plantilla& p : catalogo()) {
        if (c.casos) {
            if (!esCaso(p.id)) continue;
            if ((p.id == "segun_otro" || p.id == "por_defecto") && (c.hayDefecto || p.id == "por_defecto")) continue;
            r.push_back(&p);
            continue;
        }
        if (esFragmento(p.id) || p.id == "comentario" || p.id == "algoritmo" || p.id == "hasta_que" || esCaso(p.id)) continue;
        if (esSinoPlantilla(p.id)) {
            if (c.ofrecerSino && esSinoOfrecida(p.id)) r.push_back(&p);
            continue;
        }
        r.push_back(&p);
    }
    return r;
}

// ================================================================== insertar

ResultadoEdicion insertarLineas(const std::string& texto, int linea, PosicionInsercion pos, const std::vector<LineaNueva>& nuevas) {
    if (nuevas.empty()) return fallo("No hay nada que insertar.");
    std::string motivo = motivoNoInsertar(texto, linea, pos);
    if (!motivo.empty()) return fallo(motivo);
    Doc d(texto);
    const int i = linea - 1;
    int k = 0;
    std::string base;
    const std::string unidad = d.unidadSangria();
    switch (pos) {
        case PosicionInsercion::Antes: {
            k = d.resolver(i);
            base = d.wsRaw(k);
            break;
        }
        case PosicionInsercion::Despues: {
            int h = d.resolver(i);
            k = d.unidad(h).fin + 1;
            base = d.wsRaw(h);
            break;
        }
        case PosicionInsercion::Dentro: {
            k = i + 1;
            if (d.tieneHijos(i)) base = d.wsRaw(d.sig(i));
            else base = d.wsRaw(i) + unidad;
            break;
        }
    }
    // Un salto de linea final que no existia: la ultima linea antigua pasa a tener terminador.
    std::vector<std::string> tx, eo;
    for (const LineaNueva& ln : nuevas) {
        tx.push_back(base + repetir(unidad, ln.nivel) + ln.texto);
        eo.push_back(d.estilo);
    }
    if (k == d.n() && !d.eolFinal) {
        if (k > 0) d.eol[static_cast<size_t>(k - 1)] = d.estilo;
        eo.back().clear();
    }
    d.txt.insert(d.txt.begin() + k, tx.begin(), tx.end());
    d.eol.insert(d.eol.begin() + k, eo.begin(), eo.end());
    return exito(texto, d, k + 1, k + 1, k + static_cast<int>(nuevas.size()));
}

ResultadoEdicion insertarPlantilla(const std::string& texto, int linea, PosicionInsercion pos, const std::string& idPlantilla) {
    for (const Plantilla& p : catalogo())
        if (p.id == idPlantilla) return insertarLineas(texto, linea, pos, lineasDePlantilla(p));
    return fallo("No existe la plantilla «" + idPlantilla + "».");
}

// ================================================================== eliminar

ResultadoEdicion eliminarSentencia(const std::string& texto, int linea) {
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return fallo("Esa línea no es una sentencia.");
    const int h = d.resolver(i);
    int a, b;
    if (d.esMiembro(h)) {
        a = h;
        b = d.finBloque(h);
    } else {
        Unidad u = d.unidad(h);
        a = u.ini;
        b = u.fin;
    }
    d.txt.erase(d.txt.begin() + a, d.txt.begin() + b + 1);
    d.eol.erase(d.eol.begin() + a, d.eol.begin() + b + 1);
    if (!d.eolFinal && !d.eol.empty()) d.eol.back().clear();
    return exito(texto, d, 0, a + 1, a);
}

// ================================================================== mover

ResultadoEdicion moverSentencia(const std::string& texto, int linea, bool arriba) {
    Doc d(texto);
    int i = linea - 1;
    if (!d.util(i)) return fallo("Esa línea no es una sentencia.");
    const int h = d.resolver(i);
    if (d.esMiembro(h)) return fallo("Las líneas «Si no» no se pueden mover por separado: mueve el «Si» completo.");
    if (d.clase(h) == ClaseCabecera::Titulo) return fallo("El título del algoritmo no se puede mover.");
    std::vector<Unidad> hs = d.hermanas(h);
    size_t k = hs.size();
    for (size_t j = 0; j < hs.size(); ++j)
        if (hs[j].ini == h) k = j;
    if (k == hs.size()) return fallo("No se puede mover esta sentencia.");
    if (arriba ? k == 0 : k + 1 == hs.size())
        return fallo(arriba ? "No hay ninguna sentencia más arriba en este bloque." : "No hay ninguna sentencia más abajo en este bloque.");
    const Unidad otra = hs[arriba ? k - 1 : k + 1];
    if (d.clase(otra.ini) == ClaseCabecera::Titulo) return fallo("No se puede pasar por encima del título del algoritmo.");
    const Unidad& yo = hs[k];
    const Unidad& primera = arriba ? otra : yo;     // la que esta mas arriba ahora
    const Unidad& segunda = arriba ? yo : otra;     // la que esta mas abajo ahora
    // [primera][hueco][segunda]  ->  [segunda][hueco][primera]   (los terminadores se quedan en su posicion)
    std::vector<std::string> nuevo;
    for (int j = segunda.ini; j <= segunda.fin; ++j) nuevo.push_back(d.txt[static_cast<size_t>(j)]);
    for (int j = primera.fin + 1; j < segunda.ini; ++j) nuevo.push_back(d.txt[static_cast<size_t>(j)]);
    for (int j = primera.ini; j <= primera.fin; ++j) nuevo.push_back(d.txt[static_cast<size_t>(j)]);
    for (size_t j = 0; j < nuevo.size(); ++j) d.txt[static_cast<size_t>(primera.ini) + j] = nuevo[j];
    const int lenYo = yo.fin - yo.ini + 1, lenOtra = otra.fin - otra.ini + 1;
    const int hueco = segunda.ini - primera.fin - 1;
    const int nuevaCabeza = arriba ? primera.ini : primera.ini + lenOtra + hueco;
    return exito(texto, d, nuevaCabeza + 1, nuevaCabeza + 1, nuevaCabeza + lenYo);
}

// ================================================================== geometria y flechas

int figuraEn(const Diagrama& d, double x, double y) {
    for (int i = static_cast<int>(d.figuras.size()) - 1; i >= 0; --i) {
        const Figura& f = d.figuras[static_cast<size_t>(i)];
        const double dx = std::fabs(x - f.x), dy = std::fabs(y - f.y);
        bool dentro;
        switch (f.tipo) {
            case Figura::Tipo::Decision: dentro = f.w > 0 && f.h > 0 && dx / (f.w / 2) + dy / (f.h / 2) <= 1.0; break;
            case Figura::Tipo::Conector: dentro = dx * dx + dy * dy <= (f.w / 2) * (f.w / 2); break;
            default: dentro = dx <= f.w / 2 && dy <= f.h / 2; break;
        }
        if (dentro) return i;
    }
    return -1;
}

int flechaEn(const Diagrama& d, double x, double y, double tolerancia) {
    int mejor = -1;
    double mejorD = tolerancia;
    for (size_t k = 0; k < d.flechas.size(); ++k) {
        const auto& p = d.flechas[k].puntos;
        for (size_t j = 0; j + 1 < p.size(); ++j) {
            const double ax = p[j].first, ay = p[j].second, bx = p[j + 1].first, by = p[j + 1].second;
            const double vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy;
            double t = l2 > 0 ? ((x - ax) * vx + (y - ay) * vy) / l2 : 0;
            t = std::max(0.0, std::min(1.0, t));
            const double px = ax + t * vx, py = ay + t * vy;
            const double dist = std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
            if (dist <= mejorD) {
                mejorD = dist;
                mejor = static_cast<int>(k);
            }
        }
    }
    return mejor;
}

bool insercionDeFlecha(const std::string& texto, const Diagrama& dg, int flecha, int& linea, PosicionInsercion& pos) {
    if (flecha < 0 || flecha >= static_cast<int>(dg.flechas.size())) return false;
    const Flecha& fl = dg.flechas[static_cast<size_t>(flecha)];
    if (fl.desde < 0 || fl.hasta < 0 || fl.desde >= static_cast<int>(dg.figuras.size()) ||
        fl.hasta >= static_cast<int>(dg.figuras.size()))
        return false;
    const Figura& S = dg.figuras[static_cast<size_t>(fl.desde)];
    const Figura& T = dg.figuras[static_cast<size_t>(fl.hasta)];
    const std::string SI = "S\xC3\xAD";
    Doc d(texto);
    auto contar = [&](int l) {
        int n = 0;
        for (const Figura& f : dg.figuras)
            if (f.linea == l) ++n;
        return n;
    };
    auto proponer = [&](int l, PosicionInsercion p) {
        if (!puedeInsertar(texto, l, p)) return false;
        linea = l;
        pos = p;
        return true;
    };
    if (S.tipo == Figura::Tipo::Decision && S.linea > 0) {
        const int i = S.linea - 1;
        const ClaseCabecera c = d.clase(i);
        if (fl.etiqueta == SI) {
            if ((c == ClaseCabecera::Si || c == ClaseCabecera::SiNo || c == ClaseCabecera::Bucle) && d.esCabecera(i))
                return proponer(S.linea, PosicionInsercion::Dentro);
            if (c == ClaseCabecera::RepetirHasta) return proponer(S.linea, PosicionInsercion::Despues);
            return false;
        }
        if (fl.etiqueta == "No" && c == ClaseCabecera::Bucle) return proponer(S.linea, PosicionInsercion::Despues);
        return false;
    }
    if (!fl.etiqueta.empty()) return false;
    if (S.linea > 0 && (S.tipo == Figura::Tipo::EntradaSalida || S.tipo == Figura::Tipo::Proceso || S.tipo == Figura::Tipo::Subproceso)) {
        const int i = S.linea - 1;
        if (contar(S.linea) == 1 && d.util(i) && d.clase(i) == ClaseCabecera::Ninguna)
            return proponer(S.linea, PosicionInsercion::Despues);
        return false;
    }
    if (S.linea == 0 && T.linea > 0 && T.tipo != Figura::Tipo::Conector) {
        for (size_t k = 0; k < dg.figuras.size(); ++k) {
            if (dg.figuras[k].linea != T.linea) continue;
            if (static_cast<int>(k) != fl.hasta) return false;   // solo la PRIMERA figura de la sentencia es su entrada
            break;
        }
        return proponer(T.linea, PosicionInsercion::Antes);
    }
    return false;
}

}  // namespace alglen
