// Alglen - arbol de sintaxis (CONTRATO COMPARTIDO)
//
// Convenciones por clase de Nodo:
//  Leer          nombre=variable destino; exprs[0]=pregunta (opcional)
//  Escribir      exprs=elementos a mostrar (se concatenan con un espacio)
//  Asignar       nombre=variable; exprs[0]=valor.  ("Poner", "Calcular", "Sumar a"... se
//                reducen todos a Asignar; "Sumar x a s" => s = s + x)
//  AsignarElemento nombre=lista; exprs[0]=indice (1-based); exprs[1]=valor
//  Si            exprs[0]=condicion; cuerpo=entonces; sino=si no ("Si no, si" => sino con un Si)
//  Mientras      exprs[0]=condicion; cuerpo
//  RepetirVeces  exprs[0]=cantidad; cuerpo
//  Para          nombre=contador; exprs[0]=desde; exprs[1]=hasta; exprs[2]=paso (opcional); cuerpo
//  RepetirHasta  exprs[0]=condicion de salida; cuerpo (se ejecuta al menos una vez)
//  Segun         exprs[0]=valor; casos=[(valor, cuerpo)]; sino=caso por defecto
//  CrearLista    nombre=lista; exprs=elementos iniciales (puede estar vacio)
//  AgregarLista  nombre=lista; exprs[0]=valor
//  QuitarLista   nombre=lista; exprs[0]=indice (1-based)
//  InvertirLista nombre=lista (invierte el orden de sus elementos)
//  DefinirFuncion nombre; params; cuerpo   (el parser la guarda en Programa::funciones
//                y NO la deja en instrucciones)
//  Llamar        nombre=funcion; exprs=argumentos; destino=variable que recibe el
//                resultado ("" si se ignora)
//  Devolver      exprs[0]=valor (opcional)
//  Detener       termina el programa
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace alglen {

struct Expr;
using ExprPtr = std::shared_ptr<Expr>;

// Operadores binarios (campo nombre de Expr::Op::Bin):
//   "+" "-" "*" "/" "%" "^" "==" "!=" "<" "<=" ">" ">=" "y" "o" "&" (concatenar texto)
// Operadores unarios (Op::Un): "-" "no"
// Op::Llamada: nombre=funcion; args. Funciones predefinidas: raiz, abs, redondear,
//   entero, longitud, mayuscula, minuscula, aleatorio, texto, numero.
// Op::Elemento: args[0]=lista, args[1]=indice (1-based).  Op::Longitud: args[0]=lista o texto.
struct Expr {
    enum class Op { Num, Txt, Log, Var, Bin, Un, Llamada, Elemento, Longitud };
    Op op = Op::Num;
    double num = 0;
    std::string txt;
    bool log = false;
    std::string nombre;
    std::vector<ExprPtr> args;
};

struct Nodo {
    enum class Clase {
        Leer, Escribir, Asignar, AsignarElemento, Si, Mientras, RepetirVeces, Para,
        RepetirHasta, Segun, CrearLista, AgregarLista, QuitarLista, DefinirFuncion,
        Llamar, Devolver, Detener, InvertirLista
    };
    struct Caso {
        ExprPtr valor;
        std::vector<Nodo> cuerpo;
    };

    Clase clase = Clase::Escribir;
    int linea = 0;                       // 1-based, linea de origen
    std::vector<ExprPtr> exprs;
    std::string nombre;
    std::string destino;
    std::vector<std::string> params;
    std::vector<Nodo> cuerpo;
    std::vector<Nodo> sino;
    std::vector<Caso> casos;
    std::string textoOriginal;           // frase tal como la escribio el usuario (para diagramas)
};

struct Programa {
    std::string titulo;                  // "Algoritmo: xxx" (puede ser vacio)
    std::vector<Nodo> instrucciones;
    std::map<std::string, Nodo> funciones;
};

}  // namespace alglen
