// Alglen - edicion estructural del texto fuente (v0.4: editar el algoritmo desde el diagrama)
//
// Modulo PORTABLE y puro (sin Windows). El TEXTO es la unica fuente de verdad: cada operacion recibe el texto
// fuente UTF-8 y un numero de linea (1-based) y devuelve el texto nuevo mas un Edit minimo {inicio, borrados,
// nuevo} (offsets en bytes sobre el texto original) para que la interfaz lo aplique con UNA sola operacion de
// deshacer. Tolera CRLF / LF / CR sueltos (conserva el estilo del archivo), tabs (= 4 columnas, como el parser),
// BOM, ultima linea sin salto final, lineas en blanco y comentarios //, y sangrias de 2 o 4 espacios.
//
// Alcance de las sentencias: se calcula por SANGRIA + reconocimiento de cabeceras (no con el AST):
//   * una sentencia = su linea + las lineas siguientes con mayor sangria (su bloque);
//   * un Si abarca ademas su cadena "Si no, si ..." / "Si no" (misma sangria) hasta cerrarla;
//   * "Repetir:" abarca su bloque y su "Hasta que ..." (misma sangria);
//   * dentro de un Segun cada caso es una unidad (no se encadenan);
//   * las lineas "Si no ..." y "Hasta que ..." no son sentencias independientes (no se mueven ni se les inserta
//     antes/despues); eliminar una "Si no" borra solo esa rama, y "Hasta que" se resuelve a su "Repetir:".
#pragma once
#include <string>
#include <vector>

#include "catalogo.h"
#include "diagrama.h"

namespace alglen {

struct Edit {
    size_t inicio = 0;      // offset (bytes) en el texto original
    size_t borrados = 0;    // bytes que se quitan
    std::string nuevo;      // bytes que se ponen en su lugar
};

struct ResultadoEdicion {
    bool ok = false;
    std::string error;          // si !ok: motivo en espanol
    std::string texto;          // texto completo nuevo
    Edit edit;                  // aplicar `edit` al texto original produce `texto`
    int lineaSeleccion = 0;     // linea (1-based, en el texto NUEVO) que debe quedar seleccionada; 0 = ninguna
    int lineaDesde = 0;         // rango de lineas afectado en el texto nuevo (insertadas / movidas / editada)
    int lineaHasta = 0;
};

enum class PosicionInsercion { Antes, Despues, Dentro };

enum class ClaseCabecera {
    Ninguna,        // sentencia simple (Mostrar, Poner, ...)
    Si,             // Si ...
    SiNo,           // Si no / Si no, si / Sino / De lo contrario...  (miembro de una cadena Si)
    CasoSegun,      // un caso directamente dentro de un Segun
    Segun,
    Bucle,          // Mientras / Para / Repetir N veces / Hacer N veces
    RepetirHasta,   // Repetir: ... Hasta que  /  Repetir hasta que ...
    Funcion,
    Titulo          // Algoritmo: ...
};

struct RangoSentencia {
    bool valido = false;          // false: la linea no existe o es blanca / comentario
    int cabecera = 0;             // linea de la cabecera de la sentencia (para "Hasta que" es su "Repetir:")
    int desde = 0, hasta = 0;     // lineas (inclusive) de la sentencia con todo su bloque
    ClaseCabecera clase = ClaseCabecera::Ninguna;
    bool esCabecera = false;      // abre un bloque (termina en ":" o tiene lineas hijas)
    bool miembroDeCadena = false; // "Si no ..." (no es cabeza de sentencia)
    bool puedeSubir = false, puedeBajar = false;
    int lineas() const { return valido ? hasta - desde + 1 : 0; }
};

// --- consultas ---
RangoSentencia rangoSentencia(const std::string& texto, int linea);
bool esCabeceraDeBloque(const std::string& texto, int linea);
ClaseCabecera claseDeLinea(const std::string& texto, int linea);
// Linea cuya frase se edita al pulsar la figura de `linea`: para "Repetir:" es su "Hasta que ..." (la figura es la
// condicion); en el resto, la propia linea.
int lineaEditable(const std::string& texto, int linea);
// Frase original del usuario: la linea sin sangria, sin punto final, sin ":" de cabecera y sin comentario.
std::string fraseDeLinea(const std::string& texto, int linea);

// --- operaciones ---
ResultadoEdicion reemplazarFrase(const std::string& texto, int linea, const std::string& nuevaFrase);

struct LineaNueva {
    int nivel = 0;          // sangria relativa (0 = la de referencia; 1 = un nivel mas)
    std::string texto;
};
// Lineas que se insertan para una plantilla: el ejemplo y, si abre bloque, UNA linea hija `Mostrar "texto".`
// (Segun: un caso con su hija; Repetir: ademas el "Hasta que" de cierre; el resto de casos / Si no igual que un bloque).
std::vector<LineaNueva> lineasDePlantilla(const Plantilla& p);
// Plantillas que tienen sentido insertar en esa posicion (en el orden de catalogo()):
//   - normal: todas las sentencias (sin fragmentos de expresion, sin titulo ni comentario, sin Si no / Hasta que / casos);
//   - dentro de un Segun (Dentro del Segun, o Antes/Despues de uno de sus casos): solo los casos (y "En otro caso" si no hay);
//   - Despues de un Si cuya cadena sigue abierta: ademas las tres formas de "Si no".
std::vector<const Plantilla*> plantillasInsertables(const std::string& texto, int linea, PosicionInsercion pos);
// Motivo por el que no se puede insertar ahi ("" si se puede).
std::string motivoNoInsertar(const std::string& texto, int linea, PosicionInsercion pos);
inline bool puedeInsertar(const std::string& t, int l, PosicionInsercion p) { return motivoNoInsertar(t, l, p).empty(); }

ResultadoEdicion insertarLineas(const std::string& texto, int linea, PosicionInsercion pos, const std::vector<LineaNueva>& nuevas);
ResultadoEdicion insertarPlantilla(const std::string& texto, int linea, PosicionInsercion pos, const std::string& idPlantilla);
ResultadoEdicion eliminarSentencia(const std::string& texto, int linea);
ResultadoEdicion moverSentencia(const std::string& texto, int linea, bool arriba);

// --- diagrama (geometria y flechas), en coordenadas del Diagrama ---
int figuraEn(const Diagrama& d, double x, double y);                     // indice de figura o -1
int flechaEn(const Diagrama& d, double x, double y, double tolerancia);  // indice de flecha o -1
// Decide si se ofrece "Insertar aqui" en una flecha y donde (linea de referencia + posicion). Reglas:
//   * flecha sin etiqueta que sale de una sentencia simple (Leer, Mostrar, Poner, Llamar...) -> Despues de esa sentencia;
//   * flecha sin etiqueta que sale de Inicio / de un conector hacia la primera figura de una sentencia -> Antes de ella;
//   * flecha "Si" que sale de la decision de un Si / Mientras / Para / Repetir N veces con bloque -> Dentro (al principio);
//   * flecha "No" que sale de la decision de un Mientras / Para / Repetir N veces -> Despues del bucle;
//   * flecha "Si" que sale de la decision de un Repetir ... Hasta que -> Despues del bloque;
//   * el resto (ramas "No" de un Si, casos de un Segun, flechas de retorno de bucle...) NO ofrece insercion.
bool insercionDeFlecha(const std::string& texto, const Diagrama& d, int flecha, int& linea, PosicionInsercion& pos);

}  // namespace alglen
