#include "resaltado.h"

#include <cwctype>
#include <set>
#include <string>

#include "../motor/catalogo.h"
#include "utf8.h"

namespace ui {

namespace {

bool esLetra(wchar_t c) { return c == L'_' || std::iswalnum(c) || c > 0x7f; }

// Palabras con las que empieza cada alternativa del patron: "(pedir|leer) {variable}" -> pedir, leer
void verbosDePatron(const std::wstring& p, std::set<std::wstring>& out) {
    size_t i = 0;
    auto saltar = [&] {
        while (i < p.size() && p[i] == L' ') ++i;
    };
    saltar();
    for (int vuelta = 0; vuelta < 3 && i < p.size(); ++vuelta) {
        saltar();
        if (i >= p.size()) break;
        wchar_t c = p[i];
        if (c == L'(' || c == L'[') {
            wchar_t cierre = c == L'(' ? L')' : L']';
            size_t fin = p.find(cierre, i);
            if (fin == std::wstring::npos) break;
            std::wstring grupo = p.substr(i + 1, fin - i - 1);
            size_t a = 0;
            while (a <= grupo.size()) {
                size_t b = grupo.find(L'|', a);
                if (b == std::wstring::npos) b = grupo.size();
                std::wstring alt = grupo.substr(a, b - a);
                size_t k = 0;
                while (k < alt.size() && alt[k] == L' ') ++k;
                size_t f = k;
                while (f < alt.size() && esLetra(alt[f])) ++f;
                if (f > k) out.insert(normalizar(alt.substr(k, f - k)));
                a = b + 1;
            }
            i = fin + 1;
            if (c == L'(') break;   // un grupo obligatorio ya es el verbo
        } else if (c == L'{') {
            break;
        } else {
            size_t f = i;
            while (f < p.size() && esLetra(p[f])) ++f;
            if (f == i) break;
            out.insert(normalizar(p.substr(i, f - i)));
            break;
        }
    }
}

const std::set<std::wstring>& verbos() {
    static std::set<std::wstring> v;
    static bool listo = false;
    if (!listo) {
        listo = true;
        for (const auto& pl : alglen::catalogo()) verbosDePatron(aAncha(pl.patron), v);
        // verbos base del lenguaje (por si el catalogo cambia de forma)
        for (const wchar_t* s : {L"algoritmo", L"leer", L"pedir", L"preguntar", L"mostrar", L"escribir", L"imprimir",
                                 L"decir", L"poner", L"guardar", L"asignar", L"calcular", L"sumar", L"restar",
                                 L"multiplicar", L"dividir", L"incrementar", L"disminuir", L"si", L"segun",
                                 L"mientras", L"repetir", L"para", L"hasta", L"crear", L"agregar", L"quitar",
                                 L"definir", L"llamar", L"devolver", L"terminar", L"cuando"})
            v.insert(s);
        // palabras que no deben pintarse como verbo aunque abran alguna alternativa
        v.erase(L"");
    }
    return v;
}

const std::set<std::wstring>& claves() {
    static const std::set<std::wstring> c = {
        L"entonces", L"veces", L"hasta", L"desde", L"como", L"con", L"y", L"o", L"no", L"que", L"es", L"esta",
        L"unido", L"elevado", L"multiplo", L"entre", L"igual", L"mayor", L"menor", L"distinto", L"par", L"impar",
        L"valor", L"lista", L"elemento", L"longitud", L"resto", L"raiz", L"absoluto", L"mayusculas",
        L"minusculas", L"otro", L"caso", L"recibe", L"devuelve", L"vale", L"mas", L"menos", L"por", L"sino",
        L"de", L"del", L"en", L"paso"};
    return c;
}

}  // namespace

void rangosDeLineas(const std::wstring& t, std::vector<std::pair<int, int>>& lineas) {
    lineas.clear();
    int ini = 0;
    for (int i = 0; i < (int)t.size(); ++i) {
        if (t[i] == L'\r' || t[i] == L'\n') {
            lineas.emplace_back(ini, i);
            if (t[i] == L'\r' && i + 1 < (int)t.size() && t[i + 1] == L'\n') ++i;
            ini = i + 1;
        }
    }
    lineas.emplace_back(ini, (int)t.size());
}

void tokenizar(const std::wstring& t, std::vector<Tramo>& out) {
    out.clear();
    std::vector<std::pair<int, int>> lineas;
    rangosDeLineas(t, lineas);
    for (const auto& ln : lineas) {
        int i = ln.first, fin = ln.second;
        while (i < fin && (t[i] == L' ' || t[i] == L'\t')) ++i;
        if (i >= fin) continue;
        // linea de comentario: // ... o una frase entre parentesis
        if (t[i] == L'/' && i + 1 < fin && t[i + 1] == L'/') {
            out.push_back({i, fin, Tramo::Comentario});
            continue;
        }
        if (t[i] == L'(') {
            int f = fin;
            while (f > i && (t[f - 1] == L' ' || t[f - 1] == L'.' || t[f - 1] == L'\t')) --f;
            if (f > i && t[f - 1] == L')') {
                out.push_back({i, fin, Tramo::Comentario});
                continue;
            }
        }
        bool primera = true;
        while (i < fin) {
            wchar_t c = t[i];
            if (c == L'/' && i + 1 < fin && t[i + 1] == L'/') {
                out.push_back({i, fin, Tramo::Comentario});
                break;
            }
            if (c == L'"' || c == 0x201C) {
                wchar_t cierre = c == L'"' ? L'"' : 0x201D;
                int j = i + 1;
                while (j < fin && t[j] != cierre && !(cierre == 0x201D && t[j] == L'"')) ++j;
                if (j < fin) ++j;
                out.push_back({i, j, Tramo::Cadena});
                i = j;
                primera = false;
                continue;
            }
            if (c >= L'0' && c <= L'9') {
                int j = i;
                while (j < fin && t[j] >= L'0' && t[j] <= L'9') ++j;
                if (j + 1 < fin && t[j] == L'.' && t[j + 1] >= L'0' && t[j + 1] <= L'9') {
                    ++j;
                    while (j < fin && t[j] >= L'0' && t[j] <= L'9') ++j;
                }
                out.push_back({i, j, Tramo::Numero});
                i = j;
                primera = false;
                continue;
            }
            if (esLetra(c)) {
                int j = i;
                while (j < fin && esLetra(t[j])) ++j;
                std::wstring pal = normalizar(t.substr(i, j - i));
                if (primera && verbos().count(pal)) out.push_back({i, j, Tramo::Verbo});
                else if (pal == L"verdadero" || pal == L"falso") out.push_back({i, j, Tramo::Literal});
                else if (claves().count(pal)) out.push_back({i, j, Tramo::Clave});
                primera = false;
                i = j;
                continue;
            }
            ++i;
        }
    }
}

}  // namespace ui
