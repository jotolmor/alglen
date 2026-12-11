#include "../motor/ast.h"
#include "../motor/catalogo.h"
#include "../motor/diagrama.h"
#include "../motor/diagnostico.h"
#include "../motor/es.h"
#include "../motor/exportar.h"
#include "../motor/interprete.h"
#include "../motor/parser.h"
#include "../motor/valor.h"
#include "mini.h"

using namespace alglen;

PRUEBA("contratos: Valor::aTexto") {
    ESPERAR_IGUAL(Valor::deNumero(3).aTexto(), std::string("3"));
    ESPERAR_IGUAL(Valor::deNumero(2.5).aTexto(), std::string("2.5"));
    ESPERAR_IGUAL(Valor::deLogico(true).aTexto(), std::string("verdadero"));
    Valor l = Valor::deLista();
    l.lista.push_back(Valor::deNumero(1));
    l.lista.push_back(Valor::deTexto("a"));
    ESPERAR_IGUAL(l.aTexto(), std::string("[1, a]"));
}

PRUEBA("contratos: se puede construir un Programa a mano") {
    Programa p;
    Nodo n;
    n.clase = Nodo::Clase::Escribir;
    n.linea = 1;
    auto e = std::make_shared<Expr>();
    e->op = Expr::Op::Txt;
    e->txt = "hola";
    n.exprs.push_back(e);
    p.instrucciones.push_back(n);
    ESPERAR_IGUAL(p.instrucciones.size(), size_t(1));
}
