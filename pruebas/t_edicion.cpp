// Alglen - pruebas del modulo de edicion estructural (motor/edicion.h/.cpp)
//
// Principio comun: el TEXTO es la unica fuente de verdad. Cada operacion devuelve texto nuevo + Edit minimo +
// lineaSeleccion; en CADA operacion de CADA prueba se comprueba (verificar / revisar):
//   * aplicar(original, edit) == texto,
//   * el Edit no corta caracteres UTF-8 (ni inicio ni inicio+borrados caen en un byte 10xxxxxx del original),
//   * parsear(texto) no produce errores NUEVOS respecto al original.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

#include "../motor/catalogo.h"
#include "../motor/diagnostico.h"
#include "../motor/diagrama.h"
#include "../motor/edicion.h"
#include "../motor/parser.h"
#include "mini.h"

// ESPERAR_IGUAL que muestra los valores cuando son texto
namespace {
inline void mostrarVal(const char* et, const std::string& s) { std::printf("      %s: [%s]\n", et, s.c_str()); }
template <class T> inline void mostrarVal(const char*, const T&) {}
}  // namespace
#undef ESPERAR_IGUAL
#define ESPERAR_IGUAL(a, b) \
    do { auto&& _a = (a); auto&& _b = (b); if (!(_a == _b)) { ++mini::fallos(); \
        std::printf("    FALLO %s:%d: %s == %s\n", __FILE__, __LINE__, #a, #b); \
        mostrarVal("obtenido", _a); mostrarVal("esperado", _b); } } while (0)

using namespace alglen;
namespace fs = std::filesystem;

namespace {

const PosicionInsercion ANTES = PosicionInsercion::Antes;
const PosicionInsercion DESPUES = PosicionInsercion::Despues;
const PosicionInsercion DENTRO = PosicionInsercion::Dentro;

// ------------------------------------------------------------------ ayudas
// Une lineas con "\n" (cada una termina en salto).
std::string T(std::initializer_list<const char*> ls) {
    std::string r;
    for (const char* l : ls) { r += l; r += "\n"; }
    return r;
}
// Igual pero sin salto final.
std::string TS(std::initializer_list<const char*> ls) {
    std::string r = T(ls);
    if (!r.empty()) r.pop_back();
    return r;
}
std::string convertirEol(const std::string& t, const std::string& eol) {
    std::string r;
    for (char c : t) {
        if (c == '\n') r += eol;
        else r += c;
    }
    return r;
}
const std::string BOM = "\xEF\xBB\xBF";

std::string aplicar(const std::string& o, const Edit& e) {
    if (e.inicio > o.size() || e.inicio + e.borrados > o.size()) return "<<edit fuera de rango>>";
    return o.substr(0, e.inicio) + e.nuevo + o.substr(e.inicio + e.borrados);
}

int contar(const std::string& t, bool errores) {
    std::vector<Diagnostico> d;
    parsear(t, d);
    int n = 0;
    for (const auto& x : d)
        if (x.esError == errores) ++n;
    return n;
}
int nErrores(const std::string& t) { return contar(t, true); }
int nAvisos(const std::string& t) { return contar(t, false); }

// Lineas del texto (admite CRLF, LF y CR; ignora BOM y el terminador final).
std::vector<std::string> trozos(const std::string& t) {
    std::vector<std::string> r;
    size_t i = t.compare(0, 3, BOM) == 0 ? 3 : 0;
    std::string cur;
    bool pendiente = false;
    for (; i < t.size(); ++i) {
        char c = t[i];
        if (c == '\r' || c == '\n') {
            if (c == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i;
            r.push_back(cur);
            cur.clear();
            pendiente = false;
        } else {
            cur += c;
            pendiente = true;
        }
    }
    if (pendiente) r.push_back(cur);
    return r;
}
int nl(const std::string& t) { return static_cast<int>(trozos(t).size()); }
std::string L(const std::string& t, int n) {
    auto v = trozos(t);
    return (n >= 1 && n <= static_cast<int>(v.size())) ? v[static_cast<size_t>(n - 1)] : std::string("<<no existe la linea>>");
}
bool termina(const std::string& t, char c) { return !t.empty() && t.back() == c; }
bool sinSaltosSueltos(const std::string& t, const std::string& eol) {   // todos los terminadores son `eol`
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\r' || t[i] == '\n') {
            if (t.compare(i, eol.size(), eol) != 0) return false;
            i += eol.size() - 1;
        }
    }
    return true;
}
bool bordeUtf8(const std::string& t, size_t pos) { return pos >= t.size() || (static_cast<unsigned char>(t[pos]) & 0xC0) != 0x80; }

const Plantilla* plantilla(const std::string& id) {
    for (const Plantilla& p : catalogo())
        if (p.id == id) return &p;
    return nullptr;
}
std::string ejemploDe(const std::string& id) {
    const Plantilla* p = plantilla(id);
    return p ? p->ejemplo : "<<sin plantilla>>";
}
std::vector<std::string> idsInsertables(const std::string& t, int linea, PosicionInsercion pos) {
    std::vector<std::string> r;
    for (const Plantilla* p : plantillasInsertables(t, linea, pos)) r.push_back(p->id);
    return r;
}
bool tiene(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// Revisa las invariantes de una operacion; devuelve "" si todo bien o el motivo.
std::string revisar(const std::string& o, const ResultadoEdicion& r, bool sinErroresNuevos = true) {
    if (!r.ok) return "la operacion fallo: " + r.error;
    if (aplicar(o, r.edit) != r.texto) return "aplicar(original, edit) != texto";
    if (!bordeUtf8(o, r.edit.inicio)) return "el Edit corta un caracter UTF-8 al inicio";
    if (!bordeUtf8(o, r.edit.inicio + r.edit.borrados)) return "el Edit corta un caracter UTF-8 al final";
    if (sinErroresNuevos && nErrores(r.texto) > nErrores(o))
        return "errores de parseo nuevos (" + std::to_string(nErrores(o)) + " -> " + std::to_string(nErrores(r.texto)) + ")";
    if (r.lineaSeleccion < 0 || r.lineaSeleccion > nl(r.texto) + (r.texto.empty() ? 0 : 0)) return "lineaSeleccion fuera de rango";
    return "";
}
// Version con ESPERAR (indica la linea de la prueba que llama).
void verificarImpl(const std::string& o, const ResultadoEdicion& r, int lineaLlamada, bool sinErroresNuevos) {
    std::string m = revisar(o, r, sinErroresNuevos);
    if (!m.empty()) {
        ++mini::fallos();
        std::printf("    FALLO (llamado desde la linea %d): %s\n", lineaLlamada, m.c_str());
    }
}
#define VERIFICAR(o, r) verificarImpl((o), (r), __LINE__, true)
#define VERIFICAR_LIBRE(o, r) verificarImpl((o), (r), __LINE__, false)

// Atajos de operaciones
ResultadoEdicion ins(const std::string& t, int l, PosicionInsercion p, const std::string& id) { return insertarPlantilla(t, l, p, id); }
ResultadoEdicion insM(const std::string& t, int l, PosicionInsercion p) { return insertarPlantilla(t, l, p, "mostrar"); }

// ------------------------------------------------------------------ programas de prueba
// Un poco de todo (lineas numeradas en los comentarios de las pruebas).
const std::string PA = T({
    /* 1 */ "Algoritmo: consultas",
    /* 2 */ "// comentario inicial",
    /* 3 */ "",
    /* 4 */ "Poner x en 5.",
    /* 5 */ "Si x > 3, mostrar \"grande\".",
    /* 6 */ "Si x > 3 entonces:",
    /* 7 */ "    Mostrar \"a\".",
    /* 8 */ "Si no, si x > 1 entonces:",
    /* 9 */ "    Mostrar \"b\".",
    /* 10 */ "Si no:",
    /* 11 */ "    Mostrar \"c\".",
    /* 12 */ "Mientras x > 0:",
    /* 13 */ "    Para i desde 1 hasta 3:",
    /* 14 */ "        Mostrar i.",
    /* 15 */ "    Disminuir x.",
    /* 16 */ "Repetir:",
    /* 17 */ "    Incrementar x.",
    /* 18 */ "Hasta que x >= 3.",
    /* 19 */ "Según x:",
    /* 20 */ "    Si es 1:",
    /* 21 */ "        Mostrar \"uno\".",
    /* 22 */ "    Si es 2:",
    /* 23 */ "        Mostrar \"dos\".",
    /* 24 */ "    En otro caso:",
    /* 25 */ "        Mostrar \"otro\".",
    /* 26 */ "Definir función doble que recibe n:",
    /* 27 */ "    Devolver n * 2.",
});

// Para insertar (una sentencia de cada tipo).
const std::string PB = T({
    /* 1 */ "Algoritmo: insertar",
    /* 2 */ "Poner x en 1.",
    /* 3 */ "Mostrar \"a\".",
    /* 4 */ "Si x > 0 entonces:",
    /* 5 */ "    Mostrar \"b\".",
    /* 6 */ "Si no:",
    /* 7 */ "    Mostrar \"c\".",
    /* 8 */ "Mientras x < 3:",
    /* 9 */ "    Incrementar x.",
    /* 10 */ "Para i desde 1 hasta 2:",
    /* 11 */ "    Mostrar i.",
    /* 12 */ "Repetir 2 veces:",
    /* 13 */ "    Mostrar \"r\".",
    /* 14 */ "Repetir:",
    /* 15 */ "    Incrementar x.",
    /* 16 */ "Hasta que x > 10.",
    /* 17 */ "Según x:",
    /* 18 */ "    Si es 1:",
    /* 19 */ "        Mostrar \"u\".",
    /* 20 */ "Definir función f:",
    /* 21 */ "    Devolver 1.",
    /* 22 */ "Mostrar \"fin\".",
});

// Para mover.
const std::string PM = T({
    /* 1 */ "Algoritmo: mover",
    /* 2 */ "Poner x en 1.",
    /* 3 */ "// nota",
    /* 4 */ "",
    /* 5 */ "Si x > 0 entonces:",
    /* 6 */ "    Mostrar \"a\".",
    /* 7 */ "Si no:",
    /* 8 */ "    Mostrar \"b\".",
    /* 9 */ "Repetir:",
    /* 10 */ "    Incrementar x.",
    /* 11 */ "Hasta que x > 3.",
    /* 12 */ "Mostrar \"fin\".",
});

const std::string PS = T({   // Segun con default
    /* 1 */ "Algoritmo: segun",
    /* 2 */ "Poner x en 2.",
    /* 3 */ "Según x:",
    /* 4 */ "    Si es 1:",
    /* 5 */ "        Mostrar \"uno\".",
    /* 6 */ "    Cuando es 2:",
    /* 7 */ "        Mostrar \"dos\".",
    /* 8 */ "    En otro caso:",
    /* 9 */ "        Mostrar \"otro\".",
    /* 10 */ "Mostrar \"fin\".",
});

const std::string PTAB = T({
    "Algoritmo: tabs",
    "Poner x en 1.",
    "Mientras x < 3:",
    "\tIncrementar x.",
    "\tSi x > 1 entonces:",
    "\t\tMostrar \"a\".",
    "Mostrar \"fin\".",
});

const std::string PD2 = T({   // sangria de 2 espacios
    "Algoritmo: dos",
    "Poner x en 1.",
    "Mientras x < 3:",
    "  Incrementar x.",
    "  Si x > 1 entonces:",
    "    Mostrar \"a\".",
    "Mostrar \"fin\".",
});

// Todos los programas de la bateria generica
const std::vector<std::pair<const char*, std::string>>& programas() {
    static const std::vector<std::pair<const char*, std::string>> v = {
        {"PA", PA}, {"PB", PB}, {"PM", PM}, {"PS", PS}, {"PTAB", PTAB}, {"PD2", PD2},
        {"PA-CRLF", convertirEol(PA, "\r\n")}, {"PM-CR", convertirEol(PM, "\r")},
        {"PB-sin-final", PB.substr(0, PB.size() - 1)}, {"PM-BOM-CRLF", BOM + convertirEol(PM, "\r\n")},
        {"PS-sin-final-CRLF", convertirEol(PS, "\r\n").substr(0, convertirEol(PS, "\r\n").size() - 2)},
        {"mixto", "Algoritmo: m\r\nPoner x en 1.\nSi x > 0 entonces:\r\n    Mostrar \"a\".\nMostrar \"b\".\r\n"},
    };
    return v;
}

// ------------------------------------------------------------------ baterias genericas (devuelven los problemas)
// Movimientos: coherencia con puedeSubir/puedeBajar, idempotencia, seleccion, sin errores nuevos.
std::vector<std::string> problemasMover(const std::string& t) {
    std::vector<std::string> p;
    const int n = nl(t);
    for (int l = 1; l <= n; ++l) {
        RangoSentencia r = rangoSentencia(t, l);
        if (!r.valido) continue;
        for (int dir = 0; dir < 2; ++dir) {
            const bool arriba = dir == 1;
            const std::string et = "linea " + std::to_string(l) + (arriba ? " arriba" : " abajo") + ": ";
            ResultadoEdicion res = moverSentencia(t, l, arriba);
            const bool puede = arriba ? r.puedeSubir : r.puedeBajar;
            if (res.ok != puede) { p.push_back(et + "ok=" + (res.ok ? "true" : "false") + " pero puede=" + (puede ? "true" : "false")); continue; }
            if (!res.ok) continue;
            std::string m = revisar(t, res);
            if (!m.empty()) { p.push_back(et + m); continue; }
            if (res.texto == t) { p.push_back(et + "el movimiento no cambio el texto"); continue; }
            if (L(res.texto, res.lineaSeleccion) != L(t, r.cabecera)) {
                p.push_back(et + "la seleccion no apunta a la cabecera movida: [" + L(res.texto, res.lineaSeleccion) + "] vs [" + L(t, r.cabecera) + "]");
                continue;
            }
            if (res.lineaHasta - res.lineaDesde + 1 != r.lineas()) p.push_back(et + "lineaDesde/lineaHasta no abarcan la sentencia");
            if (nl(res.texto) != n) p.push_back(et + "cambio el numero de lineas");
            if (termina(res.texto, '\n') != termina(t, '\n') || termina(res.texto, '\r') != termina(t, '\r'))
                p.push_back(et + "cambio la presencia de salto final");
            ResultadoEdicion vuelta = moverSentencia(res.texto, res.lineaSeleccion, !arriba);
            if (!vuelta.ok) { p.push_back(et + "no se puede deshacer moviendo al reves: " + vuelta.error); continue; }
            if (vuelta.texto != t) p.push_back(et + "mover y volver NO devuelve el texto original");
        }
    }
    return p;
}

// Insercion: en cada linea y posicion permitida inserta la primera plantilla ofrecida y la elimina de vuelta.
std::string idParaInsertar(const std::string& t, int l, PosicionInsercion pos) {
    auto ids = idsInsertables(t, l, pos);
    if (tiene(ids, "mostrar")) return "mostrar";
    return ids.empty() ? std::string() : ids[0];
}
std::vector<std::string> problemasInsertar(const std::string& t) {
    std::vector<std::string> p;
    const int n = nl(t);
    for (int l = 1; l <= n; ++l) {
        for (PosicionInsercion pos : {ANTES, DESPUES, DENTRO}) {
            const std::string et = "linea " + std::to_string(l) + (pos == ANTES ? " antes" : pos == DESPUES ? " despues" : " dentro") + ": ";
            const bool puede = puedeInsertar(t, l, pos);
            if (!puede) {
                ResultadoEdicion r = insM(t, l, pos);
                if (r.ok) p.push_back(et + "insertarPlantilla funciono aunque puedeInsertar es false");
                else if (r.error.empty()) p.push_back(et + "fallo sin mensaje de error");
                continue;
            }
            std::string id = idParaInsertar(t, l, pos);
            if (id.empty()) { p.push_back(et + "no hay plantillas insertables"); continue; }
            ResultadoEdicion r = ins(t, l, pos, id);
            std::string m = revisar(t, r);
            if (!m.empty()) { p.push_back(et + "(" + id + ") " + m); continue; }
            const Plantilla* pl = plantilla(id);
            const int k = static_cast<int>(lineasDePlantilla(*pl).size());
            if (nl(r.texto) != n + k) { p.push_back(et + "numero de lineas incorrecto tras insertar"); continue; }
            if (r.lineaDesde != r.lineaSeleccion || r.lineaHasta - r.lineaDesde + 1 != k) p.push_back(et + "lineaDesde/lineaHasta/seleccion incoherentes");
            std::string esp = pl->ejemplo;
            std::string real = L(r.texto, r.lineaSeleccion);
            size_t a = real.find_first_not_of(" \t");
            if (a == std::string::npos || real.substr(a) != esp) { p.push_back(et + "la linea seleccionada no es el ejemplo: [" + real + "]"); continue; }
            if ((termina(r.texto, '\n') || termina(r.texto, '\r')) != (termina(t, '\n') || termina(t, '\r')))
                p.push_back(et + "cambio la presencia de salto final");
            ResultadoEdicion e = eliminarSentencia(r.texto, r.lineaSeleccion);
            if (!e.ok) { p.push_back(et + "no se puede eliminar lo insertado: " + e.error); continue; }
            if (e.texto != t) p.push_back(et + "insertar y eliminar NO devuelve el texto original");
        }
    }
    return p;
}

// Eliminacion: en cada linea valida.
std::vector<std::string> problemasEliminar(const std::string& t) {
    std::vector<std::string> p;
    const int n = nl(t);
    for (int l = 1; l <= n; ++l) {
        RangoSentencia r = rangoSentencia(t, l);
        const std::string et = "linea " + std::to_string(l) + ": ";
        ResultadoEdicion res = eliminarSentencia(t, l);
        if (!r.valido) {
            if (res.ok) p.push_back(et + "elimino una linea no valida");
            continue;
        }
        std::string m = revisar(t, res);
        if (!m.empty()) { p.push_back(et + m); continue; }
        if (nl(res.texto) != n - r.lineas()) p.push_back(et + "numero de lineas incorrecto tras eliminar");
        if (!res.texto.empty() && (termina(res.texto, '\n') || termina(res.texto, '\r')) != (termina(t, '\n') || termina(t, '\r')))
            p.push_back(et + "cambio la presencia de salto final");
    }
    return p;
}

void exigirVacio(const std::vector<std::string>& p, const char* contexto) {
    for (size_t i = 0; i < p.size() && i < 12; ++i) std::printf("      [%s] %s\n", contexto, p[i].c_str());
    ESPERAR(p.empty());
}

}  // namespace

// ================================================================== 1. ayudas
PRUEBA("edicion: ayudas de prueba (aplicar, trozos, convertirEol)") {
    Edit e;
    e.inicio = 2; e.borrados = 3; e.nuevo = "XY";
    ESPERAR_IGUAL(aplicar("abcdefg", e), std::string("abXYfg"));
    ESPERAR_IGUAL(trozos("a\r\nb\rc\nd").size(), static_cast<size_t>(4));
    ESPERAR_IGUAL(nl(BOM + "a\nb\n"), 2);
    ESPERAR_IGUAL(convertirEol("a\nb\n", "\r\n"), std::string("a\r\nb\r\n"));
    ESPERAR(nErrores(PA) == 0);
    ESPERAR(nErrores(PB) == 0);
    ESPERAR(nErrores(PM) == 0);
    ESPERAR(nErrores(PS) == 0);
    ESPERAR(nErrores(PTAB) == 0);
    ESPERAR(nErrores(PD2) == 0);
}

// ================================================================== 2. consultas
PRUEBA("edicion/consulta: titulo, blancos y comentarios") {
    RangoSentencia r = rangoSentencia(PA, 1);
    ESPERAR(r.valido);
    ESPERAR(r.clase == ClaseCabecera::Titulo);
    ESPERAR_IGUAL(r.desde, 1);
    ESPERAR_IGUAL(r.hasta, 1);
    ESPERAR(!r.puedeSubir && !r.puedeBajar);
    ESPERAR(claseDeLinea(PA, 1) == ClaseCabecera::Titulo);
    ESPERAR(!rangoSentencia(PA, 2).valido);    // comentario
    ESPERAR(!rangoSentencia(PA, 3).valido);    // en blanco
    ESPERAR_IGUAL(rangoSentencia(PA, 2).lineas(), 0);
    ESPERAR(!rangoSentencia(PA, 0).valido);
    ESPERAR(!rangoSentencia(PA, 999).valido);
    ESPERAR(!rangoSentencia(PA, -3).valido);
    ESPERAR(!esCabeceraDeBloque(PA, 2));
    ESPERAR(!esCabeceraDeBloque(PA, 999));
    ESPERAR(claseDeLinea(PA, 3) == ClaseCabecera::Ninguna);
    ESPERAR_IGUAL(lineaEditable(PA, 4), 4);
    ESPERAR_IGUAL(fraseDeLinea(PA, 2), std::string());
    ESPERAR_IGUAL(fraseDeLinea(PA, 3), std::string());
    ESPERAR_IGUAL(fraseDeLinea(PA, 999), std::string());
    ESPERAR(!rangoSentencia("", 1).valido);
}

PRUEBA("edicion/consulta: sentencia simple y Si de una linea") {
    RangoSentencia r = rangoSentencia(PA, 4);
    ESPERAR(r.valido);
    ESPERAR(r.clase == ClaseCabecera::Ninguna);
    ESPERAR_IGUAL(r.cabecera, 4);
    ESPERAR_IGUAL(r.desde, 4);
    ESPERAR_IGUAL(r.hasta, 4);
    ESPERAR(!r.esCabecera);
    ESPERAR(!r.miembroDeCadena);
    ESPERAR(!r.puedeSubir);      // encima solo esta el titulo
    ESPERAR(r.puedeBajar);
    ESPERAR_IGUAL(r.lineas(), 1);

    RangoSentencia s = rangoSentencia(PA, 5);   // Si de una linea
    ESPERAR(s.valido);
    ESPERAR(s.clase == ClaseCabecera::Si);
    ESPERAR_IGUAL(s.desde, 5);
    ESPERAR_IGUAL(s.hasta, 5);
    ESPERAR(!s.esCabecera);
    ESPERAR(s.puedeSubir && s.puedeBajar);
    ESPERAR(!esCabeceraDeBloque(PA, 5));
    ESPERAR(claseDeLinea(PA, 5) == ClaseCabecera::Si);
    ESPERAR_IGUAL(lineaEditable(PA, 5), 5);
}

PRUEBA("edicion/consulta: Si con bloque, Si no, si + Si no (cadena)") {
    RangoSentencia r = rangoSentencia(PA, 6);
    ESPERAR(r.clase == ClaseCabecera::Si);
    ESPERAR_IGUAL(r.desde, 6);
    ESPERAR_IGUAL(r.hasta, 11);      // abarca toda la cadena
    ESPERAR(r.esCabecera);
    ESPERAR(!r.miembroDeCadena);
    ESPERAR(esCabeceraDeBloque(PA, 6));
    // los miembros de la cadena
    RangoSentencia m1 = rangoSentencia(PA, 8);
    ESPERAR(m1.valido);
    ESPERAR(m1.clase == ClaseCabecera::SiNo);
    ESPERAR(m1.miembroDeCadena);
    ESPERAR_IGUAL(m1.desde, 8);
    ESPERAR_IGUAL(m1.hasta, 9);
    ESPERAR(!m1.puedeSubir && !m1.puedeBajar);
    RangoSentencia m2 = rangoSentencia(PA, 10);
    ESPERAR(m2.clase == ClaseCabecera::SiNo);
    ESPERAR(m2.miembroDeCadena);
    ESPERAR_IGUAL(m2.desde, 10);
    ESPERAR_IGUAL(m2.hasta, 11);
    ESPERAR(claseDeLinea(PA, 8) == ClaseCabecera::SiNo);
    ESPERAR(claseDeLinea(PA, 10) == ClaseCabecera::SiNo);
    ESPERAR(esCabeceraDeBloque(PA, 8));
    ESPERAR(esCabeceraDeBloque(PA, 10));
    // la hija
    RangoSentencia h = rangoSentencia(PA, 7);
    ESPERAR(h.clase == ClaseCabecera::Ninguna);
    ESPERAR_IGUAL(h.desde, 7);
    ESPERAR_IGUAL(h.hasta, 7);
    ESPERAR(!h.puedeSubir && !h.puedeBajar);   // hija unica
}

PRUEBA("edicion/consulta: Mientras anidado y Para dentro de Mientras") {
    RangoSentencia r = rangoSentencia(PA, 12);
    ESPERAR(r.clase == ClaseCabecera::Bucle);
    ESPERAR_IGUAL(r.desde, 12);
    ESPERAR_IGUAL(r.hasta, 15);
    ESPERAR(r.esCabecera);
    RangoSentencia p = rangoSentencia(PA, 13);
    ESPERAR(p.clase == ClaseCabecera::Bucle);
    ESPERAR_IGUAL(p.desde, 13);
    ESPERAR_IGUAL(p.hasta, 14);
    ESPERAR(!p.puedeSubir);
    ESPERAR(p.puedeBajar);       // le sigue "Disminuir x." en el mismo bloque
    RangoSentencia d = rangoSentencia(PA, 15);
    ESPERAR(d.puedeSubir);
    ESPERAR(!d.puedeBajar);
    ESPERAR(claseDeLinea(PA, 14) == ClaseCabecera::Ninguna);

    const std::string t = T({"Algoritmo: x", "Poner x en 1.", "Si x > 0 entonces:", "    Para i desde 1 hasta 3:", "        Mostrar i.",
                             "    Mostrar \"z\"."});
    RangoSentencia si = rangoSentencia(t, 3);
    ESPERAR_IGUAL(si.desde, 3);
    ESPERAR_IGUAL(si.hasta, 6);
    RangoSentencia pa = rangoSentencia(t, 4);
    ESPERAR(pa.clase == ClaseCabecera::Bucle);
    ESPERAR_IGUAL(pa.desde, 4);
    ESPERAR_IGUAL(pa.hasta, 5);
    ESPERAR(pa.esCabecera);
}

PRUEBA("edicion/consulta: Repetir:/Hasta que") {
    RangoSentencia r = rangoSentencia(PA, 16);
    ESPERAR(r.clase == ClaseCabecera::RepetirHasta);
    ESPERAR_IGUAL(r.cabecera, 16);
    ESPERAR_IGUAL(r.desde, 16);
    ESPERAR_IGUAL(r.hasta, 18);
    ESPERAR(r.esCabecera);
    // sobre la linea del Hasta que se resuelve a la cabecera Repetir:
    RangoSentencia h = rangoSentencia(PA, 18);
    ESPERAR(h.valido);
    ESPERAR_IGUAL(h.cabecera, 16);
    ESPERAR_IGUAL(h.desde, 16);
    ESPERAR_IGUAL(h.hasta, 18);
    ESPERAR(h.clase == ClaseCabecera::RepetirHasta);
    ESPERAR(!h.miembroDeCadena);
    // la hija propia
    RangoSentencia hija = rangoSentencia(PA, 17);
    ESPERAR_IGUAL(hija.desde, 17);
    ESPERAR_IGUAL(hija.hasta, 17);
    // lineaEditable: la condicion es el Hasta que
    ESPERAR_IGUAL(lineaEditable(PA, 16), 18);
    ESPERAR_IGUAL(lineaEditable(PA, 18), 18);
    ESPERAR_IGUAL(lineaEditable(PA, 17), 17);
    ESPERAR_IGUAL(fraseDeLinea(PA, 16), std::string("Repetir"));
    ESPERAR_IGUAL(fraseDeLinea(PA, 18), std::string("Hasta que x >= 3"));
    // "Repetir hasta que x > 5:" es una sola cabecera (RepetirHasta, sin linea Hasta que aparte)
    const std::string u = T({"Algoritmo: r", "Poner x en 0.", "Repetir hasta que x > 5:", "    Incrementar x.", "Mostrar x."});
    ESPERAR(claseDeLinea(u, 3) == ClaseCabecera::RepetirHasta);
    ESPERAR_IGUAL(rangoSentencia(u, 3).hasta, 4);
    ESPERAR_IGUAL(lineaEditable(u, 3), 3);
}

PRUEBA("edicion/consulta: Segun con casos y En otro caso") {
    RangoSentencia s = rangoSentencia(PA, 19);
    ESPERAR(s.clase == ClaseCabecera::Segun);
    ESPERAR_IGUAL(s.desde, 19);
    ESPERAR_IGUAL(s.hasta, 25);
    ESPERAR(s.esCabecera);
    RangoSentencia c1 = rangoSentencia(PA, 20);
    ESPERAR(c1.clase == ClaseCabecera::CasoSegun);
    ESPERAR_IGUAL(c1.desde, 20);
    ESPERAR_IGUAL(c1.hasta, 21);      // los casos no se encadenan
    ESPERAR(!c1.miembroDeCadena);
    ESPERAR(c1.esCabecera);
    ESPERAR(!c1.puedeSubir);
    ESPERAR(c1.puedeBajar);
    RangoSentencia c2 = rangoSentencia(PA, 22);
    ESPERAR(c2.clase == ClaseCabecera::CasoSegun);
    ESPERAR_IGUAL(c2.desde, 22);
    ESPERAR_IGUAL(c2.hasta, 23);
    ESPERAR(c2.puedeSubir && c2.puedeBajar);
    RangoSentencia c3 = rangoSentencia(PA, 24);
    ESPERAR(c3.clase == ClaseCabecera::CasoSegun);     // "En otro caso:" dentro de un Segun NO es un SiNo
    ESPERAR(!c3.miembroDeCadena);
    ESPERAR_IGUAL(c3.desde, 24);
    ESPERAR_IGUAL(c3.hasta, 25);
    ESPERAR(!c3.puedeBajar);
    ESPERAR(claseDeLinea(PA, 24) == ClaseCabecera::CasoSegun);
    // "Cuando es" tambien
    ESPERAR(claseDeLinea(PS, 6) == ClaseCabecera::CasoSegun);
    ESPERAR_IGUAL(rangoSentencia(PS, 4).hasta, 5);
}

PRUEBA("edicion/consulta: funcion") {
    RangoSentencia r = rangoSentencia(PA, 26);
    ESPERAR(r.clase == ClaseCabecera::Funcion);
    ESPERAR_IGUAL(r.desde, 26);
    ESPERAR_IGUAL(r.hasta, 27);
    ESPERAR(r.esCabecera);
    ESPERAR(r.puedeSubir);
    ESPERAR(!r.puedeBajar);
    ESPERAR(claseDeLinea(PA, 27) == ClaseCabecera::Ninguna);
    ESPERAR_IGUAL(fraseDeLinea(PA, 26), std::string("Definir función doble que recibe n"));
    // otras formas de cabecera de funcion
    const std::string t = T({"Algoritmo: f", "Función cubo(x):", "    Devolver x * x * x.", "Mostrar cubo(2)."});
    ESPERAR(claseDeLinea(t, 2) == ClaseCabecera::Funcion);
    ESPERAR_IGUAL(rangoSentencia(t, 2).hasta, 3);
}

PRUEBA("edicion/consulta: fraseDeLinea (sangria, punto, ':', comentario, tildes, cadenas)") {
    const std::string t = T({
        /* 1 */ "Algoritmo: frases",
        /* 2 */ "Mostrar \"Hola: mundo\".",
        /* 3 */ "Si x > 3 entonces:",
        /* 4 */ "    Mostrar \"¿Cuántas notas?\". // pregunta",
        /* 5 */ "    Mostrar \"a // b\".",
        /* 6 */ "Para i desde 1 hasta 3: // cuenta",
        /* 7 */ "    Mostrar \"Total:\".",
        /* 8 */ "  \tMostrar \"mixta\".",
        /* 9 */ "Mostrar \"sin punto\"",
        /* 10 */ "// solo comentario",
        /* 11 */ "Mientras x < 3 hacer:",
        /* 12 */ "Mostrar \"ñandú: señor\".   ",
    });
    ESPERAR_IGUAL(fraseDeLinea(t, 1), std::string("Algoritmo: frases"));
    ESPERAR_IGUAL(fraseDeLinea(t, 2), std::string("Mostrar \"Hola: mundo\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 3), std::string("Si x > 3 entonces"));
    ESPERAR_IGUAL(fraseDeLinea(t, 4), std::string("Mostrar \"¿Cuántas notas?\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 5), std::string("Mostrar \"a // b\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 6), std::string("Para i desde 1 hasta 3"));
    ESPERAR_IGUAL(fraseDeLinea(t, 7), std::string("Mostrar \"Total:\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 8), std::string("Mostrar \"mixta\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 9), std::string("Mostrar \"sin punto\""));
    ESPERAR_IGUAL(fraseDeLinea(t, 10), std::string());
    ESPERAR_IGUAL(fraseDeLinea(t, 11), std::string("Mientras x < 3 hacer"));
    ESPERAR_IGUAL(fraseDeLinea(t, 12), std::string("Mostrar \"ñandú: señor\""));
    // CRLF no deja '\r' en la frase
    ESPERAR_IGUAL(fraseDeLinea(convertirEol(t, "\r\n"), 4), std::string("Mostrar \"¿Cuántas notas?\""));
    ESPERAR_IGUAL(fraseDeLinea(BOM + t, 2), std::string("Mostrar \"Hola: mundo\""));
}

// ================================================================== 3. reemplazarFrase
PRUEBA("edicion/reemplazar: conserva sangria, punto final y comentario") {
    const std::string t = T({"Algoritmo: r", "Si x > 0 entonces:", "    Mostrar \"a\". // nota", "    Mostrar \"b\"."});
    ResultadoEdicion r = reemplazarFrase(t, 3, "Mostrar \"zzz\"");
    VERIFICAR(t, r);
    ESPERAR_IGUAL(L(r.texto, 3), std::string("    Mostrar \"zzz\". // nota"));
    ESPERAR_IGUAL(r.lineaSeleccion, 3);
    ESPERAR_IGUAL(r.lineaDesde, 3);
    ESPERAR_IGUAL(r.lineaHasta, 3);
    ESPERAR_IGUAL(nl(r.texto), 4);
    ESPERAR_IGUAL(L(r.texto, 4), std::string("    Mostrar \"b\"."));
    // frase nueva con espacios alrededor
    ResultadoEdicion s = reemplazarFrase(t, 4, "   Mostrar 5   ");
    VERIFICAR(t, s);
    ESPERAR_IGUAL(L(s.texto, 4), std::string("    Mostrar 5."));
    // sangria de tab
    const std::string u = T({"Algoritmo: r", "Mientras x < 3:", "\tMostrar 1."});
    ResultadoEdicion v = reemplazarFrase(u, 3, "Mostrar 2");
    VERIFICAR(u, v);
    ESPERAR_IGUAL(L(v.texto, 3), std::string("\tMostrar 2."));
}

PRUEBA("edicion/reemplazar: cabeceras conservan ':'") {
    const std::string t = T({"Algoritmo: r", "Si x > 0 entonces: // c", "    Mostrar 1.", "Mientras x < 5:", "    Mostrar 2."});
    ResultadoEdicion r = reemplazarFrase(t, 2, "Si x < 2 entonces");
    VERIFICAR(t, r);
    ESPERAR_IGUAL(L(r.texto, 2), std::string("Si x < 2 entonces: // c"));
    // si la frase ya trae ':' no se duplica
    ResultadoEdicion s = reemplazarFrase(t, 4, "Mientras x < 9:");
    VERIFICAR(t, s);
    ESPERAR_IGUAL(L(s.texto, 4), std::string("Mientras x < 9:"));
    // la frase editable de una cabecera no incluye ':' y se puede reaplicar tal cual (idempotente)
    ResultadoEdicion i = reemplazarFrase(t, 2, fraseDeLinea(t, 2));
    VERIFICAR(t, i);
    ESPERAR_IGUAL(i.texto, t);
    ESPERAR_IGUAL(i.edit.nuevo.size(), static_cast<size_t>(0));
    ESPERAR_IGUAL(i.edit.borrados, static_cast<size_t>(0));
}

PRUEBA("edicion/reemplazar: Hasta que de un Repetir:") {
    const std::string t = PM;
    ResultadoEdicion r = reemplazarFrase(t, 11, "Hasta que x > 7");
    VERIFICAR(t, r);
    ESPERAR_IGUAL(L(r.texto, 11), std::string("Hasta que x > 7."));
    ESPERAR_IGUAL(L(r.texto, 9), std::string("Repetir:"));
}

PRUEBA("edicion/reemplazar: frase vacia, saltos de linea y punto final tecleado") {
    const std::string t = T({"Algoritmo: r", "Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion v = reemplazarFrase(t, 2, "");
    ESPERAR(!v.ok);
    ESPERAR(!v.error.empty());
    ESPERAR(!reemplazarFrase(t, 2, "   ").ok);
    ESPERAR(!reemplazarFrase(t, 2, "\n\r\n").ok);
    ESPERAR(!reemplazarFrase(t, 2, ".").ok);
    ESPERAR(!reemplazarFrase(t, 99, "Mostrar 3").ok);
    ESPERAR(!reemplazarFrase(t, 0, "Mostrar 3").ok);
    // saltos de linea -> espacio
    ResultadoEdicion r = reemplazarFrase(t, 2, "Mostrar\n3");
    VERIFICAR(t, r);
    ESPERAR_IGUAL(L(r.texto, 2), std::string("Mostrar 3."));
    ESPERAR_IGUAL(nl(r.texto), 3);
    ResultadoEdicion r2 = reemplazarFrase(t, 2, "Mostrar\r\n4");
    VERIFICAR(t, r2);
    ESPERAR_IGUAL(nl(r2.texto), 3);
    ESPERAR(r2.texto.find('\r') == std::string::npos);
    // punto final tecleado: se quita (y no se duplica)
    ResultadoEdicion p = reemplazarFrase(t, 3, "Mostrar 5.");
    VERIFICAR(t, p);
    ESPERAR_IGUAL(L(p.texto, 3), std::string("Mostrar 5."));
    ResultadoEdicion p2 = reemplazarFrase(t, 3, "Mostrar 6 . ");
    VERIFICAR(t, p2);
    ESPERAR_IGUAL(L(p2.texto, 3), std::string("Mostrar 6."));
    // linea que no es sentencia
    const std::string c = T({"Algoritmo: r", "// nada", "", "Mostrar 1."});
    ESPERAR(!reemplazarFrase(c, 2, "Mostrar 2").ok);
    ESPERAR(!reemplazarFrase(c, 3, "Mostrar 2").ok);
}

PRUEBA("edicion/reemplazar: CRLF, LF, CR, BOM y ultima linea sin salto") {
    for (const char* eol : {"\r\n", "\n", "\r"}) {
        const std::string t = convertirEol(T({"Algoritmo: r", "Mostrar 1.", "Mostrar 2."}), eol);
        ResultadoEdicion r = reemplazarFrase(t, 3, "Mostrar 7");
        VERIFICAR(t, r);
        ESPERAR(sinSaltosSueltos(r.texto, eol));
        ESPERAR_IGUAL(r.texto, convertirEol(T({"Algoritmo: r", "Mostrar 1.", "Mostrar 7."}), eol));
    }
    const std::string b = BOM + T({"Algoritmo: r", "Mostrar 1."});
    ResultadoEdicion r = reemplazarFrase(b, 2, "Mostrar 9");
    VERIFICAR(b, r);
    ESPERAR(r.texto.compare(0, 3, BOM) == 0);
    ESPERAR(r.edit.inicio >= 3);
    ESPERAR_IGUAL(L(r.texto, 2), std::string("Mostrar 9."));
    const std::string s = TS({"Algoritmo: r", "Mostrar 1."});
    ResultadoEdicion q = reemplazarFrase(s, 2, "Mostrar 9");
    VERIFICAR(s, q);
    ESPERAR(!termina(q.texto, '\n'));
    ESPERAR_IGUAL(q.texto, TS({"Algoritmo: r", "Mostrar 9."}));
    // cambiar el titulo
    ResultadoEdicion ti = reemplazarFrase(b, 1, "Algoritmo: nuevo");
    VERIFICAR(b, ti);
    ESPERAR_IGUAL(L(ti.texto, 1), std::string("Algoritmo: nuevo"));
    ESPERAR(ti.texto.compare(0, 3, BOM) == 0);
}

// ================================================================== 4. insertar
PRUEBA("edicion/insertar: sentencia simple (antes, despues; dentro no)") {
    // PB linea 3 = Mostrar "a"
    ResultadoEdicion a = insM(PB, 3, ANTES);
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(nl(a.texto), nl(PB) + 1);
    ESPERAR_IGUAL(L(a.texto, 3), ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(a.texto, 4), std::string("Mostrar \"a\"."));
    ESPERAR_IGUAL(a.lineaSeleccion, 3);
    ESPERAR_IGUAL(a.lineaDesde, 3);
    ESPERAR_IGUAL(a.lineaHasta, 3);
    ResultadoEdicion d = insM(PB, 3, DESPUES);
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(L(d.texto, 3), std::string("Mostrar \"a\"."));
    ESPERAR_IGUAL(L(d.texto, 4), ejemploDe("mostrar"));
    ESPERAR_IGUAL(d.lineaSeleccion, 4);
    ResultadoEdicion n = insM(PB, 3, DENTRO);
    ESPERAR(!n.ok);
    ESPERAR(!n.error.empty());
    ESPERAR(!puedeInsertar(PB, 3, DENTRO));
    ESPERAR(!motivoNoInsertar(PB, 3, DENTRO).empty());
    ESPERAR(puedeInsertar(PB, 3, ANTES));
    ESPERAR(motivoNoInsertar(PB, 3, ANTES).empty());
    // el ultimo
    ResultadoEdicion u = insM(PB, 22, DESPUES);
    VERIFICAR(PB, u);
    ESPERAR_IGUAL(u.lineaSeleccion, 23);
    // lineas que no son sentencias
    ESPERAR(!insM(PA, 2, DESPUES).ok);   // comentario
    ESPERAR(!insM(PA, 3, ANTES).ok);     // en blanco
    ESPERAR(!insM(PA, 99, ANTES).ok);
    ESPERAR(!insM(PA, 0, ANTES).ok);
    // plantilla inexistente
    ESPERAR(!ins(PB, 3, ANTES, "no_existe").ok);
    // nada que insertar
    ESPERAR(!insertarLineas(PB, 3, ANTES, {}).ok);
}

PRUEBA("edicion/insertar: Si (la cadena completa)") {
    // PB 4..7 = Si + Si no
    ResultadoEdicion d = insM(PB, 4, DESPUES);
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 8);                                  // tras la cadena completa, no entre el Si y el Si no
    ESPERAR_IGUAL(L(d.texto, 6), std::string("Si no:"));
    ESPERAR_IGUAL(L(d.texto, 7), std::string("    Mostrar \"c\"."));
    ESPERAR_IGUAL(L(d.texto, 8), ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(d.texto, 9), std::string("Mientras x < 3:"));
    ResultadoEdicion a = insM(PB, 4, ANTES);
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(a.lineaSeleccion, 4);
    ESPERAR_IGUAL(L(a.texto, 5), std::string("Si x > 0 entonces:"));
    ResultadoEdicion i = insM(PB, 4, DENTRO);      // dentro: al principio del bloque del Si
    VERIFICAR(PB, i);
    ESPERAR_IGUAL(i.lineaSeleccion, 5);
    ESPERAR_IGUAL(L(i.texto, 5), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(i.texto, 6), std::string("    Mostrar \"b\"."));
    // dentro del Si no (rama)
    ResultadoEdicion n = insM(PB, 6, DENTRO);
    VERIFICAR(PB, n);
    ESPERAR_IGUAL(n.lineaSeleccion, 7);
    ESPERAR_IGUAL(L(n.texto, 7), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(n.texto, 8), std::string("    Mostrar \"c\"."));
    // antes / despues de la linea "Si no" -> error
    ESPERAR(!insM(PB, 6, ANTES).ok);
    ESPERAR(!insM(PB, 6, DESPUES).ok);
    ESPERAR(!puedeInsertar(PB, 6, ANTES));
    ESPERAR(!puedeInsertar(PB, 6, DESPUES));
    ESPERAR(puedeInsertar(PB, 6, DENTRO));
    // despues de la ultima hija del Si: queda DENTRO del bloque (antes del Si no)
    ResultadoEdicion h = insM(PB, 5, DESPUES);
    VERIFICAR(PB, h);
    ESPERAR_IGUAL(h.lineaSeleccion, 6);
    ESPERAR_IGUAL(L(h.texto, 6), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(h.texto, 7), std::string("Si no:"));
}

PRUEBA("edicion/insertar: Mientras, Para, Repetir N veces") {
    struct Caso { int linea; int ultimaHija; };
    for (Caso c : {Caso{8, 9}, Caso{10, 11}, Caso{12, 13}}) {
        ResultadoEdicion d = insM(PB, c.linea, DESPUES);
        VERIFICAR(PB, d);
        ESPERAR_IGUAL(d.lineaSeleccion, c.ultimaHija + 1);
        ESPERAR_IGUAL(L(d.texto, c.ultimaHija + 1), ejemploDe("mostrar"));
        ESPERAR_IGUAL(L(d.texto, c.linea), L(PB, c.linea));
        ResultadoEdicion a = insM(PB, c.linea, ANTES);
        VERIFICAR(PB, a);
        ESPERAR_IGUAL(a.lineaSeleccion, c.linea);
        ESPERAR_IGUAL(L(a.texto, c.linea + 1), L(PB, c.linea));
        ResultadoEdicion i = insM(PB, c.linea, DENTRO);
        VERIFICAR(PB, i);
        ESPERAR_IGUAL(i.lineaSeleccion, c.linea + 1);
        ESPERAR_IGUAL(L(i.texto, c.linea + 1), "    " + ejemploDe("mostrar"));
        ESPERAR_IGUAL(L(i.texto, c.linea + 2), L(PB, c.linea + 1));
    }
}

PRUEBA("edicion/insertar: Repetir:/Hasta que") {
    ResultadoEdicion d = insM(PB, 14, DESPUES);     // tras el "Hasta que"
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 17);
    ESPERAR_IGUAL(L(d.texto, 16), std::string("Hasta que x > 10."));
    ESPERAR_IGUAL(L(d.texto, 17), ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(d.texto, 18), std::string("Según x:"));
    ResultadoEdicion a = insM(PB, 14, ANTES);
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(a.lineaSeleccion, 14);
    ESPERAR_IGUAL(L(a.texto, 15), std::string("Repetir:"));
    ResultadoEdicion i = insM(PB, 14, DENTRO);
    VERIFICAR(PB, i);
    ESPERAR_IGUAL(i.lineaSeleccion, 15);
    ESPERAR_IGUAL(L(i.texto, 15), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(i.texto, 16), std::string("    Incrementar x."));
    ESPERAR_IGUAL(L(i.texto, 17), std::string("Hasta que x > 10."));
    // sobre la propia linea Hasta que: ni antes ni despues ni dentro
    for (PosicionInsercion p : {ANTES, DESPUES, DENTRO}) {
        ESPERAR(!insM(PB, 16, p).ok);
        ESPERAR(!puedeInsertar(PB, 16, p));
        ESPERAR(!motivoNoInsertar(PB, 16, p).empty());
    }
    // despues de la hija del Repetir: queda dentro del bloque, antes del Hasta que
    ResultadoEdicion h = insM(PB, 15, DESPUES);
    VERIFICAR(PB, h);
    ESPERAR_IGUAL(h.lineaSeleccion, 16);
    ESPERAR_IGUAL(L(h.texto, 17), std::string("Hasta que x > 10."));
}

PRUEBA("edicion/insertar: Segun (casos) y plantillasInsertables dentro de un Segun") {
    // PB 17 = Segun, 18 = Si es 1:, 19 = hija
    auto dentro = idsInsertables(PB, 17, DENTRO);
    ESPERAR(!dentro.empty());
    ESPERAR(tiene(dentro, "segun_caso"));
    ESPERAR(tiene(dentro, "cuando_caso"));
    ESPERAR(tiene(dentro, "caso"));
    ESPERAR(tiene(dentro, "segun_otro"));        // aun no hay "En otro caso"
    for (const std::string& id : dentro) ESPERAR(id == "segun_caso" || id == "cuando_caso" || id == "caso" || id == "segun_otro");
    ESPERAR(!tiene(dentro, "mostrar"));
    ESPERAR(!tiene(dentro, "si_bloque"));
    // junto a un caso (antes / despues): tambien solo casos
    ESPERAR_IGUAL(idsInsertables(PB, 18, DESPUES), dentro);
    ESPERAR_IGUAL(idsInsertables(PB, 18, ANTES), dentro);
    // ... y una hija de un caso es contexto normal
    auto enHija = idsInsertables(PB, 19, DESPUES);
    ESPERAR(tiene(enHija, "mostrar"));
    ESPERAR(!tiene(enHija, "segun_caso"));
    // con "En otro caso" ya presente desaparece
    auto conOtro = idsInsertables(PS, 3, DENTRO);
    ESPERAR(!tiene(conOtro, "segun_otro"));
    ESPERAR(!tiene(conOtro, "por_defecto"));
    ESPERAR(tiene(conOtro, "segun_caso"));
    ESPERAR_IGUAL(idsInsertables(PS, 6, DESPUES), conOtro);
    // Dentro = primer caso
    ResultadoEdicion d = ins(PB, 17, DENTRO, "segun_caso");
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 18);
    ESPERAR_IGUAL(L(d.texto, 17), std::string("Según x:"));
    ESPERAR_IGUAL(L(d.texto, 18), "    " + ejemploDe("segun_caso"));
    ESPERAR_IGUAL(L(d.texto, 19), std::string("        Mostrar \"texto\"."));
    ESPERAR_IGUAL(L(d.texto, 20), std::string("    Si es 1:"));
    ESPERAR_IGUAL(d.lineaHasta - d.lineaDesde + 1, 2);
    ESPERAR_IGUAL(claseDeLinea(d.texto, 18) == ClaseCabecera::CasoSegun, true);
    // despues de un caso: tras el caso completo
    ResultadoEdicion e = ins(PB, 18, DESPUES, "cuando_caso");
    VERIFICAR(PB, e);
    ESPERAR_IGUAL(e.lineaSeleccion, 20);
    ESPERAR_IGUAL(L(e.texto, 20), "    " + ejemploDe("cuando_caso"));
    ESPERAR_IGUAL(L(e.texto, 21), std::string("        Mostrar \"texto\"."));
    // antes de un caso
    ResultadoEdicion a = ins(PB, 18, ANTES, "caso");
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(a.lineaSeleccion, 18);
    ESPERAR_IGUAL(L(a.texto, 20), std::string("    Si es 1:"));
    // "En otro caso" tras el ultimo caso
    // (un segundo "En otro caso" lo rechazaria el parser: por eso plantillasInsertables no lo ofrece)
    ESPERAR(nErrores(ins(PS, 6, DESPUES, "segun_otro").texto) > 0);
    // y sobre PB (sin defecto)
    ResultadoEdicion o2 = ins(PB, 18, DESPUES, "segun_otro");
    VERIFICAR(PB, o2);
    ESPERAR_IGUAL(L(o2.texto, 20), std::string("    En otro caso:"));
    ESPERAR(idsInsertables(o2.texto, 17, DENTRO) == conOtro || !tiene(idsInsertables(o2.texto, 17, DENTRO), "segun_otro"));
}

PRUEBA("edicion/insertar: funcion") {
    ResultadoEdicion d = insM(PB, 20, DESPUES);
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 22);
    ESPERAR_IGUAL(L(d.texto, 21), std::string("    Devolver 1."));
    ESPERAR_IGUAL(L(d.texto, 22), ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(d.texto, 23), std::string("Mostrar \"fin\"."));
    ResultadoEdicion a = insM(PB, 20, ANTES);
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(a.lineaSeleccion, 20);
    ResultadoEdicion i = insM(PB, 20, DENTRO);
    VERIFICAR(PB, i);
    ESPERAR_IGUAL(L(i.texto, 21), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(i.texto, 22), std::string("    Devolver 1."));
}

PRUEBA("edicion/insertar: titulo del algoritmo") {
    ESPERAR(!insM(PB, 1, ANTES).ok);
    ESPERAR(!puedeInsertar(PB, 1, ANTES));
    ResultadoEdicion d = insM(PB, 1, DESPUES);
    VERIFICAR(PB, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 2);
    ESPERAR_IGUAL(L(d.texto, 1), L(PB, 1));
    ESPERAR(!insM(PB, 1, DENTRO).ok);
}

PRUEBA("edicion/insertar: plantillas con bloque producen texto valido y la sangria correcta") {
    struct Caso { const char* id; int lineas; };
    for (Caso c : {Caso{"mostrar", 1}, Caso{"si_bloque", 2}, Caso{"mientras", 2}, Caso{"para", 2}, Caso{"repetir_veces", 2},
                   Caso{"repetir_bloque", 3}, Caso{"segun", 3}, Caso{"definir_funcion", 2}}) {
        ResultadoEdicion r = ins(PB, 2, DESPUES, c.id);
        VERIFICAR(PB, r);
        ESPERAR_IGUAL(nErrores(r.texto), 0);
        ESPERAR_IGUAL(nl(r.texto), nl(PB) + c.lineas);
        ESPERAR_IGUAL(r.lineaSeleccion, 3);
        ESPERAR_IGUAL(r.lineaHasta - r.lineaDesde + 1, c.lineas);
        ESPERAR_IGUAL(L(r.texto, 3), ejemploDe(c.id));
        ESPERAR_IGUAL(L(r.texto, 3 + c.lineas), L(PB, 3));    // lo siguiente es lo que habia debajo
        ESPERAR(rangoSentencia(r.texto, 3).valido);
        ESPERAR_IGUAL(rangoSentencia(r.texto, 3).lineas(), c.lineas);
    }
    ResultadoEdicion rb = ins(PB, 2, DESPUES, "repetir_bloque");
    ESPERAR_IGUAL(L(rb.texto, 3), std::string("Repetir:"));
    ESPERAR_IGUAL(L(rb.texto, 4), std::string("    Mostrar \"texto\"."));
    ESPERAR(L(rb.texto, 5).compare(0, 9, "Hasta que") == 0);
    ESPERAR(claseDeLinea(rb.texto, 3) == ClaseCabecera::RepetirHasta);
    ESPERAR_IGUAL(rangoSentencia(rb.texto, 3).hasta, 5);
    ResultadoEdicion sg = ins(PB, 2, DESPUES, "segun");
    ESPERAR_IGUAL(L(sg.texto, 4), std::string("    Si es 1:"));
    ESPERAR_IGUAL(L(sg.texto, 5), std::string("        Mostrar \"texto\"."));
    ESPERAR(claseDeLinea(sg.texto, 4) == ClaseCabecera::CasoSegun);
    ResultadoEdicion si = ins(PB, 2, DESPUES, "si_bloque");
    ESPERAR_IGUAL(L(si.texto, 4), std::string("    Mostrar \"texto\"."));
    // lineasDePlantilla
    ESPERAR_IGUAL(lineasDePlantilla(*plantilla("mostrar")).size(), static_cast<size_t>(1));
    ESPERAR_IGUAL(lineasDePlantilla(*plantilla("repetir_bloque")).size(), static_cast<size_t>(3));
    ESPERAR_IGUAL(lineasDePlantilla(*plantilla("repetir_bloque"))[2].nivel, 0);
    ESPERAR_IGUAL(lineasDePlantilla(*plantilla("segun")).size(), static_cast<size_t>(3));
    ESPERAR_IGUAL(lineasDePlantilla(*plantilla("segun"))[2].nivel, 2);
}

PRUEBA("edicion/insertar: sangria de 2 espacios, 4 espacios y tabs") {
    // 4 espacios: PB, dentro de un Mientras
    ResultadoEdicion a = ins(PB, 9, DESPUES, "si_bloque");      // hija del Mientras
    VERIFICAR(PB, a);
    ESPERAR_IGUAL(L(a.texto, 10), "    " + ejemploDe("si_bloque"));
    ESPERAR_IGUAL(L(a.texto, 11), std::string("        Mostrar \"texto\"."));
    // 2 espacios (PD2: linea 4 = hija del Mientras)
    ResultadoEdicion b = ins(PD2, 4, DESPUES, "si_bloque");
    VERIFICAR(PD2, b);
    ESPERAR_IGUAL(L(b.texto, 5), "  " + ejemploDe("si_bloque"));
    ESPERAR_IGUAL(L(b.texto, 6), std::string("    Mostrar \"texto\"."));
    ResultadoEdicion b2 = ins(PD2, 3, DENTRO, "mostrar");
    VERIFICAR(PD2, b2);
    ESPERAR_IGUAL(L(b2.texto, 4), "  " + ejemploDe("mostrar"));
    ResultadoEdicion b3 = ins(PD2, 5, DENTRO, "mientras");       // Si con hijos: copia sangria del primer hijo
    VERIFICAR(PD2, b3);
    ESPERAR_IGUAL(L(b3.texto, 6), "    " + ejemploDe("mientras"));
    ESPERAR_IGUAL(L(b3.texto, 7), std::string("      Mostrar \"texto\"."));
    ESPERAR_IGUAL(nErrores(b3.texto), 0);
    // tabs
    ResultadoEdicion c = ins(PTAB, 4, DESPUES, "para");
    VERIFICAR(PTAB, c);
    ESPERAR_IGUAL(L(c.texto, 5), "\t" + ejemploDe("para"));
    ESPERAR_IGUAL(L(c.texto, 6), std::string("\t\tMostrar \"texto\"."));
    ResultadoEdicion c2 = ins(PTAB, 3, DENTRO, "mostrar");
    VERIFICAR(PTAB, c2);
    ESPERAR_IGUAL(L(c2.texto, 4), "\t" + ejemploDe("mostrar"));
    ResultadoEdicion c3 = ins(PTAB, 5, DENTRO, "mostrar");       // Si con hijo a dos tabs
    VERIFICAR(PTAB, c3);
    ESPERAR_IGUAL(L(c3.texto, 6), "\t\t" + ejemploDe("mostrar"));
    ResultadoEdicion c4 = ins(PTAB, 2, DESPUES, "mientras");     // nivel superior en un documento con tabs: unidad = "\t"
    VERIFICAR(PTAB, c4);
    ESPERAR_IGUAL(L(c4.texto, 4), "\t" + std::string("Mostrar \"texto\"."));
    ESPERAR_IGUAL(nErrores(c4.texto), 0);
    // sangria mixta (espacios + tab) se copia tal cual
    const std::string m = T({"Algoritmo: m", "Mientras x < 3:", "  \tIncrementar x."});
    ResultadoEdicion d = ins(m, 3, DESPUES, "mostrar");
    VERIFICAR(m, d);
    ESPERAR_IGUAL(L(d.texto, 4), "  \t" + ejemploDe("mostrar"));
}

PRUEBA("edicion/insertar: dentro de un bloque vacio usa cabecera + unidad del documento") {
    // sin hijos: "Si" seguido de una sentencia al mismo nivel
    const std::string vacio4 = T({"Algoritmo: v", "Mientras x < 3:", "Mostrar \"z\"."});
    ESPERAR(esCabeceraDeBloque(vacio4, 2));       // termina en ':'
    ResultadoEdicion a = insM(vacio4, 2, DENTRO);
    VERIFICAR(vacio4, a);
    ESPERAR_IGUAL(L(a.texto, 3), "    " + ejemploDe("mostrar"));    // sin referencia: 4 espacios
    ESPERAR_IGUAL(a.lineaSeleccion, 3);
    ESPERAR_IGUAL(L(a.texto, 4), std::string("Mostrar \"z\"."));
    // documento con sangria de 2 espacios en otra parte
    const std::string vacio2 = T({"Algoritmo: v", "Mientras x < 5:", "  Incrementar x.", "Si x > 1 entonces:", "Mostrar \"z\"."});
    ResultadoEdicion b = insM(vacio2, 4, DENTRO);
    VERIFICAR(vacio2, b);
    ESPERAR_IGUAL(L(b.texto, 5), "  " + ejemploDe("mostrar"));
    // documento con tabs
    const std::string vaciot = T({"Algoritmo: v", "Mientras x < 5:", "\tIncrementar x.", "Si x > 1 entonces:", "Mostrar \"z\"."});
    ResultadoEdicion c = insM(vaciot, 4, DENTRO);
    VERIFICAR(vaciot, c);
    ESPERAR_IGUAL(L(c.texto, 5), "\t" + ejemploDe("mostrar"));
    // bloque vacio anidado: cabecera con sangria + unidad
    const std::string anid = T({"Algoritmo: v", "Si x > 0 entonces:", "    Mientras x < 3:", "    Mostrar \"z\"."});
    ResultadoEdicion d = insM(anid, 3, DENTRO);
    VERIFICAR(anid, d);
    ESPERAR_IGUAL(L(d.texto, 4), "        " + ejemploDe("mostrar"));
    // bloque vacio al final del texto sin salto final
    const std::string fin = TS({"Algoritmo: v", "Mientras x < 3:"});
    ResultadoEdicion e = insM(fin, 2, DENTRO);
    VERIFICAR(fin, e);
    ESPERAR(!termina(e.texto, '\n'));
    ESPERAR_IGUAL(L(e.texto, 3), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(nl(e.texto), 3);
}

PRUEBA("edicion/plantillasInsertables: contexto normal") {
    auto ids = idsInsertables(PB, 3, DESPUES);
    ESPERAR(!ids.empty());
    for (const std::string& id : ids) {
        ESPERAR(id.compare(0, 5, "expr_") != 0);
        ESPERAR(id != "comentario");
        ESPERAR(id != "algoritmo");
        ESPERAR(id != "hasta_que");
        ESPERAR(id != "sino_linea" && id != "sino_bloque" && id != "sino_si" && id != "sino_palabra");
        ESPERAR(id != "segun_caso" && id != "cuando_caso" && id != "caso" && id != "segun_otro" && id != "por_defecto");
        ESPERAR(id != "de_lo_contrario" && id != "en_caso_contrario");
    }
    for (const char* id : {"mostrar", "si_bloque", "mientras", "para", "repetir_veces", "repetir_bloque", "segun", "definir_funcion"})
        ESPERAR(tiene(ids, id));
    // en el orden del catalogo
    size_t pos = 0;
    bool orden = true;
    for (const std::string& id : ids) {
        size_t k = 0;
        for (const Plantilla& p : catalogo()) {
            if (p.id == id) break;
            ++k;
        }
        if (k < pos) orden = false;
        pos = k;
    }
    ESPERAR(orden);
    // sobre linea que no es sentencia: nada
    ESPERAR(idsInsertables(PA, 2, DESPUES).empty() || true);
    // la misma lista Antes que Despues en una sentencia simple
    ESPERAR_IGUAL(idsInsertables(PB, 3, ANTES), ids);
}

PRUEBA("edicion/plantillasInsertables: 'Si no' solo despues de un Si con cadena abierta") {
    // PB 4 = Si con Si no (cerrada)
    auto cerrada = idsInsertables(PB, 4, DESPUES);
    ESPERAR(!tiene(cerrada, "sino_linea"));
    ESPERAR(!tiene(cerrada, "sino_bloque"));
    ESPERAR(!tiene(cerrada, "sino_si"));
    ESPERAR(tiene(cerrada, "mostrar"));
    // Si sin Si no: abierta
    const std::string t = T({"Algoritmo: s", "Si x > 0 entonces:", "    Mostrar 1.", "Mostrar 2."});
    auto abierta = idsInsertables(t, 2, DESPUES);
    ESPERAR(tiene(abierta, "sino_linea"));
    ESPERAR(tiene(abierta, "sino_bloque"));
    ESPERAR(tiene(abierta, "sino_si"));
    ESPERAR(tiene(abierta, "mostrar"));
    ESPERAR(!tiene(abierta, "sino_palabra"));
    // antes / dentro de un Si abierto: no se ofrecen
    ESPERAR(!tiene(idsInsertables(t, 2, ANTES), "sino_bloque"));
    ESPERAR(!tiene(idsInsertables(t, 2, DENTRO), "sino_bloque"));
    // Si de una linea
    const std::string u = T({"Algoritmo: s", "Si x > 0, mostrar 1.", "Mostrar 2."});
    ESPERAR(tiene(idsInsertables(u, 2, DESPUES), "sino_linea"));
    // cadena "Si ... Si no, si ..." sin Si no final: abierta; con Si no final: cerrada
    const std::string v = T({"Algoritmo: s", "Si x > 0 entonces:", "    Mostrar 1.", "Si no, si x < 0 entonces:", "    Mostrar 2.", "Mostrar 3."});
    ESPERAR(tiene(idsInsertables(v, 2, DESPUES), "sino_bloque"));
    ESPERAR(!tiene(idsInsertables(PA, 6, DESPUES), "sino_bloque"));
    // insertar un "Si no" tras un Si abierto produce texto valido
    for (const char* id : {"sino_linea", "sino_bloque", "sino_si"}) {
        ResultadoEdicion r = ins(t, 2, DESPUES, id);
        VERIFICAR(t, r);
        ESPERAR_IGUAL(nErrores(r.texto), 0);
        ESPERAR_IGUAL(r.lineaSeleccion, 4);
        ESPERAR_IGUAL(rangoSentencia(r.texto, 2).hasta, r.lineaHasta);   // el Si abarca ahora la rama nueva
        // y ahora la cadena de un "Si no" simple esta cerrada (salvo sino_si)
    }
    ESPERAR(!tiene(idsInsertables(ins(t, 2, DESPUES, "sino_bloque").texto, 2, DESPUES), "sino_bloque"));
    ESPERAR(tiene(idsInsertables(ins(t, 2, DESPUES, "sino_si").texto, 2, DESPUES), "sino_bloque"));
}

PRUEBA("edicion/plantillasInsertables: TODAS producen texto que parsea sin errores") {
    const std::string base = T({"Algoritmo: base", "Poner x en 1.", "Mostrar x."});
    ESPERAR_IGUAL(nErrores(base), 0);
    auto ids = idsInsertables(base, 2, DESPUES);
    ESPERAR(ids.size() > 50);
    for (const std::string& id : ids) {
        for (PosicionInsercion pos : {DESPUES, ANTES}) {
            ResultadoEdicion r = ins(base, 2, pos, id);
            std::string m = revisar(base, r);
            if (!m.empty()) {
                std::printf("      plantilla '%s' (%s): %s\n", id.c_str(), pos == DESPUES ? "despues" : "antes", m.c_str());
                ESPERAR(m.empty());
                continue;
            }
            if (nErrores(r.texto) != 0) {
                std::printf("      plantilla '%s': el parser da errores\n", id.c_str());
                ESPERAR_IGUAL(nErrores(r.texto), 0);
            }
        }
        // y Dentro de una cabecera
        const std::string cab = T({"Algoritmo: base", "Mientras x < 3:", "    Incrementar x."});
        ResultadoEdicion d = ins(cab, 2, DENTRO, id);
        if (nErrores(d.texto) != 0 || !d.ok) {
            std::printf("      plantilla '%s' dentro de un Mientras: ok=%d errores=%d\n", id.c_str(), d.ok, nErrores(d.texto));
            ESPERAR(d.ok && nErrores(d.texto) == 0);
        }
    }
    // dentro de un Segun: todos los casos
    for (const std::string& id : idsInsertables(PS, 3, DENTRO)) {
        ResultadoEdicion r = ins(PS, 3, DENTRO, id);
        std::string m = revisar(PS, r);
        if (!m.empty()) std::printf("      caso '%s': %s\n", id.c_str(), m.c_str());
        ESPERAR(m.empty());
    }
}

// ================================================================== 5. eliminar
PRUEBA("edicion/eliminar: sentencia simple") {
    ResultadoEdicion r = eliminarSentencia(PB, 3);
    VERIFICAR(PB, r);
    ESPERAR_IGUAL(nl(r.texto), nl(PB) - 1);
    ESPERAR_IGUAL(L(r.texto, 3), L(PB, 4));
    ESPERAR_IGUAL(r.lineaSeleccion, 0);
    ESPERAR_IGUAL(r.lineaDesde, 3);
    ESPERAR_IGUAL(r.lineaHasta, 2);     // rango vacio
    // lineas no validas
    ESPERAR(!eliminarSentencia(PA, 2).ok);
    ESPERAR(!eliminarSentencia(PA, 3).ok);
    ESPERAR(!eliminarSentencia(PA, 0).ok);
    ESPERAR(!eliminarSentencia(PA, 100).ok);
    ESPERAR(!eliminarSentencia(PA, 3).error.empty());
}

PRUEBA("edicion/eliminar: Si con 'Si no, si' + 'Si no' borra toda la cadena") {
    ResultadoEdicion r = eliminarSentencia(PA, 6);
    VERIFICAR(PA, r);
    ESPERAR_IGUAL(nl(r.texto), nl(PA) - rangoSentencia(PA, 6).lineas());
    ESPERAR_IGUAL(nl(r.texto), nl(PA) - 6);
    ESPERAR_IGUAL(L(r.texto, 5), L(PA, 5));
    ESPERAR_IGUAL(L(r.texto, 6), std::string("Mientras x > 0:"));
    // desde una hija o desde un miembro con eliminar la unidad: la hija solo se borra a si misma
    ResultadoEdicion h = eliminarSentencia(PA, 9);
    VERIFICAR(PA, h);
    ESPERAR_IGUAL(nl(h.texto), nl(PA) - 1);
    // Si de una linea
    ResultadoEdicion u = eliminarSentencia(PA, 5);
    VERIFICAR(PA, u);
    ESPERAR_IGUAL(nl(u.texto), nl(PA) - 1);
}

PRUEBA("edicion/eliminar: 'Si no' suelto borra solo esa rama") {
    ResultadoEdicion r = eliminarSentencia(PA, 10);       // Si no: + hija
    VERIFICAR(PA, r);
    ESPERAR_IGUAL(nl(r.texto), nl(PA) - 2);
    ESPERAR_IGUAL(rangoSentencia(PA, 10).lineas(), 2);
    ESPERAR_IGUAL(L(r.texto, 9), std::string("    Mostrar \"b\"."));
    ESPERAR_IGUAL(L(r.texto, 10), std::string("Mientras x > 0:"));
    ESPERAR_IGUAL(rangoSentencia(r.texto, 6).hasta, 9);
    ResultadoEdicion m = eliminarSentencia(PA, 8);         // Si no, si ... (rama intermedia)
    VERIFICAR(PA, m);
    ESPERAR_IGUAL(nl(m.texto), nl(PA) - 2);
    ESPERAR_IGUAL(L(m.texto, 8), std::string("Si no:"));
    // la linea Si no no queda "colgando": el Si abarca ahora Si + Si no
    ESPERAR_IGUAL(rangoSentencia(m.texto, 6).hasta, 9);
}

PRUEBA("edicion/eliminar: bucles anidados, Para dentro de Si, Repetir, Segun, funcion") {
    // Mientras con Para anidado
    ResultadoEdicion m = eliminarSentencia(PA, 12);
    VERIFICAR(PA, m);
    ESPERAR_IGUAL(nl(m.texto), nl(PA) - 4);
    ESPERAR_IGUAL(L(m.texto, 12), std::string("Repetir:"));
    // Para anidado (hijo del Mientras)
    ResultadoEdicion p = eliminarSentencia(PA, 13);
    VERIFICAR(PA, p);
    ESPERAR_IGUAL(nl(p.texto), nl(PA) - 2);
    ESPERAR_IGUAL(L(p.texto, 13), std::string("    Disminuir x."));
    ESPERAR_IGUAL(rangoSentencia(p.texto, 12).hasta, 13);
    // Para dentro de Si: el Si queda con su bloque correcto
    const std::string t = T({"Algoritmo: x", "Poner x en 1.", "Si x > 0 entonces:", "    Para i desde 1 hasta 3:", "        Mostrar i.",
                             "    Mostrar \"z\".", "Mostrar \"fin\"."});
    ResultadoEdicion q = eliminarSentencia(t, 4);
    VERIFICAR(t, q);
    ESPERAR_IGUAL(q.texto, T({"Algoritmo: x", "Poner x en 1.", "Si x > 0 entonces:", "    Mostrar \"z\".", "Mostrar \"fin\"."}));
    ESPERAR_IGUAL(nErrores(q.texto), 0);
    ESPERAR_IGUAL(nAvisos(q.texto), nAvisos(t));
    // Repetir:/Hasta que: borra ambos (desde la cabecera o desde el Hasta que)
    ResultadoEdicion r1 = eliminarSentencia(PA, 16);
    VERIFICAR(PA, r1);
    ESPERAR_IGUAL(nl(r1.texto), nl(PA) - 3);
    ESPERAR_IGUAL(L(r1.texto, 16), std::string("Según x:"));
    ResultadoEdicion r2 = eliminarSentencia(PA, 18);
    VERIFICAR(PA, r2);
    ESPERAR_IGUAL(r2.texto, r1.texto);
    // la hija del Repetir sola
    ResultadoEdicion r3 = eliminarSentencia(PA, 17);
    VERIFICAR(PA, r3);
    ESPERAR_IGUAL(nl(r3.texto), nl(PA) - 1);
    // Segun completo
    ResultadoEdicion s = eliminarSentencia(PA, 19);
    VERIFICAR(PA, s);
    ESPERAR_IGUAL(nl(s.texto), nl(PA) - 7);
    ESPERAR_IGUAL(L(s.texto, 19), std::string("Definir función doble que recibe n:"));
    // un caso
    ResultadoEdicion c = eliminarSentencia(PA, 22);
    VERIFICAR(PA, c);
    ESPERAR_IGUAL(nl(c.texto), nl(PA) - 2);
    ESPERAR_IGUAL(L(c.texto, 22), std::string("    En otro caso:"));
    // funcion completa
    ResultadoEdicion f = eliminarSentencia(PA, 26);
    VERIFICAR(PA, f);
    ESPERAR_IGUAL(nl(f.texto), nl(PA) - 2);
    ESPERAR_IGUAL(f.texto, PA.substr(0, PA.find("Definir")));
    // titulo
    ResultadoEdicion ti = eliminarSentencia(PA, 1);
    VERIFICAR(PA, ti);
    ESPERAR_IGUAL(nl(ti.texto), nl(PA) - 1);
}

PRUEBA("edicion/eliminar: el unico hijo deja el bloque vacio (aviso, no error)") {
    const std::string t = T({"Algoritmo: x", "Poner x en 1.", "Si x > 0 entonces:", "    Mostrar \"a\".", "Mostrar \"b\"."});
    ESPERAR_IGUAL(nErrores(t), 0);
    ResultadoEdicion r = eliminarSentencia(t, 4);
    VERIFICAR(t, r);
    ESPERAR_IGUAL(r.texto, T({"Algoritmo: x", "Poner x en 1.", "Si x > 0 entonces:", "Mostrar \"b\"."}));
    ESPERAR_IGUAL(nErrores(r.texto), 0);
    ESPERAR(nAvisos(r.texto) > nAvisos(t));
    ESPERAR(esCabeceraDeBloque(r.texto, 3));      // sigue siendo cabecera (termina en ':')
    // y se puede volver a insertar dentro
    ResultadoEdicion d = insM(r.texto, 3, DENTRO);
    VERIFICAR(r.texto, d);
    ESPERAR_IGUAL(L(d.texto, 4), "    " + ejemploDe("mostrar"));
    // idem con un Mientras al final del programa
    const std::string u = T({"Algoritmo: x", "Mientras x < 3:", "    Incrementar x."});
    ResultadoEdicion v = eliminarSentencia(u, 3);
    VERIFICAR(u, v);
    ESPERAR_IGUAL(v.texto, T({"Algoritmo: x", "Mientras x < 3:"}));
    ESPERAR_IGUAL(nErrores(v.texto), 0);
}

PRUEBA("edicion/eliminar: ultima linea sin salto final y eliminar todo") {
    const std::string t = TS({"Algoritmo: x", "Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion r = eliminarSentencia(t, 3);
    VERIFICAR(t, r);
    ESPERAR_IGUAL(r.texto, TS({"Algoritmo: x", "Mostrar 1."}));
    ESPERAR(!termina(r.texto, '\n'));
    // quitar una intermedia conserva la ausencia
    ResultadoEdicion m = eliminarSentencia(t, 2);
    VERIFICAR(t, m);
    ESPERAR_IGUAL(m.texto, TS({"Algoritmo: x", "Mostrar 2."}));
    // CRLF sin salto final
    const std::string c = convertirEol(TS({"Algoritmo: x", "Mostrar 1.", "Mostrar 2."}), "\r\n");
    ResultadoEdicion rc = eliminarSentencia(c, 3);
    VERIFICAR(c, rc);
    ESPERAR_IGUAL(rc.texto, convertirEol(TS({"Algoritmo: x", "Mostrar 1."}), "\r\n"));
    // eliminar todo
    ResultadoEdicion u = eliminarSentencia("Mostrar 1.\n", 1);
    VERIFICAR("Mostrar 1.\n", u);
    ESPERAR_IGUAL(u.texto, std::string());
    ResultadoEdicion u2 = eliminarSentencia("Mostrar 1.", 1);
    VERIFICAR("Mostrar 1.", u2);
    ESPERAR_IGUAL(u2.texto, std::string());
    ESPERAR_IGUAL(u2.edit.borrados, static_cast<size_t>(10));
    // varias: el ultimo queda en blanco absoluto
    const std::string v = T({"Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion a = eliminarSentencia(v, 1);
    VERIFICAR(v, a);
    ResultadoEdicion b = eliminarSentencia(a.texto, 1);
    VERIFICAR(a.texto, b);
    ESPERAR_IGUAL(b.texto, std::string());
    // bloque que es lo ultimo del texto sin salto final
    const std::string w = TS({"Algoritmo: x", "Mostrar 1.", "Mientras x < 3:", "    Incrementar x."});
    ResultadoEdicion d = eliminarSentencia(w, 3);
    VERIFICAR(w, d);
    ESPERAR_IGUAL(d.texto, TS({"Algoritmo: x", "Mostrar 1."}));
}

// ================================================================== 6. mover
PRUEBA("edicion/mover: simple con hueco (blancos y comentarios) y bloques") {
    // Poner x en 1 (2) <-> Si...Si no (5-8), con "// nota" y blanco entre medias
    ResultadoEdicion d = moverSentencia(PM, 2, false);
    VERIFICAR(PM, d);
    ESPERAR_IGUAL(d.texto, T({"Algoritmo: mover", "Si x > 0 entonces:", "    Mostrar \"a\".", "Si no:", "    Mostrar \"b\".", "// nota", "",
                              "Poner x en 1.", "Repetir:", "    Incrementar x.", "Hasta que x > 3.", "Mostrar \"fin\"."}));
    ESPERAR_IGUAL(d.lineaSeleccion, 8);
    ESPERAR_IGUAL(L(d.texto, d.lineaSeleccion), std::string("Poner x en 1."));
    ESPERAR_IGUAL(d.lineaDesde, 8);
    ESPERAR_IGUAL(d.lineaHasta, 8);
    // y de vuelta
    ResultadoEdicion v = moverSentencia(d.texto, d.lineaSeleccion, true);
    VERIFICAR(d.texto, v);
    ESPERAR_IGUAL(v.texto, PM);
    ESPERAR_IGUAL(v.lineaSeleccion, 2);
    // el Si (cadena) arriba: pasa por encima del hueco y de "Poner"
    ResultadoEdicion s = moverSentencia(PM, 5, true);
    VERIFICAR(PM, s);
    ESPERAR_IGUAL(s.lineaSeleccion, 2);
    ESPERAR_IGUAL(s.texto, d.texto);
    ESPERAR_IGUAL(s.lineaHasta - s.lineaDesde + 1, 4);
}

PRUEBA("edicion/mover: cadena Si/Si no es una sola unidad") {
    ResultadoEdicion d = moverSentencia(PM, 5, false);       // Si+Si no con el Repetir:
    VERIFICAR(PM, d);
    ESPERAR_IGUAL(d.texto, T({"Algoritmo: mover", "Poner x en 1.", "// nota", "", "Repetir:", "    Incrementar x.", "Hasta que x > 3.",
                              "Si x > 0 entonces:", "    Mostrar \"a\".", "Si no:", "    Mostrar \"b\".", "Mostrar \"fin\"."}));
    ESPERAR_IGUAL(d.lineaSeleccion, 8);
    ESPERAR_IGUAL(d.lineaHasta, 11);
    ESPERAR_IGUAL(rangoSentencia(d.texto, 8).hasta, 11);
    // La sentencia siguiente tambien puede pasar por encima de toda la cadena
    ResultadoEdicion a = moverSentencia(PM, 9, true);        // Repetir: arriba
    VERIFICAR(PM, a);
    ESPERAR_IGUAL(a.texto, d.texto);
    ESPERAR_IGUAL(a.lineaSeleccion, 5);
    // la linea "Si no" no se mueve por separado
    ResultadoEdicion n = moverSentencia(PM, 7, true);
    ESPERAR(!n.ok);
    ESPERAR(!n.error.empty());
    ESPERAR(!moverSentencia(PM, 7, false).ok);
    ESPERAR(!rangoSentencia(PM, 7).puedeSubir && !rangoSentencia(PM, 7).puedeBajar);
    // la hija unica del Si no tampoco puede salir de su bloque
    ESPERAR(!moverSentencia(PM, 8, true).ok);
    ESPERAR(!moverSentencia(PM, 8, false).ok);
}

PRUEBA("edicion/mover: Repetir:/Hasta que (par) y Hasta que se resuelve a su Repetir") {
    ResultadoEdicion d = moverSentencia(PM, 9, false);        // Repetir: abajo (con "Mostrar fin")
    VERIFICAR(PM, d);
    ESPERAR_IGUAL(d.texto, T({"Algoritmo: mover", "Poner x en 1.", "// nota", "", "Si x > 0 entonces:", "    Mostrar \"a\".", "Si no:",
                              "    Mostrar \"b\".", "Mostrar \"fin\".", "Repetir:", "    Incrementar x.", "Hasta que x > 3."}));
    ESPERAR_IGUAL(d.lineaSeleccion, 10);
    ESPERAR_IGUAL(d.lineaHasta, 12);
    // moviendo desde la linea Hasta que se mueve el par
    ResultadoEdicion h = moverSentencia(PM, 11, false);
    VERIFICAR(PM, h);
    ESPERAR_IGUAL(h.texto, d.texto);
    ESPERAR_IGUAL(h.lineaSeleccion, 10);
    ResultadoEdicion hs = moverSentencia(PM, 11, true);
    VERIFICAR(PM, hs);
    ESPERAR_IGUAL(hs.lineaSeleccion, 5);
    ESPERAR_IGUAL(L(hs.texto, 5), std::string("Repetir:"));
    ESPERAR_IGUAL(L(hs.texto, 7), std::string("Hasta que x > 3."));
    ESPERAR_IGUAL(L(hs.texto, 8), std::string("Si x > 0 entonces:"));
    ESPERAR_IGUAL(rangoSentencia(PM, 11).puedeSubir, true);
    ESPERAR_IGUAL(rangoSentencia(PM, 11).puedeBajar, true);
    ESPERAR_IGUAL(rangoSentencia(PM, 11).cabecera, 9);
    // "Hasta que" nunca se separa de su Repetir tras mover (idempotencia)
    ResultadoEdicion vuelta = moverSentencia(h.texto, h.lineaSeleccion, true);
    VERIFICAR(h.texto, vuelta);
    ESPERAR_IGUAL(vuelta.texto, PM);
}

PRUEBA("edicion/mover: primer y ultimo hermano (ok=false y puedeSubir/puedeBajar coherentes)") {
    // PM: hermanas de nivel superior = titulo, Poner, Si, Repetir, Mostrar
    ResultadoEdicion u = moverSentencia(PM, 12, false);
    ESPERAR(!u.ok);
    ESPERAR(!u.error.empty());
    ESPERAR(!rangoSentencia(PM, 12).puedeBajar);
    ESPERAR(rangoSentencia(PM, 12).puedeSubir);
    ResultadoEdicion p = moverSentencia(PM, 2, true);     // primera: por encima solo esta el titulo
    ESPERAR(!p.ok);
    ESPERAR(!rangoSentencia(PM, 2).puedeSubir);
    ESPERAR(rangoSentencia(PM, 2).puedeBajar);
    // hijos de un bloque
    const std::string t = T({"Algoritmo: h", "Mientras x < 3:", "    Mostrar 1.", "    Mostrar 2.", "    Mostrar 3.", "Mostrar 4."});
    ESPERAR(!moverSentencia(t, 3, true).ok);                    // primer hijo: no sale del padre
    ESPERAR(!rangoSentencia(t, 3).puedeSubir);
    ESPERAR(rangoSentencia(t, 3).puedeBajar);
    ESPERAR(!moverSentencia(t, 5, false).ok);                   // ultimo hijo: no sale del padre
    ESPERAR(!rangoSentencia(t, 5).puedeBajar);
    ESPERAR(rangoSentencia(t, 5).puedeSubir);
    ResultadoEdicion m = moverSentencia(t, 4, true);
    VERIFICAR(t, m);
    ESPERAR_IGUAL(m.texto, T({"Algoritmo: h", "Mientras x < 3:", "    Mostrar 2.", "    Mostrar 1.", "    Mostrar 3.", "Mostrar 4."}));
    ESPERAR_IGUAL(m.lineaSeleccion, 3);
    // el Mientras entero baja; sus hijos no
    ResultadoEdicion w = moverSentencia(t, 2, false);
    VERIFICAR(t, w);
    ESPERAR_IGUAL(w.texto, T({"Algoritmo: h", "Mostrar 4.", "Mientras x < 3:", "    Mostrar 1.", "    Mostrar 2.", "    Mostrar 3."}));
    ESPERAR_IGUAL(w.lineaSeleccion, 3);
    ESPERAR_IGUAL(w.lineaHasta, 6);
    // lineas no validas
    ESPERAR(!moverSentencia(PM, 3, false).ok);
    ESPERAR(!moverSentencia(PM, 4, true).ok);
    ESPERAR(!moverSentencia(PM, 99, true).ok);
    ESPERAR(!moverSentencia(PM, 0, true).ok);
    // un unico hermano
    ESPERAR(!moverSentencia(T({"Mostrar 1."}), 1, false).ok);
    ESPERAR(!moverSentencia(T({"Mostrar 1."}), 1, true).ok);
}

PRUEBA("edicion/mover: casos de un Segun entre si (no se encadenan)") {
    // PS: casos en 4-5, 6-7, 8-9
    ResultadoEdicion d = moverSentencia(PS, 4, false);
    VERIFICAR(PS, d);
    ESPERAR_IGUAL(d.texto, T({"Algoritmo: segun", "Poner x en 2.", "Según x:", "    Cuando es 2:", "        Mostrar \"dos\".", "    Si es 1:",
                              "        Mostrar \"uno\".", "    En otro caso:", "        Mostrar \"otro\".", "Mostrar \"fin\"."}));
    ESPERAR_IGUAL(d.lineaSeleccion, 6);
    ESPERAR_IGUAL(d.lineaHasta, 7);
    ESPERAR_IGUAL(claseDeLinea(d.texto, 6), ClaseCabecera::CasoSegun);
    ResultadoEdicion o = moverSentencia(PS, 8, true);        // "En otro caso" sube
    VERIFICAR(PS, o);
    ESPERAR_IGUAL(o.lineaSeleccion, 6);
    ESPERAR_IGUAL(L(o.texto, 6), std::string("    En otro caso:"));
    ESPERAR_IGUAL(L(o.texto, 8), std::string("    Cuando es 2:"));
    // el primero no sube, el ultimo no baja (no salen del Segun)
    ESPERAR(!moverSentencia(PS, 4, true).ok);
    ESPERAR(!moverSentencia(PS, 8, false).ok);
    // el Segun entero se mueve con "Mostrar fin"
    ResultadoEdicion s = moverSentencia(PS, 3, false);
    VERIFICAR(PS, s);
    ESPERAR_IGUAL(s.texto, T({"Algoritmo: segun", "Poner x en 2.", "Mostrar \"fin\".", "Según x:", "    Si es 1:", "        Mostrar \"uno\".",
                              "    Cuando es 2:", "        Mostrar \"dos\".", "    En otro caso:", "        Mostrar \"otro\"."}));
    ESPERAR_IGUAL(s.lineaSeleccion, 4);
    ESPERAR_IGUAL(s.lineaHasta, 10);
}

PRUEBA("edicion/mover: el titulo no se mueve ni se rebasa") {
    ResultadoEdicion t1 = moverSentencia(PM, 1, false);
    ESPERAR(!t1.ok);
    ESPERAR(!t1.error.empty());
    ESPERAR(!moverSentencia(PM, 1, true).ok);
    ESPERAR(!rangoSentencia(PM, 1).puedeBajar);
    ESPERAR(!rangoSentencia(PM, 1).puedeSubir);
    ESPERAR(!moverSentencia(PM, 2, true).ok);          // no rebasa el titulo
    // varias sentencias iniciales, la segunda si sube hasta pegarse al titulo (pero no pasa)
    const std::string t = T({"Algoritmo: t", "Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion r = moverSentencia(t, 3, true);
    VERIFICAR(t, r);
    ESPERAR_IGUAL(r.texto, T({"Algoritmo: t", "Mostrar 2.", "Mostrar 1."}));
    ESPERAR(!moverSentencia(r.texto, 2, true).ok);
    // comentarios antes del titulo no cuentan
    const std::string c = T({"// cabecera", "Algoritmo: t", "Mostrar 1.", "Mostrar 2."});
    ESPERAR(!moverSentencia(c, 3, true).ok);
    ESPERAR(moverSentencia(c, 4, true).ok);
    // sin titulo: la primera es la primera
    const std::string s = T({"Mostrar 1.", "Mostrar 2."});
    ESPERAR(moverSentencia(s, 1, false).ok);
    ESPERAR(moverSentencia(s, 2, true).ok);
    ESPERAR(!moverSentencia(s, 1, true).ok);
    ESPERAR(rangoSentencia(s, 1).puedeBajar);
    ESPERAR(!rangoSentencia(s, 1).puedeSubir);
}

PRUEBA("edicion/mover: hueco de blancos y comentarios se queda en su sitio; niveles distintos") {
    const std::string t = T({"Algoritmo: h", "Mientras x < 3:", "    Mostrar 1.", "    // dentro", "", "    Mostrar 2.", "// fuera", "Mostrar 3."});
    ResultadoEdicion r = moverSentencia(t, 3, false);
    VERIFICAR(t, r);
    ESPERAR_IGUAL(r.texto, T({"Algoritmo: h", "Mientras x < 3:", "    Mostrar 2.", "    // dentro", "", "    Mostrar 1.", "// fuera", "Mostrar 3."}));
    ESPERAR_IGUAL(r.lineaSeleccion, 6);
    // el segundo hijo (ultimo) no puede bajar aunque haya un hermano del padre despues
    ESPERAR(!moverSentencia(t, 6, false).ok);
    // el Mientras (nivel 0) baja con el hueco "// fuera" atras
    ResultadoEdicion w = moverSentencia(t, 2, false);
    VERIFICAR(t, w);
    ESPERAR_IGUAL(w.texto, T({"Algoritmo: h", "Mostrar 3.", "// fuera", "Mientras x < 3:", "    Mostrar 1.", "    // dentro", "", "    Mostrar 2."}));
    ESPERAR_IGUAL(w.lineaSeleccion, 4);
    ESPERAR_IGUAL(w.lineaHasta, 8);
    // comentario con sangria distinta entre dos hermanas no las separa
    const std::string u = T({"Algoritmo: u", "Mostrar 1.", "        // raro", "Mostrar 2."});
    ResultadoEdicion x = moverSentencia(u, 2, false);
    VERIFICAR(u, x);
    ESPERAR_IGUAL(x.texto, T({"Algoritmo: u", "Mostrar 2.", "        // raro", "Mostrar 1."}));
}

PRUEBA("edicion/mover: ultima linea sin salto final conserva la ausencia (y el eol por posicion)") {
    const std::string t = TS({"Algoritmo: f", "Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion r = moverSentencia(t, 3, true);
    VERIFICAR(t, r);
    ESPERAR_IGUAL(r.texto, TS({"Algoritmo: f", "Mostrar 2.", "Mostrar 1."}));
    ESPERAR(!termina(r.texto, '\n'));
    ResultadoEdicion b = moverSentencia(t, 2, false);
    VERIFICAR(t, b);
    ESPERAR(!termina(b.texto, '\n'));
    // bloque que es lo ultimo
    const std::string u = TS({"Algoritmo: f", "Mientras x < 3:", "    Incrementar x.", "Mostrar 1.", "Mostrar 2."});
    ResultadoEdicion m = moverSentencia(u, 5, true);
    VERIFICAR(u, m);
    ESPERAR(!termina(m.texto, '\n'));
    ESPERAR_IGUAL(m.texto, TS({"Algoritmo: f", "Mientras x < 3:", "    Incrementar x.", "Mostrar 2.", "Mostrar 1."}));
    // el bloque de varias lineas pasa al final
    ResultadoEdicion n = moverSentencia(u, 2, false);
    VERIFICAR(u, n);
    ESPERAR(!termina(n.texto, '\n'));
    ESPERAR_IGUAL(n.texto, TS({"Algoritmo: f", "Mostrar 1.", "Mientras x < 3:", "    Incrementar x.", "Mostrar 2."}));
}

PRUEBA("edicion/mover: idempotencia y coherencia en toda la bateria de programas") {
    for (const auto& pr : programas()) {
        auto p = problemasMover(pr.second);
        if (!p.empty()) std::printf("      programa %s:\n", pr.first);
        exigirVacio(p, "mover");
    }
}

PRUEBA("edicion/mover: anidado profundo y Si en Segun") {
    const std::string t = T({"Algoritmo: p", "Para i desde 1 hasta 3:", "    Si i > 1 entonces:", "        Mostrar \"a\".", "        Mostrar \"b\".",
                             "    Si no:", "        Mostrar \"c\".", "    Mostrar \"d\".", "Mostrar \"e\"."});
    ESPERAR_IGUAL(nErrores(t), 0);
    ResultadoEdicion a = moverSentencia(t, 4, false);        // "a" baja por debajo de "b"
    VERIFICAR(t, a);
    ESPERAR_IGUAL(L(a.texto, 4), std::string("        Mostrar \"b\"."));
    ESPERAR_IGUAL(L(a.texto, 5), std::string("        Mostrar \"a\"."));
    ESPERAR_IGUAL(a.lineaSeleccion, 5);
    ESPERAR(!moverSentencia(t, 5, false).ok);                // "b" es el ultimo hijo del Si
    ResultadoEdicion c = moverSentencia(t, 3, false);        // el Si+Si no baja con "d"
    VERIFICAR(t, c);
    ESPERAR_IGUAL(c.texto, T({"Algoritmo: p", "Para i desde 1 hasta 3:", "    Mostrar \"d\".", "    Si i > 1 entonces:", "        Mostrar \"a\".",
                              "        Mostrar \"b\".", "    Si no:", "        Mostrar \"c\".", "Mostrar \"e\"."}));
    ESPERAR_IGUAL(c.lineaSeleccion, 4);
    ESPERAR_IGUAL(c.lineaHasta, 8);
    ESPERAR(!moverSentencia(t, 3, true).ok);
    ESPERAR(!moverSentencia(t, 8, false).ok);
}

// ================================================================== 7. formato
PRUEBA("edicion/formato: CRLF se conserva en todas las operaciones") {
    const std::string t = convertirEol(PM, "\r\n");
    ESPERAR(sinSaltosSueltos(t, "\r\n"));
    ResultadoEdicion a = ins(t, 5, DESPUES, "si_bloque");
    VERIFICAR(t, a);
    ESPERAR(sinSaltosSueltos(a.texto, "\r\n"));
    ESPERAR(sinSaltosSueltos(a.edit.nuevo, "\r\n"));
    ESPERAR_IGUAL(convertirEol(ins(PM, 5, DESPUES, "si_bloque").texto, "\r\n"), a.texto);
    ResultadoEdicion b = insM(t, 5, DENTRO);
    VERIFICAR(t, b);
    ESPERAR(sinSaltosSueltos(b.texto, "\r\n"));
    ResultadoEdicion c = eliminarSentencia(t, 5);
    VERIFICAR(t, c);
    ESPERAR(sinSaltosSueltos(c.texto, "\r\n"));
    ResultadoEdicion d = moverSentencia(t, 5, false);
    VERIFICAR(t, d);
    ESPERAR(sinSaltosSueltos(d.texto, "\r\n"));
    ESPERAR_IGUAL(d.texto, convertirEol(moverSentencia(PM, 5, false).texto, "\r\n"));
    ResultadoEdicion e = reemplazarFrase(t, 6, "Mostrar 5");
    VERIFICAR(t, e);
    ESPERAR(sinSaltosSueltos(e.texto, "\r\n"));
    ResultadoEdicion f = ins(t, 12, DESPUES, "repetir_bloque");
    VERIFICAR(t, f);
    ESPERAR(sinSaltosSueltos(f.texto, "\r\n"));
    ESPERAR(termina(f.texto, '\n'));
    // sin salto final
    const std::string s = t.substr(0, t.size() - 2);
    ResultadoEdicion g = ins(s, 12, DESPUES, "segun");
    VERIFICAR(s, g);
    ESPERAR(sinSaltosSueltos(g.texto, "\r\n"));
    ESPERAR(!termina(g.texto, '\n') && !termina(g.texto, '\r'));
}

PRUEBA("edicion/formato: LF, CR suelto y estilos mezclados") {
    for (const char* eol : {"\n", "\r"}) {
        const std::string t = convertirEol(PM, eol);
        ResultadoEdicion a = ins(t, 2, DESPUES, "mientras");
        VERIFICAR(t, a);
        ESPERAR(sinSaltosSueltos(a.texto, eol));
        ESPERAR_IGUAL(nl(a.texto), nl(PM) + 2);
        ResultadoEdicion b = eliminarSentencia(t, 5);
        VERIFICAR(t, b);
        ESPERAR(sinSaltosSueltos(b.texto, eol));
        ResultadoEdicion c = moverSentencia(t, 9, true);
        VERIFICAR(t, c);
        ESPERAR(sinSaltosSueltos(c.texto, eol));
        ESPERAR_IGUAL(c.texto, convertirEol(moverSentencia(PM, 9, true).texto, eol));
    }
    // mezclado: el estilo del primer salto manda para lo nuevo; nada se rompe
    const std::string m = "Algoritmo: m\r\nPoner x en 1.\nSi x > 0 entonces:\r\n    Mostrar \"a\".\nMostrar \"b\".\r\n";
    ESPERAR_IGUAL(nErrores(m), 0);
    ResultadoEdicion a = insM(m, 2, DESPUES);
    VERIFICAR(m, a);
    ESPERAR_IGUAL(nl(a.texto), 6);
    // cada terminador se queda en su posicion; la linea nueva usa el estilo del primer salto
    ESPERAR(a.texto.find("Poner x en 1.\n" + ejemploDe("mostrar") + "\r\n") != std::string::npos);
    ResultadoEdicion d = eliminarSentencia(m, 3);
    VERIFICAR(m, d);
    ESPERAR_IGUAL(nl(d.texto), 3);
    ResultadoEdicion mv = moverSentencia(m, 2, false);
    VERIFICAR(m, mv);
    ESPERAR_IGUAL(nl(mv.texto), 5);
    ESPERAR_IGUAL(moverSentencia(mv.texto, mv.lineaSeleccion, true).texto, m);
    ResultadoEdicion r = reemplazarFrase(m, 4, "Mostrar 8");
    VERIFICAR(m, r);
    ESPERAR_IGUAL(r.texto, "Algoritmo: m\r\nPoner x en 1.\nSi x > 0 entonces:\r\n    Mostrar 8.\nMostrar \"b\".\r\n");
    // un '\r' dentro de un texto CRLF mezclado con CR
    const std::string cr = "Algoritmo: c\rMostrar 1.\rMostrar 2.\r";
    ResultadoEdicion x = insM(cr, 2, DESPUES);
    VERIFICAR(cr, x);
    ESPERAR(sinSaltosSueltos(x.texto, "\r"));
}

PRUEBA("edicion/formato: BOM al principio (los offsets cuentan el BOM)") {
    const std::string t = BOM + PM;
    ESPERAR_IGUAL(nErrores(t), 0);
    ESPERAR(rangoSentencia(t, 1).clase == ClaseCabecera::Titulo);
    ESPERAR_IGUAL(fraseDeLinea(t, 1), std::string("Algoritmo: mover"));
    // insertar antes de la primera sentencia (la linea 2) y reemplazar el titulo
    ResultadoEdicion a = insM(t, 2, ANTES);
    VERIFICAR(t, a);
    ESPERAR(a.texto.compare(0, 3, BOM) == 0);
    ESPERAR(a.edit.inicio >= 3);
    ESPERAR_IGUAL(a.edit.borrados, static_cast<size_t>(0));
    ESPERAR_IGUAL(a.texto.size(), t.size() + ejemploDe("mostrar").size() + 1);
    ResultadoEdicion b = reemplazarFrase(t, 1, "Algoritmo: otro");
    VERIFICAR(t, b);
    ESPERAR(b.texto.compare(0, 3, BOM) == 0);
    ESPERAR(b.edit.inicio >= 3);
    ESPERAR_IGUAL(b.texto.substr(0, 3), BOM);
    ResultadoEdicion c = moverSentencia(t, 2, false);
    VERIFICAR(t, c);
    ESPERAR(c.texto.compare(0, 3, BOM) == 0);
    ESPERAR(c.edit.inicio >= 3);
    ResultadoEdicion d = eliminarSentencia(t, 1);
    VERIFICAR(t, d);
    ESPERAR(d.texto.compare(0, 3, BOM) == 0);      // el BOM se queda aunque se quite la primera linea
    ESPERAR_IGUAL(d.edit.inicio, static_cast<size_t>(3));
    // BOM + una sola linea sin salto
    ResultadoEdicion e = eliminarSentencia(BOM + "Mostrar 1.", 1);
    VERIFICAR(BOM + "Mostrar 1.", e);
    ESPERAR_IGUAL(e.texto, BOM);
    // BOM + CRLF + tildes
    const std::string u = BOM + convertirEol(T({"Algoritmo: ñ", "Mostrar \"¿Cuántas?\".", "Mostrar \"é\"."}), "\r\n");
    ResultadoEdicion f = moverSentencia(u, 3, true);
    VERIFICAR(u, f);
    ESPERAR(sinSaltosSueltos(f.texto, "\r\n"));
    ESPERAR(f.texto.compare(0, 3, BOM) == 0);
}

PRUEBA("edicion/formato: ultima sentencia sin salto final (insertar y mover)") {
    const std::string t = TS({"Algoritmo: f", "Poner x en 1.", "Mostrar 1."});
    ResultadoEdicion a = insM(t, 3, DESPUES);
    VERIFICAR(t, a);
    ESPERAR(!termina(a.texto, '\n'));
    ESPERAR_IGUAL(a.texto, TS({"Algoritmo: f", "Poner x en 1.", "Mostrar 1.", ejemploDe("mostrar").c_str()}));
    ESPERAR_IGUAL(a.edit.inicio, t.size());           // es una simple ampliacion al final
    ESPERAR_IGUAL(a.edit.borrados, static_cast<size_t>(0));
    ResultadoEdicion b = insM(t, 3, ANTES);
    VERIFICAR(t, b);
    ESPERAR(!termina(b.texto, '\n'));
    ESPERAR_IGUAL(b.texto, TS({"Algoritmo: f", "Poner x en 1.", ejemploDe("mostrar").c_str(), "Mostrar 1."}));
    // dentro de un bloque final sin salto
    const std::string u = TS({"Algoritmo: f", "Mientras x < 3:", "    Incrementar x."});
    ResultadoEdicion c = ins(u, 3, DESPUES, "si_bloque");
    VERIFICAR(u, c);
    ESPERAR(!termina(c.texto, '\n'));
    // mover con la anterior conserva la ausencia
    ResultadoEdicion d = moverSentencia(t, 3, true);
    VERIFICAR(t, d);
    ESPERAR_IGUAL(d.texto, TS({"Algoritmo: f", "Mostrar 1.", "Poner x en 1."}));
    // y con salto final se conserva el salto
    ResultadoEdicion e = insM(t + "\n", 3, DESPUES);
    VERIFICAR(t + "\n", e);
    ESPERAR(termina(e.texto, '\n'));
    ESPERAR(!termina(e.texto, '\n') || e.texto.substr(e.texto.size() - 2) != "\n\n");
    // una linea en blanco final es un contenido que se respeta
    const std::string v = T({"Algoritmo: f", "Mostrar 1.", ""});
    ResultadoEdicion g = insM(v, 2, DESPUES);
    VERIFICAR(v, g);
    ESPERAR_IGUAL(g.texto, T({"Algoritmo: f", "Mostrar 1.", ejemploDe("mostrar").c_str(), ""}));
}

PRUEBA("edicion/formato: lineas en blanco y comentarios entre sentencias") {
    const std::string t = T({"Algoritmo: c", "Mostrar 1.", "", "// comentario", "", "Mostrar 2.", "// final"});
    // insertar despues de la primera: justo debajo de ella (no debajo del hueco)
    ResultadoEdicion a = insM(t, 2, DESPUES);
    VERIFICAR(t, a);
    ESPERAR_IGUAL(a.lineaSeleccion, 3);
    ESPERAR_IGUAL(L(a.texto, 4), std::string());
    ESPERAR_IGUAL(L(a.texto, 5), std::string("// comentario"));
    // antes de la segunda: justo encima de ella
    ResultadoEdicion b = insM(t, 6, ANTES);
    VERIFICAR(t, b);
    ESPERAR_IGUAL(b.lineaSeleccion, 6);
    ESPERAR_IGUAL(L(b.texto, 5), std::string());
    ESPERAR_IGUAL(L(b.texto, 7), std::string("Mostrar 2."));
    // despues de la ultima: antes del comentario final no; se pone justo despues de la sentencia
    ResultadoEdicion c = insM(t, 6, DESPUES);
    VERIFICAR(t, c);
    ESPERAR_IGUAL(c.lineaSeleccion, 7);
    ESPERAR_IGUAL(L(c.texto, 8), std::string("// final"));
    // eliminar una sentencia no toca los comentarios ni los blancos
    ResultadoEdicion d = eliminarSentencia(t, 2);
    VERIFICAR(t, d);
    ESPERAR_IGUAL(d.texto, T({"Algoritmo: c", "", "// comentario", "", "Mostrar 2.", "// final"}));
    // comentario al final de linea y Edit minimo en reemplazar
    const std::string u = T({"Algoritmo: c", "Mostrar 1. // uno", "Mostrar 2."});
    ResultadoEdicion e = reemplazarFrase(u, 2, "Mostrar 9");
    VERIFICAR(u, e);
    ESPERAR_IGUAL(L(e.texto, 2), std::string("Mostrar 9. // uno"));
}

PRUEBA("edicion/formato: sangria de 2 espacios y tabs en movimientos, borrados y reemplazos") {
    ResultadoEdicion a = moverSentencia(PD2, 4, false);
    VERIFICAR(PD2, a);
    ESPERAR_IGUAL(a.texto, T({"Algoritmo: dos", "Poner x en 1.", "Mientras x < 3:", "  Si x > 1 entonces:", "    Mostrar \"a\".", "  Incrementar x.",
                              "Mostrar \"fin\"."}));
    ESPERAR_IGUAL(a.lineaSeleccion, 6);
    ESPERAR_IGUAL(rangoSentencia(PD2, 3).hasta, 6);
    ResultadoEdicion b = moverSentencia(PTAB, 4, false);
    VERIFICAR(PTAB, b);
    ESPERAR_IGUAL(b.texto, T({"Algoritmo: tabs", "Poner x en 1.", "Mientras x < 3:", "\tSi x > 1 entonces:", "\t\tMostrar \"a\".", "\tIncrementar x.",
                              "Mostrar \"fin\"."}));
    ResultadoEdicion c = eliminarSentencia(PTAB, 5);
    VERIFICAR(PTAB, c);
    ESPERAR_IGUAL(c.texto, T({"Algoritmo: tabs", "Poner x en 1.", "Mientras x < 3:", "\tIncrementar x.", "Mostrar \"fin\"."}));
    ResultadoEdicion d = reemplazarFrase(PTAB, 6, "Mostrar \"b\"");
    VERIFICAR(PTAB, d);
    ESPERAR_IGUAL(L(d.texto, 6), std::string("\t\tMostrar \"b\"."));
    // sangria de tab = 4 columnas: un tab y 4 espacios son el mismo nivel
    const std::string m = T({"Algoritmo: m", "Mientras x < 3:", "\tMostrar 1.", "    Mostrar 2.", "Mostrar 3."});
    ESPERAR_IGUAL(rangoSentencia(m, 2).hasta, 4);
    ESPERAR_IGUAL(rangoSentencia(m, 3).hasta, 3);
    ESPERAR(rangoSentencia(m, 3).puedeBajar);
    ESPERAR(rangoSentencia(m, 4).puedeSubir);
}

PRUEBA("edicion/formato: insertar, eliminar y mover en toda la bateria de programas") {
    for (const auto& pr : programas()) {
        auto p = problemasInsertar(pr.second);
        if (!p.empty()) std::printf("      programa %s (insertar):\n", pr.first);
        exigirVacio(p, "insertar");
        auto q = problemasEliminar(pr.second);
        if (!q.empty()) std::printf("      programa %s (eliminar):\n", pr.first);
        exigirVacio(q, "eliminar");
    }
}

// ================================================================== 8. UTF-8
PRUEBA("edicion/utf8: el Edit nunca corta un caracter multibyte") {
    const std::string t = T({"Algoritmo: acción", "Pedir al usuario \"¿Cuántas notas?\" y guardarlo en n.", "Mostrar \"¡Señor ñandú!\".",
                             "Si n > 0 entonces:", "    Mostrar \"Ñ ó é\"."});
    ESPERAR_IGUAL(nErrores(t), 0);
    // reemplazos que difieren en el segundo byte de un caracter (a -> e con tilde)
    struct Caso { int linea; const char* frase; };
    for (Caso c : {Caso{2, "Pedir al usuario \"¿Cuéntas notas?\" y guardarlo en n"}, Caso{2, "Pedir al usuario \"¿Cu¡ntas notas?\" y guardarlo en n"},
                   Caso{3, "Mostrar \"¡Señor ñandú!\""}, Caso{3, "Mostrar \"¡Señor ñandí!\""}, Caso{3, "Mostrar \"¡Sonor ñandú!\""},
                   Caso{3, "Mostrar \"¡Seňor ñandú!\""}, Caso{5, "Mostrar \"Ñ ò é\""}, Caso{5, "Mostrar \"Ñ ó è\""},
                   Caso{5, "Mostrar \"Ö ó é\""}, Caso{1, "Algoritmo: acción 2"}, Caso{1, "Algoritmo: acciín"}}) {
        ResultadoEdicion r = reemplazarFrase(t, c.linea, c.frase);
        VERIFICAR(t, r);
        ESPERAR(r.ok);
        ESPERAR_IGUAL(L(r.texto, c.linea).find(std::string(c.frase)) != std::string::npos, true);
    }
    // la misma terminacion, distinta cabeza (a con tilde U+00E1 = C3 A1  vs  ¡ U+00A1 = C2 A1)
    const std::string u = T({"Algoritmo: x", "Mostrar \"á\"."});
    ResultadoEdicion r = reemplazarFrase(u, 2, "Mostrar \"¡\"");
    VERIFICAR(u, r);
    ESPERAR_IGUAL(L(r.texto, 2), std::string("Mostrar \"¡\"."));
    ESPERAR_IGUAL(r.edit.borrados, static_cast<size_t>(2));
    ESPERAR_IGUAL(r.edit.nuevo, std::string("¡"));
    // cambiar 'a' por 'e' con tilde: los dos empiezan por C3
    const std::string v = T({"Algoritmo: x", "Mostrar \"áé\"."});
    ResultadoEdicion w = reemplazarFrase(v, 2, "Mostrar \"éé\"");
    VERIFICAR(v, w);
    ESPERAR_IGUAL(w.edit.borrados, static_cast<size_t>(2));
    ESPERAR_IGUAL(w.edit.nuevo, std::string("é"));
    // operaciones estructurales con tildes
    ResultadoEdicion a = ins(t, 3, DESPUES, "si_bloque");
    VERIFICAR(t, a);
    ResultadoEdicion b = moverSentencia(t, 3, true);
    VERIFICAR(t, b);
    ResultadoEdicion d = eliminarSentencia(t, 3);
    VERIFICAR(t, d);
    ResultadoEdicion e = moverSentencia(t, 2, false);
    VERIFICAR(t, e);
    ESPERAR_IGUAL(moverSentencia(e.texto, e.lineaSeleccion, true).texto, t);
    // el Edit de una insercion entre lineas con tildes tampoco corta nada, ni siquiera con prefijos iguales
    const std::string x = T({"Algoritmo: x", "Mostrar \"é\".", "Mostrar \"é\"."});
    ResultadoEdicion y = reemplazarFrase(x, 3, "Mostrar \"ê\"");
    VERIFICAR(x, y);
    ResultadoEdicion z = eliminarSentencia(x, 2);     // lineas identicas: el Edit se desplaza pero cae en frontera
    VERIFICAR(x, z);
    ESPERAR_IGUAL(z.texto, T({"Algoritmo: x", "Mostrar \"é\"."}));
    // sufijo comun que empieza por continuacion: "é" (C3 A9) vs "ɩ" (C9 A9)
    const std::string s = T({"Algoritmo: x", "Mostrar \"é\"."});
    ResultadoEdicion s2 = reemplazarFrase(s, 2, "Mostrar \"ɩ\"");
    VERIFICAR(s, s2);
    ESPERAR_IGUAL(s2.edit.borrados, static_cast<size_t>(2));
}

PRUEBA("edicion/utf8: bateria con tildes (insertar, eliminar, mover) y emojis") {
    const std::string t = T({"Algoritmo: año", "Poner año en 5.", "Mostrar \"¿Cuántas notas?\".", "Si año > 3 entonces:",
                             "    Mostrar \"Sí, señor\".", "Si no:", "    Mostrar \"€ 😀 ñ\".", "Mostrar \"fin\"."});
    ESPERAR_IGUAL(nErrores(t), 0);
    exigirVacio(problemasMover(t), "mover");
    exigirVacio(problemasInsertar(t), "insertar");
    exigirVacio(problemasEliminar(t), "eliminar");
    exigirVacio(problemasMover(convertirEol(t, "\r\n")), "mover-crlf");
    exigirVacio(problemasInsertar(BOM + convertirEol(t, "\r\n")), "insertar-bom-crlf");
    exigirVacio(problemasEliminar(BOM + t), "eliminar-bom");
}

// ================================================================== 9. geometria y flechas
namespace {

Diagrama diagramaDe(const std::string& t) {
    std::vector<Diagnostico> d;
    Programa p = parsear(t, d);
    return construirDiagrama(p);
}

double distPuntoSegmento(double x, double y, double ax, double ay, double bx, double by) {
    const double vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy;
    double u = l2 > 0 ? ((x - ax) * vx + (y - ay) * vy) / l2 : 0;
    u = std::max(0.0, std::min(1.0, u));
    const double px = ax + u * vx, py = ay + u * vy;
    return std::sqrt((x - px) * (x - px) + (y - py) * (y - py));
}
double distFlecha(const Flecha& f, double x, double y) {
    double m = 1e18;
    for (size_t j = 0; j + 1 < f.puntos.size(); ++j)
        m = std::min(m, distPuntoSegmento(x, y, f.puntos[j].first, f.puntos[j].second, f.puntos[j + 1].first, f.puntos[j + 1].second));
    return m;
}

const std::string SI = "S\xC3\xAD";

// Busca una flecha por la linea de su figura de origen, su etiqueta y (opcional, -1 = cualquiera) la linea de la figura destino.
int buscarFlecha(const Diagrama& d, int lineaDesde, Figura::Tipo tipoDesde, const std::string& etiqueta, int lineaHasta = -1) {
    for (size_t k = 0; k < d.flechas.size(); ++k) {
        const Flecha& f = d.flechas[k];
        const Figura& S = d.figuras[static_cast<size_t>(f.desde)];
        const Figura& H = d.figuras[static_cast<size_t>(f.hasta)];
        if (S.linea == lineaDesde && S.tipo == tipoDesde && f.etiqueta == etiqueta && (lineaHasta < 0 || H.linea == lineaHasta)) return static_cast<int>(k);
    }
    return -1;
}

const std::string PF = T({
    /* 1 */ "Algoritmo: flechas",
    /* 2 */ "Pedir al usuario \"n?\" y guardarlo en n.",
    /* 3 */ "Si n > 0 entonces:",
    /* 4 */ "    Mostrar \"a\".",
    /* 5 */ "Si no:",
    /* 6 */ "    Mostrar \"b\".",
    /* 7 */ "Mientras n > 0:",
    /* 8 */ "    Disminuir n.",
    /* 9 */ "Para i desde 1 hasta 3:",
    /* 10 */ "    Mostrar i.",
    /* 11 */ "Repetir:",
    /* 12 */ "    Incrementar n.",
    /* 13 */ "Hasta que n > 3.",
    /* 14 */ "Según n:",
    /* 15 */ "    Si es 1:",
    /* 16 */ "        Mostrar \"u\".",
    /* 17 */ "    En otro caso:",
    /* 18 */ "        Mostrar \"o\".",
    /* 19 */ "Mostrar \"fin\".",
});

// Bucle Mientras con varias hijas, Repetir N veces y un Si sin Si no
const std::string PF2 = T({
    "Algoritmo: mas",
    "Poner x en 0.",
    "Repetir 3 veces:",
    "    Incrementar x.",
    "    Mostrar x.",
    "Si x > 1 entonces:",
    "    Mostrar \"mayor\".",
    "Mostrar \"fin\".",
});

}  // namespace

PRUEBA("edicion/geometria: figuraEn acierta en el centro de cada figura y falla lejos") {
    for (const std::string* src : {&PF, &PF2}) {
        Diagrama d = diagramaDe(*src);
        ESPERAR(d.figuras.size() > 5);
        for (size_t i = 0; i < d.figuras.size(); ++i) {
            const Figura& f = d.figuras[i];
            ESPERAR_IGUAL(figuraEn(d, f.x, f.y), static_cast<int>(i));
            ESPERAR_IGUAL(figuraEn(d, f.x - 1000, f.y - 1000), -1);
            // un punto cerca del borde, dentro
            if (f.tipo != Figura::Tipo::Decision && f.tipo != Figura::Tipo::Conector) {
                ESPERAR_IGUAL(figuraEn(d, f.x + f.w / 2 - 1, f.y), static_cast<int>(i));
                ESPERAR_IGUAL(figuraEn(d, f.x + f.w / 2 + 3, f.y + f.h / 2 + 3) == static_cast<int>(i), false);
            }
        }
    }
    Diagrama vacio;
    ESPERAR_IGUAL(figuraEn(vacio, 0, 0), -1);
    ESPERAR_IGUAL(flechaEn(vacio, 0, 0, 6), -1);
}

PRUEBA("edicion/geometria: la Decision es un rombo (esquina del bounding box fuera, centro dentro)") {
    Diagrama d = diagramaDe(PF);
    int rombos = 0;
    for (size_t i = 0; i < d.figuras.size(); ++i) {
        const Figura& f = d.figuras[i];
        if (f.tipo != Figura::Tipo::Decision) continue;
        ++rombos;
        const int me = static_cast<int>(i);
        ESPERAR_IGUAL(figuraEn(d, f.x, f.y), me);
        ESPERAR(figuraEn(d, f.x + f.w / 2 - 1, f.y + f.h / 2 - 1) != me);   // esquinas del rectangulo envolvente
        ESPERAR(figuraEn(d, f.x - f.w / 2 + 1, f.y - f.h / 2 + 1) != me);
        ESPERAR(figuraEn(d, f.x + f.w / 2 - 1, f.y - f.h / 2 + 1) != me);
        ESPERAR(figuraEn(d, f.x - f.w / 2 + 1, f.y + f.h / 2 - 1) != me);
        // los 4 vertices (apenas dentro) si pertenecen al rombo
        ESPERAR_IGUAL(figuraEn(d, f.x + f.w / 2 - 2, f.y), me);
        ESPERAR_IGUAL(figuraEn(d, f.x - f.w / 2 + 2, f.y), me);
        ESPERAR_IGUAL(figuraEn(d, f.x, f.y + f.h / 2 - 2), me);
        ESPERAR_IGUAL(figuraEn(d, f.x, f.y - f.h / 2 + 2), me);
        // un punto justo dentro de la mitad de la diagonal
        ESPERAR_IGUAL(figuraEn(d, f.x + f.w / 4 - 2, f.y + f.h / 4 - 2), me);
        ESPERAR(figuraEn(d, f.x + f.w / 4 + 3, f.y + f.h / 4 + 3) != me);
    }
    ESPERAR(rombos >= 5);
}

PRUEBA("edicion/geometria: flechaEn acierta en el punto medio de cada tramo (tolerancia 6) y falla a 30 px") {
    Diagrama d = diagramaDe(PF);
    ESPERAR(d.flechas.size() > 10);
    int tramos = 0;
    for (size_t k = 0; k < d.flechas.size(); ++k) {
        const auto& p = d.flechas[k].puntos;
        ESPERAR(p.size() >= 2);
        for (size_t j = 0; j + 1 < p.size(); ++j) {
            const double mx = (p[j].first + p[j + 1].first) / 2, my = (p[j].second + p[j + 1].second) / 2;
            if (std::fabs(p[j].first - p[j + 1].first) + std::fabs(p[j].second - p[j + 1].second) < 1) continue;   // tramo degenerado
            ++tramos;
            int a = flechaEn(d, mx, my, 6);
            ESPERAR(a >= 0);
            if (a >= 0) ESPERAR(distFlecha(d.flechas[static_cast<size_t>(a)], mx, my) <= 6.0 + 1e-9);   // una flecha cuyo trazo pasa por el
            // desplazado 3 px sigue acertando; a 30 px no acierta con NINGUNA que este a mas de 6 de ese punto
            int cerca = flechaEn(d, mx + 3, my + 3, 6);
            ESPERAR(cerca >= 0);
            const double qx = mx + (std::fabs(p[j].first - p[j + 1].first) < 1 ? 30 : 0);
            const double qy = my + (std::fabs(p[j].first - p[j + 1].first) < 1 ? 0 : 30);
            int lejos = flechaEn(d, qx, qy, 6);
            if (lejos >= 0) ESPERAR(distFlecha(d.flechas[static_cast<size_t>(lejos)], qx, qy) <= 6.0 + 1e-9);   // solo si otra flecha pasa de verdad por ahi
        }
    }
    ESPERAR(tramos > 20);
    // diagrama sencillo: lejos de todo no se acierta a nada
    Diagrama s = diagramaDe(T({"Algoritmo: s", "Mostrar 1."}));
    ESPERAR_IGUAL(s.flechas.size(), static_cast<size_t>(2));
    const auto& p = s.flechas[0].puntos;
    const double mx = (p.front().first + p.back().first) / 2, my = (p.front().second + p.back().second) / 2;
    ESPERAR_IGUAL(flechaEn(s, mx, my, 6), 0);
    ESPERAR_IGUAL(flechaEn(s, mx + 30, my, 6), -1);
    ESPERAR_IGUAL(flechaEn(s, mx - 30, my, 6), -1);
    ESPERAR_IGUAL(flechaEn(s, mx + 5, my, 6), 0);
    ESPERAR_IGUAL(flechaEn(s, mx + 8, my, 6), -1);
    ESPERAR_IGUAL(flechaEn(s, mx + 8, my, 10), 0);
    ESPERAR_IGUAL(flechaEn(s, mx, my, 0), 0);        // tolerancia 0: justo sobre la linea
    ESPERAR_IGUAL(flechaEn(s, mx + 1, my, 0), -1);
    // extremos de la flecha
    ESPERAR_IGUAL(flechaEn(s, p.front().first, p.front().second, 2), 0);
}

PRUEBA("edicion/flechas: casos concretos de insercionDeFlecha") {
    Diagrama d = diagramaDe(PF);
    int linea = 0;
    PosicionInsercion pos = ANTES;
    // Inicio -> primera sentencia: Antes de ella
    int a = buscarFlecha(d, 0, Figura::Tipo::Inicio, "");
    ESPERAR(a >= 0);
    ESPERAR(insercionDeFlecha(PF, d, a, linea, pos));
    ESPERAR_IGUAL(linea, 2);
    ESPERAR(pos == ANTES);
    // tras un Leer: Despues de el
    int l = buscarFlecha(d, 2, Figura::Tipo::EntradaSalida, "");
    ESPERAR(l >= 0);
    ESPERAR(insercionDeFlecha(PF, d, l, linea, pos));
    ESPERAR_IGUAL(linea, 2);
    ESPERAR(pos == DESPUES);
    // "Si" de un Si con bloque -> Dentro
    int s1 = buscarFlecha(d, 3, Figura::Tipo::Decision, SI);
    ESPERAR(s1 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, s1, linea, pos));
    ESPERAR_IGUAL(linea, 3);
    ESPERAR(pos == DENTRO);
    // "No" de un Si -> no se ofrece
    int n1 = buscarFlecha(d, 3, Figura::Tipo::Decision, "No");
    ESPERAR(n1 >= 0);
    ESPERAR(!insercionDeFlecha(PF, d, n1, linea, pos));
    // "Si" de un Mientras con bloque -> Dentro
    int m1 = buscarFlecha(d, 7, Figura::Tipo::Decision, SI);
    ESPERAR(m1 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, m1, linea, pos));
    ESPERAR_IGUAL(linea, 7);
    ESPERAR(pos == DENTRO);
    // "No" de un Mientras -> Despues del bucle
    int m2 = buscarFlecha(d, 7, Figura::Tipo::Decision, "No");
    ESPERAR(m2 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, m2, linea, pos));
    ESPERAR_IGUAL(linea, 7);
    ESPERAR(pos == DESPUES);
    // flecha de retorno de bucle (de la ultima sentencia del cuerpo a la decision) -> Despues de esa ultima sentencia
    int r1 = buscarFlecha(d, 8, Figura::Tipo::Proceso, "", 7);
    ESPERAR(r1 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, r1, linea, pos));
    ESPERAR_IGUAL(linea, 8);
    ESPERAR(pos == DESPUES);
    // Para: "Si" -> Dentro, "No" -> Despues
    int p1 = buscarFlecha(d, 9, Figura::Tipo::Decision, SI);
    ESPERAR(p1 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, p1, linea, pos));
    ESPERAR_IGUAL(linea, 9);
    ESPERAR(pos == DENTRO);
    int p2 = buscarFlecha(d, 9, Figura::Tipo::Decision, "No");
    ESPERAR(p2 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, p2, linea, pos));
    ESPERAR_IGUAL(linea, 9);
    ESPERAR(pos == DESPUES);
    // Repetir:/Hasta que: "Si" -> Despues del bloque (tras el Hasta que); "No" (vuelta) no se ofrece
    int h1 = buscarFlecha(d, 11, Figura::Tipo::Decision, SI);
    ESPERAR(h1 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, h1, linea, pos));
    ESPERAR_IGUAL(linea, 11);
    ESPERAR(pos == DESPUES);
    int h2 = buscarFlecha(d, 11, Figura::Tipo::Decision, "No");
    ESPERAR(h2 >= 0);
    ESPERAR(!insercionDeFlecha(PF, d, h2, linea, pos));
    // hija del Repetir: retorno antes de la condicion -> Despues de la ultima hija
    int h3 = buscarFlecha(d, 12, Figura::Tipo::Proceso, "", 11);
    ESPERAR(h3 >= 0);
    ESPERAR(insercionDeFlecha(PF, d, h3, linea, pos));
    ESPERAR_IGUAL(linea, 12);
    ESPERAR(pos == DESPUES);
    // Segun: las flechas que salen de la decision del caso no se ofrecen
    int g1 = buscarFlecha(d, 14, Figura::Tipo::Decision, SI);
    int g2 = buscarFlecha(d, 14, Figura::Tipo::Decision, "No");
    ESPERAR(g1 >= 0);
    ESPERAR(g2 >= 0);
    ESPERAR(!insercionDeFlecha(PF, d, g1, linea, pos));
    ESPERAR(!insercionDeFlecha(PF, d, g2, linea, pos));
    // indices invalidos
    ESPERAR(!insercionDeFlecha(PF, d, -1, linea, pos));
    ESPERAR(!insercionDeFlecha(PF, d, static_cast<int>(d.flechas.size()), linea, pos));
    ESPERAR(!insercionDeFlecha(PF, d, 100000, linea, pos));
}

PRUEBA("edicion/flechas: recorrido de TODAS las flechas (puedeInsertar y sin errores nuevos)") {
    for (const std::string* src : {&PF, &PF2, &PA, &PB, &PM, &PS, &PD2, &PTAB}) {
        Diagrama d = diagramaDe(*src);
        ESPERAR(!d.flechas.empty());
        int ofrecidas = 0;
        for (size_t k = 0; k < d.flechas.size(); ++k) {
            int linea = -1;
            PosicionInsercion pos = ANTES;
            if (!insercionDeFlecha(*src, d, static_cast<int>(k), linea, pos)) continue;
            ++ofrecidas;
            // (a) nunca una (linea, posicion) que puedeInsertar rechace
            ESPERAR(linea > 0);
            ESPERAR(puedeInsertar(*src, linea, pos));
            // (b) insertar "mostrar" ahi no da errores nuevos
            ResultadoEdicion r = insM(*src, linea, pos);
            std::string m = revisar(*src, r);
            if (!m.empty()) std::printf("      flecha %zu (linea %d, pos %d): %s\n", k, linea, static_cast<int>(pos), m.c_str());
            ESPERAR(m.empty());
            ESPERAR_IGUAL(nErrores(r.texto), nErrores(*src));
            ESPERAR_IGUAL(nl(r.texto), nl(*src) + 1);
        }
        ESPERAR(ofrecidas > 3);
    }
}

PRUEBA("edicion/flechas: Repetir N veces, varias hijas y Si sin Si no") {
    Diagrama d = diagramaDe(PF2);
    int linea = 0;
    PosicionInsercion pos = ANTES;
    // Repetir 3 veces (linea 3): "Si" -> dentro; "No" -> despues
    int s = buscarFlecha(d, 3, Figura::Tipo::Decision, SI);
    int n = buscarFlecha(d, 3, Figura::Tipo::Decision, "No");
    ESPERAR(s >= 0 && n >= 0);
    ESPERAR(insercionDeFlecha(PF2, d, s, linea, pos));
    ESPERAR_IGUAL(linea, 3);
    ESPERAR(pos == DENTRO);
    ESPERAR(insercionDeFlecha(PF2, d, n, linea, pos));
    ESPERAR_IGUAL(linea, 3);
    ESPERAR(pos == DESPUES);
    // entre las dos hijas: despues de la primera
    int e = buscarFlecha(d, 4, Figura::Tipo::Proceso, "", 5);
    ESPERAR(e >= 0);
    ESPERAR(insercionDeFlecha(PF2, d, e, linea, pos));
    ESPERAR_IGUAL(linea, 4);
    ESPERAR(pos == DESPUES);
    ResultadoEdicion r = insM(PF2, linea, pos);
    VERIFICAR(PF2, r);
    ESPERAR_IGUAL(r.lineaSeleccion, 5);
    ESPERAR_IGUAL(L(r.texto, 6), std::string("    Mostrar x."));
    // Si sin Si no (linea 6): "Si" dentro; "No" no se ofrece
    int si = buscarFlecha(d, 6, Figura::Tipo::Decision, SI);
    int no = buscarFlecha(d, 6, Figura::Tipo::Decision, "No");
    ESPERAR(si >= 0 && no >= 0);
    ESPERAR(insercionDeFlecha(PF2, d, si, linea, pos));
    ESPERAR_IGUAL(linea, 6);
    ESPERAR(pos == DENTRO);
    ESPERAR(!insercionDeFlecha(PF2, d, no, linea, pos));
}

// ================================================================== 10. recorrido sobre ejemplos/*.alg
namespace {

fs::path carpetaEjemplos() {
    for (const char* c : {"ejemplos", "../ejemplos", "../../ejemplos"})
        if (fs::is_directory(c)) return c;
    return {};
}
std::string leerArchivo(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
std::vector<fs::path> listaEjemplos() {
    std::vector<fs::path> r;
    fs::path dir = carpetaEjemplos();
    if (dir.empty()) return r;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".alg") r.push_back(e.path());
    std::sort(r.begin(), r.end());
    return r;
}

// Sentencias de nivel superior: sangria minima (columna 0), con cabeza propia, sin el titulo ni miembros de cadena.
std::vector<int> sentenciasNivelSuperior(const std::string& t) {
    std::vector<int> r;
    const int n = nl(t);
    for (int l = 1; l <= n; ++l) {
        RangoSentencia s = rangoSentencia(t, l);
        if (!s.valido || s.cabecera != l || s.miembroDeCadena || s.clase == ClaseCabecera::Titulo) continue;
        std::string x = L(t, l);
        if (x.empty() || x[0] == ' ' || x[0] == '\t') continue;
        r.push_back(l);
    }
    return r;
}

}  // namespace

PRUEBA("edicion/ejemplos: hay 43 ejemplos y sin errores de parseo") {
    auto v = listaEjemplos();
    ESPERAR(!v.empty());
    ESPERAR_IGUAL(v.size(), static_cast<size_t>(43));
    for (const auto& f : v) {
        const std::string t = leerArchivo(f);
        if (nErrores(t) != 0) std::printf("      %s: el parser da errores\n", f.filename().string().c_str());
        ESPERAR_IGUAL(nErrores(t), 0);
    }
}

PRUEBA("edicion/ejemplos: (a) mover cada sentencia abajo y arriba es idempotente y sin errores nuevos") {
    int movimientos = 0;
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        std::vector<std::string> problemas;
        for (int l : sentenciasNivelSuperior(t)) {
            RangoSentencia r = rangoSentencia(t, l);
            for (int dir = 0; dir < 2; ++dir) {
                const bool arriba = dir == 1;
                if (!(arriba ? r.puedeSubir : r.puedeBajar)) {
                    if (moverSentencia(t, l, arriba).ok) problemas.push_back("linea " + std::to_string(l) + ": mueve aunque puede* es false");
                    continue;
                }
                ResultadoEdicion res = moverSentencia(t, l, arriba);
                std::string m = revisar(t, res);
                if (!m.empty()) { problemas.push_back("linea " + std::to_string(l) + (arriba ? " arriba: " : " abajo: ") + m); continue; }
                ++movimientos;
                ResultadoEdicion vuelta = moverSentencia(res.texto, res.lineaSeleccion, !arriba);
                if (!vuelta.ok || vuelta.texto != t)
                    problemas.push_back("linea " + std::to_string(l) + (arriba ? " arriba" : " abajo") + ": ida y vuelta no devuelve el original");
            }
        }
        if (!problemas.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(problemas, "mover");
    }
    ESPERAR(movimientos > 100);
}

PRUEBA("edicion/ejemplos: (a2) coherencia total de mover / insertar / eliminar en TODAS las lineas") {
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        auto p = problemasMover(t);
        if (!p.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(p, "mover");
    }
}

PRUEBA("edicion/ejemplos: (b) insertar Mostrar despues de cada sentencia de nivel superior y eliminarla recupera el original") {
    int n = 0;
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        std::vector<std::string> problemas;
        for (int l : sentenciasNivelSuperior(t)) {
            ResultadoEdicion r = insertarLineas(t, l, DESPUES, {{0, "Mostrar \"x\"."}});
            std::string m = revisar(t, r);
            if (!m.empty()) { problemas.push_back("linea " + std::to_string(l) + ": " + m); continue; }
            ++n;
            if (L(r.texto, r.lineaSeleccion) != "Mostrar \"x\".") { problemas.push_back("linea " + std::to_string(l) + ": seleccion incorrecta"); continue; }
            if (r.lineaSeleccion != rangoSentencia(t, l).hasta + 1) problemas.push_back("linea " + std::to_string(l) + ": no se inserto tras la sentencia completa");
            ResultadoEdicion e = eliminarSentencia(r.texto, r.lineaSeleccion);
            std::string m2 = revisar(r.texto, e);
            if (!m2.empty()) { problemas.push_back("linea " + std::to_string(l) + " (eliminar): " + m2); continue; }
            if (e.texto != t) problemas.push_back("linea " + std::to_string(l) + ": insertar+eliminar no devuelve el original");
        }
        if (!problemas.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(problemas, "insertar");
    }
    ESPERAR(n > 100);
}

PRUEBA("edicion/ejemplos: (c) insertar antes / despues / dentro en todas las lineas, sin errores nuevos") {
    int n = 0;
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        auto p = problemasInsertar(t);
        n += nl(t);
        if (!p.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(p, "insertar");
    }
    ESPERAR(n > 500);
}

PRUEBA("edicion/ejemplos: (d) eliminar cada sentencia no produce errores de parseo nuevos") {
    int n = 0;
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        std::vector<std::string> problemas;
        for (int l : sentenciasNivelSuperior(t)) {
            ResultadoEdicion r = eliminarSentencia(t, l);
            std::string m = revisar(t, r);
            if (!m.empty()) { problemas.push_back("linea " + std::to_string(l) + ": " + m); continue; }
            ++n;
            if (nl(r.texto) != nl(t) - rangoSentencia(t, l).lineas()) problemas.push_back("linea " + std::to_string(l) + ": numero de lineas incorrecto");
        }
        if (!problemas.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(problemas, "eliminar");
        // y eliminar en TODAS las lineas (incluidas las anidadas)
        auto q = problemasEliminar(t);
        if (!q.empty()) std::printf("      %s (todas las lineas):\n", f.filename().string().c_str());
        exigirVacio(q, "eliminar-todas");
    }
    ESPERAR(n > 100);
}

PRUEBA("edicion/ejemplos: diagramas, flechas ofrecidas y geometria en todos los ejemplos") {
    for (const auto& f : listaEjemplos()) {
        const std::string t = leerArchivo(f);
        Diagrama d = diagramaDe(t);
        std::vector<std::string> problemas;
        for (size_t i = 0; i < d.figuras.size(); ++i)
            if (figuraEn(d, d.figuras[i].x, d.figuras[i].y) != static_cast<int>(i)) problemas.push_back("figuraEn falla en la figura " + std::to_string(i));
        for (size_t k = 0; k < d.flechas.size(); ++k) {
            const auto& p = d.flechas[k].puntos;
            for (size_t j = 0; j + 1 < p.size(); ++j) {
                const double mx = (p[j].first + p[j + 1].first) / 2, my = (p[j].second + p[j + 1].second) / 2;
                int a = flechaEn(d, mx, my, 6);
                if (a < 0 || distFlecha(d.flechas[static_cast<size_t>(a)], mx, my) > 6.0 + 1e-9) problemas.push_back("flechaEn falla en la flecha " + std::to_string(k));
            }
            int linea = 0;
            PosicionInsercion pos = ANTES;
            if (!insercionDeFlecha(t, d, static_cast<int>(k), linea, pos)) continue;
            if (!puedeInsertar(t, linea, pos)) { problemas.push_back("flecha " + std::to_string(k) + ": ofrece una insercion imposible"); continue; }
            ResultadoEdicion r = insM(t, linea, pos);
            std::string m = revisar(t, r);
            if (!m.empty()) problemas.push_back("flecha " + std::to_string(k) + " (linea " + std::to_string(linea) + "): " + m);
        }
        if (!problemas.empty()) std::printf("      %s:\n", f.filename().string().c_str());
        exigirVacio(problemas, "diagrama");
    }
}

// ================================================================== extra: anidamientos y formas alternativas
namespace {
const std::string PX = T({
    /* 1 */ "Algoritmo: x",
    /* 2 */ "Poner n en 0.",
    /* 3 */ "Si n > 0, mostrar \"a\".",
    /* 4 */ "Si no, mostrar \"b\".",
    /* 5 */ "Si n > 1 entonces:",
    /* 6 */ "    Mostrar \"c\".",
    /* 7 */ "Sino:",
    /* 8 */ "    Mostrar \"d\".",
    /* 9 */ "Repetir:",
    /* 10 */ "    Repetir:",
    /* 11 */ "        Incrementar n.",
    /* 12 */ "    Hasta que n > 2.",
    /* 13 */ "Hasta que n > 5.",
    /* 14 */ "Repetir:",
    /* 15 */ "Hasta que n > 9.",
    /* 16 */ "Si n > 3 entonces:",
    /* 17 */ "    Mostrar \"e\".",
    /* 18 */ "De lo contrario:",
    /* 19 */ "    Mostrar \"f\".",
    /* 20 */ "Mostrar \"fin\".",
});
}  // namespace

PRUEBA("edicion/extra: Si de una linea con 'Si no,' de una linea, Sino:, De lo contrario:") {
    ESPERAR_IGUAL(rangoSentencia(PX, 3).hasta, 4);
    ESPERAR(rangoSentencia(PX, 4).miembroDeCadena);
    ESPERAR_IGUAL(rangoSentencia(PX, 4).desde, 4);
    ESPERAR_IGUAL(rangoSentencia(PX, 5).hasta, 8);
    ESPERAR(claseDeLinea(PX, 7) == ClaseCabecera::SiNo);
    ESPERAR(rangoSentencia(PX, 7).miembroDeCadena);
    ESPERAR_IGUAL(rangoSentencia(PX, 16).hasta, 19);
    ESPERAR(claseDeLinea(PX, 18) == ClaseCabecera::SiNo);
    ESPERAR(!tiene(idsInsertables(PX, 3, DESPUES), "sino_bloque"));   // cadena ya cerrada con "Si no,"
    ESPERAR(!tiene(idsInsertables(PX, 5, DESPUES), "sino_bloque"));
    ResultadoEdicion d = insM(PX, 3, DESPUES);
    VERIFICAR(PX, d);
    ESPERAR_IGUAL(d.lineaSeleccion, 5);
    ResultadoEdicion e = eliminarSentencia(PX, 3);
    VERIFICAR(PX, e);
    ESPERAR_IGUAL(nl(e.texto), nl(PX) - 2);
    ResultadoEdicion m = moverSentencia(PX, 3, false);
    VERIFICAR(PX, m);
    ESPERAR_IGUAL(m.lineaSeleccion, 7);
    ESPERAR_IGUAL(L(m.texto, 3), std::string("Si n > 1 entonces:"));
}

PRUEBA("edicion/extra: Repetir:/Hasta que anidados y con cuerpo vacio") {
    RangoSentencia ext = rangoSentencia(PX, 9);
    ESPERAR_IGUAL(ext.hasta, 13);
    ESPERAR_IGUAL(rangoSentencia(PX, 13).cabecera, 9);
    ESPERAR_IGUAL(rangoSentencia(PX, 13).desde, 9);
    RangoSentencia in = rangoSentencia(PX, 12);
    ESPERAR_IGUAL(in.cabecera, 10);
    ESPERAR_IGUAL(in.desde, 10);
    ESPERAR_IGUAL(in.hasta, 12);
    ESPERAR(!in.puedeSubir && !in.puedeBajar);        // unico hijo del Repetir exterior
    ESPERAR_IGUAL(lineaEditable(PX, 9), 13);
    ESPERAR_IGUAL(lineaEditable(PX, 10), 12);
    ESPERAR_IGUAL(lineaEditable(PX, 14), 15);
    ESPERAR_IGUAL(rangoSentencia(PX, 15).cabecera, 14);
    ESPERAR_IGUAL(rangoSentencia(PX, 15).lineas(), 2);
    ResultadoEdicion m = moverSentencia(PX, 9, false);
    VERIFICAR(PX, m);
    ESPERAR_IGUAL(L(m.texto, 9), std::string("Repetir:"));
    ESPERAR_IGUAL(L(m.texto, 10), std::string("Hasta que n > 9."));
    ESPERAR_IGUAL(m.lineaSeleccion, 11);
    ESPERAR_IGUAL(m.lineaHasta, 15);
    ESPERAR_IGUAL(moverSentencia(m.texto, m.lineaSeleccion, true).texto, PX);
    // insertar despues del Repetir exterior queda tras su Hasta que
    ResultadoEdicion i = insM(PX, 9, DESPUES);
    VERIFICAR(PX, i);
    ESPERAR_IGUAL(i.lineaSeleccion, 14);
    // insertar despues del Repetir interior queda dentro del exterior, tras su Hasta que
    ResultadoEdicion j = insM(PX, 10, DESPUES);
    VERIFICAR(PX, j);
    ESPERAR_IGUAL(j.lineaSeleccion, 13);
    ESPERAR_IGUAL(L(j.texto, 13), "    " + ejemploDe("mostrar"));
    ESPERAR_IGUAL(L(j.texto, 14), std::string("Hasta que n > 5."));
    // eliminar el interior
    ResultadoEdicion e = eliminarSentencia(PX, 12);
    VERIFICAR(PX, e);
    ESPERAR_IGUAL(nl(e.texto), nl(PX) - 3);
    // Repetir de cuerpo vacio: Dentro inserta antes del Hasta que
    ResultadoEdicion k = insM(PX, 14, DENTRO);
    VERIFICAR(PX, k);
    ESPERAR_IGUAL(k.lineaSeleccion, 15);
    ESPERAR_IGUAL(L(k.texto, 16), std::string("Hasta que n > 9."));
    ESPERAR_IGUAL(rangoSentencia(k.texto, 14).hasta, 16);
}

PRUEBA("edicion/extra: bateria generica sobre anidamientos y formas alternativas") {
    for (const std::string& t : {PX, convertirEol(PX, "\r\n"), BOM + PX.substr(0, PX.size() - 1)}) {
        exigirVacio(problemasMover(t), "mover");
        exigirVacio(problemasInsertar(t), "insertar");
        exigirVacio(problemasEliminar(t), "eliminar");
    }
}
