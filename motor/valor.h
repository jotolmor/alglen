// Alglen - valores en tiempo de ejecucion (CONTRATO COMPARTIDO: no cambiar firmas)
#pragma once
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace alglen {

struct Valor {
    enum class Tipo { Nulo, Numero, Texto, Logico, Lista };
    Tipo tipo = Tipo::Nulo;
    double num = 0;
    std::string txt;
    bool log = false;
    std::vector<Valor> lista;

    static Valor deNumero(double n) { Valor v; v.tipo = Tipo::Numero; v.num = n; return v; }
    static Valor deTexto(const std::string& t) { Valor v; v.tipo = Tipo::Texto; v.txt = t; return v; }
    static Valor deLogico(bool b) { Valor v; v.tipo = Tipo::Logico; v.log = b; return v; }
    static Valor deLista() { Valor v; v.tipo = Tipo::Lista; return v; }

    // Niveles de listas anidadas: 0 si no es lista, 1 para una lista sin listas dentro, etc.
    int profundidad() const {
        if (tipo != Tipo::Lista) return 0;
        int m = 0;
        for (const Valor& e : lista) {
            int d = e.profundidad();
            if (d > m) m = d;
        }
        return m + 1;
    }

    // Representacion para mostrar: enteros sin decimales, logicos "verdadero"/"falso",
    // listas como "[1, 2, 3]".
    std::string aTexto() const {
        switch (tipo) {
            case Tipo::Nulo: return "";
            case Tipo::Texto: return txt;
            case Tipo::Logico: return log ? "verdadero" : "falso";
            case Tipo::Numero: {
                char buf[64];
                if (std::floor(num) == num && std::fabs(num) < 1e15)
                    std::snprintf(buf, sizeof buf, "%.0f", num);
                else
                    std::snprintf(buf, sizeof buf, "%.10g", num);
                return buf;
            }
            case Tipo::Lista: {
                std::string s = "[";
                for (size_t i = 0; i < lista.size(); ++i) {
                    if (i) s += ", ";
                    s += lista[i].aTexto();
                }
                return s + "]";
            }
        }
        return "";
    }
};

}  // namespace alglen
