// Alglen - catalogo de frases (fuente unica para parser, autocompletado y manual)
#include "catalogo.h"

namespace alglen {

namespace {

const char* const ES = "Entrada y salida";
const char* const VA = "Variables";
const char* const OP = "Operaciones";
const char* const DE = "Decisiones";
const char* const BU = "Bucles";
const char* const LI = "Listas";
const char* const FU = "Funciones";
const char* const OT = "Otros";

std::vector<Plantilla> construir() {
    std::vector<Plantilla> c;
    auto a = [&c](const char* id, const char* patron, const char* cat, const char* desc, const char* ej) {
        c.push_back(Plantilla{id, patron, cat, desc, ej});
    };

    // ------------------------------------------------------------ Entrada y salida
    a("leer", "leer {variable}", ES, "Pide un dato al usuario y lo guarda en una variable.", "Leer edad");
    a("pedir", "pedir {variable}", ES, "Pide un dato al usuario y lo guarda en una variable.", "Pedir nombre");
    a("preguntar", "preguntar {variable}", ES, "Pregunta un dato al usuario y lo guarda en una variable.", "Preguntar color");
    a("ingresar", "(ingresar|solicitar|capturar) {variable}", ES, "Pide que se ingrese un dato y lo guarda.", "Ingresar cantidad");
    a("leer_varios", "leer {variable}, {variable} y {variable}", ES, "Lee varios datos seguidos, uno por variable.", "Leer a, b y c");
    a("pedir_pregunta", "pedir al usuario {texto} y guardarlo en {variable}", ES,
      "Muestra una pregunta, espera la respuesta y la guarda.", R"(Pedir al usuario "¿Cuántas notas?" y guardarlo en cantidad)");
    a("preguntar_pregunta", "preguntar {texto} y guardarlo en {variable}", ES,
      "Hace una pregunta y guarda la respuesta.", R"(Preguntar "¿Cómo te llamas?" y guardarlo en nombre)");
    a("leer_guardar", "leer {texto} y guardar en {variable}", ES,
      "Muestra un mensaje, lee la respuesta y la guarda.", R"(Leer "Escribe un número:" y guardar en n)");
    a("pedir_palabras", "pedir al usuario [la] {palabras} y guardarla en {variable}", ES,
      "Si en vez de comillas pones palabras, esas palabras son la pregunta.", "Pedir al usuario la edad y guardarla en edad");
    a("solicitar_pregunta", "solicitar al usuario {texto} y guardarlo en {variable}", ES,
      "Solicita un dato con un mensaje y lo guarda.", R"(Solicitar al usuario "Tu nombre:" y guardarlo en nombre)");
    a("pedir_teclado", "pedir {texto} y guardar el resultado en {variable}", ES,
      "Pide un valor mostrando una pregunta y guarda el resultado.", R"(Pedir "Dame un número" y guardar el resultado en x)");
    a("mostrar", "mostrar {valor}", ES, "Muestra un valor o un texto en pantalla.", R"(Mostrar "Hola mundo")");
    a("mostrar_varios", "mostrar {valor}, {valor}[ y {valor}]", ES,
      "Muestra varios valores en una línea, separados por un espacio.", R"(Mostrar "El promedio es", promedio)");
    a("mostrar_y", "mostrar {valor}, {valor} y {valor}", ES,
      "El último elemento puede ir precedido de «y».", R"(Mostrar "Total:", a y b)");
    a("escribir", "escribir {valor}", ES, "Igual que Mostrar: escribe un valor en pantalla.", R"(Escribir "Hola")");
    a("imprimir", "imprimir {valor}", ES, "Igual que Mostrar: imprime un valor.", "Imprimir resultado");
    a("decir", "decir {valor}", ES, "Igual que Mostrar: dice un mensaje.", R"(Decir "Bienvenido")");
    a("visualizar", "visualizar {valor}", ES, "Igual que Mostrar: visualiza un valor.", "Visualizar total");
    a("mostrar_pantalla", "mostrar en pantalla {valor}", ES, "Muestra algo «en pantalla».", R"(Mostrar en pantalla "Listo")");
    a("mostrar_operacion", "mostrar {expresion}", ES, "Puedes mostrar directamente el resultado de una cuenta.", "Mostrar 2 + 3 * 4");

    // ------------------------------------------------------------ Variables
    a("poner", "poner {variable} en {valor}", VA, "Guarda un valor en una variable (se crea si no existe).", "Poner suma en 0");
    a("guardar", "guardar {valor} en {variable}", VA, "Guarda un valor en una variable.", "Guardar 10 en limite");
    a("asignar", "asignar {valor} a {variable}", VA, "Asigna un valor a una variable.", "Asignar 5 a x");
    a("asignar_valor", "asignar a {variable} el valor {valor}", VA, "Otra forma de asignar un valor.", "Asignar a x el valor 5");
    a("vale", "{variable} vale {valor}", VA, "La variable pasa a valer el valor indicado.", "x vale 5");
    a("igual_simbolo", "{variable} = {valor}", VA, "Asignación con el símbolo igual.", "x = 5");
    a("toma_valor", "{variable} toma el valor {valor}", VA, "La variable toma el valor indicado.", "contador toma el valor 1");
    a("establecer", "establecer {variable} en {valor}", VA, "Establece el valor de una variable.", "Establecer total en 100");
    a("definir_como", "definir {variable} como {valor}", VA, "Define una variable con un valor inicial.", "Definir limite como 10");
    a("inicializar", "inicializar {variable} en {valor}", VA, "Da un valor inicial a una variable.", "Inicializar suma en 0");
    a("calcular", "calcular {variable} como {expresion}", VA, "Calcula una expresión y guarda el resultado.", "Calcular area como base * altura");
    a("calcular_entre", "calcular {variable} como {valor} entre {valor}", VA,
      "Calcula una división con palabras.", "Calcular promedio como suma entre cantidad");
    a("calcular_igual", "calcular {variable} igual a {expresion}", VA, "Otra forma de escribir un cálculo.", "Calcular doble igual a x * 2");

    // ------------------------------------------------------------ Operaciones
    a("sumar", "sumar {valor} a {variable}", OP, "Suma un valor a una variable.", "Sumar 5 a total");
    a("acumular", "acumular {valor} en {variable}", OP, "Acumula un valor en una variable (la suma).", "Acumular nota en suma");
    a("restar", "restar {valor} de {variable}", OP, "Resta un valor a una variable.", "Restar 2 de vidas");
    a("multiplicar", "multiplicar {variable} por {valor}", OP, "Multiplica una variable por un valor.", "Multiplicar factorial por i");
    a("dividir", "dividir {variable} entre {valor}", OP, "Divide una variable entre un valor.", "Dividir total entre 2");
    a("dividir_por", "dividir {variable} por {valor}", OP, "Igual que dividir entre.", "Dividir total por 2");
    a("incrementar", "incrementar {variable}", OP, "Suma 1 a la variable.", "Incrementar contador");
    a("incrementar_en", "incrementar {variable} en {valor}", OP, "Suma un valor a la variable.", "Incrementar contador en 5");
    a("aumentar", "aumentar {variable}[ en {valor}]", OP, "Igual que Incrementar.", "Aumentar edad en 1");
    a("disminuir", "disminuir {variable}", OP, "Resta 1 a la variable.", "Disminuir vidas");
    a("disminuir_en", "disminuir {variable} en {valor}", OP, "Resta un valor a la variable.", "Disminuir vidas en 2");
    a("decrementar", "decrementar {variable}[ en {valor}]", OP, "Igual que Disminuir.", "Decrementar n");
    a("reducir", "reducir {variable} en {valor}", OP, "Resta un valor a la variable.", "Reducir stock en 3");
    a("duplicar", "duplicar {variable}", OP, "Multiplica la variable por 2.", "Duplicar x");
    a("triplicar", "triplicar {variable}", OP, "Multiplica la variable por 3.", "Triplicar x");
    a("elevar", "elevar {variable} a {valor}", OP, "Eleva la variable a una potencia.", "Elevar x a 2");

    // Expresiones (se usan dentro de Poner, Calcular, Mostrar, Si...)
    a("expr_resto", "resto de {valor} entre {valor}", OP, "Resto de una división entera.", "Calcular r como resto de 17 entre 5");
    a("expr_suma", "suma de {valor} y {valor}", OP, "Suma varios valores (también con +).", "Calcular s como suma de 3 y 4");
    a("expr_resta", "resta de {valor} y {valor}", OP, "Resta el segundo valor al primero (también con -).", "Calcular r como resta de 10 y 4");
    a("expr_producto", "producto de {valor} y {valor}", OP, "Multiplica varios valores (también con *).", "Calcular p como producto de 6 y 7");
    a("expr_cociente", "cociente de {valor} entre {valor}", OP, "Divide el primer valor entre el segundo (también con /).",
      "Calcular c como cociente de 20 entre 4");
    a("mostrar_suma", "mostrar la suma de {valor} y {valor}", OP, "Muestra el resultado de una operación sin guardarlo.",
      "Mostrar la suma de 3 y 4");
    a("expr_potencia", "{valor} elevado a {valor}", OP, "Potencia.", "Calcular p como 2 elevado a 10");
    a("expr_cuadrado", "{valor} elevado al cuadrado", OP, "Cuadrado de un valor.", "Calcular c como x elevado al cuadrado");
    a("expr_raiz", "raíz de {valor}", OP, "Raíz cuadrada.", "Calcular r como raíz de 144");
    a("expr_abs", "valor absoluto de {valor}", OP, "Valor absoluto (sin signo).", "Calcular d como valor absoluto de a - b");
    a("expr_redondear", "redondear({valor})", OP, "Redondea al entero más cercano.", "Calcular r como redondear(3.7)");
    a("expr_entero", "parte entera de {valor}", OP, "Parte entera de un número.", "Calcular e como parte entera de 7.9");
    a("expr_aleatorio", "aleatorio entre {valor} y {valor}", OP, "Número entero al azar en un rango.", "Calcular dado como aleatorio entre 1 y 6");
    a("expr_texto", "texto({valor})", OP, "Convierte un valor en texto.", "Calcular t como texto(5)");
    a("expr_numero", "número({valor})", OP, "Convierte un texto en número.", R"(Calcular n como número("42"))");
    a("expr_concatenar", "{valor} unido con {valor}", OP, "Une dos textos.", R"(Calcular saludo como "Hola, " unido con nombre)");
    a("expr_longitud", "longitud de {valor}", OP, "Cantidad de caracteres de un texto o de elementos de una lista.", "Mostrar longitud de nombre");
    a("expr_mayusculas", "mayúsculas de {texto}", OP, "Convierte un texto a mayúsculas.", "Calcular m como mayúsculas de nombre");
    a("expr_minusculas", "minúsculas de {texto}", OP, "Convierte un texto a minúsculas.", "Calcular m como minúsculas de nombre");

    // ------------------------------------------------------------ Decisiones
    a("si_linea", "si {condicion}, {frase}", DE, "Si se cumple la condición, hace la frase.",
      R"(Si edad es mayor o igual que 18, mostrar "Adulto")");
    a("si_entonces_linea", "si {condicion} entonces {frase}", DE, "Igual que la anterior, con «entonces».",
      R"(Si x > 3 entonces mostrar "grande")");
    a("si_bloque", "si {condicion} entonces:{bloque}", DE, "Si se cumple la condición, ejecuta el bloque de abajo.", "Si x > 3 entonces:");
    a("si_dos_puntos", "si {condicion}:{bloque}", DE, "Si se cumple la condición, ejecuta el bloque (sin «entonces»).", "Si nota < 5:");
    a("sino_linea", "si no, {frase}", DE, "Si no se cumplió el Si anterior, hace la frase.", R"(Si no, mostrar "Reprobado")");
    a("sino_bloque", "si no:{bloque}", DE, "Si no se cumplió el Si anterior, ejecuta el bloque.", "Si no:");
    a("sino_si", "si no, si {condicion} entonces:{bloque}", DE, "Otra condición si la anterior no se cumplió.", "Si no, si x == 0 entonces:");
    a("sino_palabra", "sino:{bloque}", DE, "Igual que «Si no:».", "Sino:");
    a("de_lo_contrario", "de lo contrario:{bloque}", DE, "Igual que «Si no:».", "De lo contrario:");
    a("en_caso_contrario", "en caso contrario, {frase}", DE, "Igual que «Si no,».", R"(En caso contrario, mostrar "otro")");
    a("segun", "según {valor}:{bloque}", DE, "Compara un valor con varios casos.", "Según opcion:");
    a("segun_dependiendo", "dependiendo de {valor}:{bloque}", DE, "Igual que «Según».", "Dependiendo de opcion:");
    a("segun_caso", "si es {valor}:{bloque}", DE, "Un caso dentro de un «Según».", "Si es 1:");
    a("cuando_caso", "cuando es {valor}:{bloque}", DE, "Un caso dentro de un «Según».", R"(Cuando es "a":)");
    a("caso", "caso {valor}:{bloque}", DE, "Un caso dentro de un «Según».", "Caso 3:");
    a("segun_otro", "en otro caso:{bloque}", DE, "El caso por defecto de un «Según».", "En otro caso:");
    a("por_defecto", "por defecto:{bloque}", DE, "El caso por defecto de un «Según».", "Por defecto:");

    // Comparaciones y lógica
    a("cmp_igual", "{valor} es igual a {valor}", DE, "Comparación: son iguales.", R"(Si clave es igual a "abc", mostrar "ok")");
    a("cmp_distinto", "{valor} es distinto de {valor}", DE, "Comparación: son diferentes.", "Si x es distinto de 0, mostrar x");
    a("cmp_mayor", "{valor} es mayor que {valor}", DE, "Comparación: mayor.", "Si x es mayor que 10, mostrar x");
    a("cmp_menor", "{valor} es menor que {valor}", DE, "Comparación: menor.", "Si x es menor que 10, mostrar x");
    a("cmp_mayor_igual", "{valor} es mayor o igual que {valor}", DE, "Comparación: mayor o igual.", "Si x es mayor o igual que 5, mostrar x");
    a("cmp_menor_igual", "{valor} es menor o igual que {valor}", DE, "Comparación: menor o igual.", "Si x es menor o igual que 5, mostrar x");
    a("cmp_multiplo", "{valor} es múltiplo de {valor}", DE, "Comparación: es divisible entre el otro.", R"(Si n es múltiplo de 3, mostrar "tres")");
    a("cmp_par", "{valor} es par", DE, "Comparación: es un número par.", R"(Si n es par, mostrar "par")");
    a("cmp_impar", "{valor} es impar", DE, "Comparación: es un número impar.", R"(Si n es impar, mostrar "impar")");
    a("cmp_entre", "{valor} está entre {valor} y {valor}", DE, "Comparación: está dentro de un rango (incluye los extremos).",
      R"(Si n está entre 1 y 10, mostrar "ok")");
    a("cmp_simbolos", "{valor} (==|!=|<|<=|>|>=) {valor}", DE, "Comparación con símbolos.", R"(Si a != b, mostrar "distintos")");
    a("cmp_no", "{valor} no es {comparacion}", DE, "Niega una comparación.", R"(Si n no es par, mostrar "impar")");
    a("cmp_y", "{condicion} y {condicion}", DE, "Se cumplen las dos condiciones.", R"(Si x > 1 y x < 10, mostrar "rango")");
    a("cmp_o", "{condicion} o {condicion}", DE, "Se cumple al menos una condición.", R"(Si x < 1 o x > 10, mostrar "fuera")");
    a("cmp_rango_natural", "{valor} es mayor que {valor} y menor que {valor}", DE,
      "El sujeto se puede omitir en la segunda parte.", R"(Si x es mayor que 1 y menor que 10, mostrar "dentro")");
    a("cmp_positivo", "{valor} es positivo|negativo", DE, "Comparación con cero.", R"(Si x es positivo, mostrar "mayor que cero")");

    // ------------------------------------------------------------ Bucles
    a("repetir_veces", "repetir {valor} veces:{bloque}", BU, "Repite el bloque una cantidad de veces.", "Repetir 3 veces:");
    a("repetir_veces_linea", "repetir {valor} veces, {frase}", BU, "Repite una frase una cantidad de veces.", R"(Repetir 3 veces, mostrar "hola")");
    a("hacer_veces", "hacer {valor} veces:{bloque}", BU, "Igual que «Repetir N veces».", "Hacer 3 veces:");
    a("para", "para {variable} desde {valor} hasta {valor}:{bloque}", BU, "Cuenta de uno en uno desde un valor hasta otro.", "Para i desde 1 hasta 10:");
    a("para_paso", "para {variable} desde {valor} hasta {valor} de {paso} en {paso}:{bloque}", BU,
      "Cuenta con un paso distinto de 1 (puede ser negativo).", "Para i desde 10 hasta 0 de -2 en -2:");
    a("para_con_paso", "para {variable} desde {valor} hasta {valor} con paso {valor}:{bloque}", BU,
      "Otra forma de indicar el paso.", "Para i desde 1 hasta 10 con paso 2:");
    a("para_bajando", "para {variable} desde {valor} hasta {valor} bajando:{bloque}", BU, "Cuenta hacia atrás de uno en uno.", "Para i desde 5 hasta 1 bajando:");
    a("para_cada", "para cada {variable} en {lista}:{bloque}", BU, "Recorre todos los elementos de una lista.", "Para cada nota en notas:");
    a("mientras", "mientras {condicion}:{bloque}", BU, "Repite el bloque mientras se cumpla la condición.", "Mientras x < 10:");
    a("mientras_que", "mientras que {condicion} hacer:{bloque}", BU, "Igual que Mientras.", "Mientras que x < 10 hacer:");
    a("repetir_bloque", "repetir:{bloque} + hasta que {condicion}", BU,
      "Repite el bloque al menos una vez, hasta que se cumpla la condición (la línea «Hasta que» va debajo, con la misma sangría que «Repetir:»).",
      "Repetir:");
    a("hasta_que", "hasta que {condicion}", BU, "Cierra un bloque «Repetir:».", "Hasta que x >= 10");
    a("repetir_hasta", "repetir hasta que {condicion}:{bloque}", BU, "Repite el bloque hasta que se cumpla la condición.", "Repetir hasta que x > 5:");
    a("terminar", "terminar", BU, "Detiene el programa.", "Terminar");
    a("detener", "detener [el programa]", BU, "Detiene el programa.", "Detener el programa");
    a("parar", "parar", BU, "Detiene el programa.", "Parar");
    a("finalizar", "finalizar [el programa]", BU, "Detiene el programa.", "Finalizar el programa");
    a("salir_programa", "salir del programa", BU, "Detiene el programa.", "Salir del programa");

    // ------------------------------------------------------------ Listas
    a("crear_lista", "crear la lista {variable}", LI, "Crea una lista vacía.", "Crear la lista notas");
    a("crear_lista_con", "crear la lista {variable} con {valor}, {valor}, ...", LI, "Crea una lista con elementos iniciales.", "Crear la lista notas con 5, 7, 9");
    a("crear_lista_vacia", "crear una lista vacía llamada {variable}", LI, "Otra forma de crear una lista vacía.", "Crear una lista vacía llamada pila");
    a("declarar_lista", "declarar la lista {variable}", LI, "Igual que Crear la lista.", "Declarar la lista datos");
    a("agregar", "agregar {valor} a {variable}", LI, "Agrega un valor al final de la lista.", "Agregar 5 a notas");
    a("anadir", "añadir {valor} a {variable}", LI, "Igual que Agregar.", "Añadir 5 a notas");
    a("agregar_final", "agregar {valor} al final de la lista {variable}", LI, "Agrega un valor al final de la lista.", "Agregar x al final de la lista notas");
    a("insertar", "insertar {valor} en {variable}", LI, "Igual que Agregar.", "Insertar 3 en notas");
    a("quitar_elemento", "quitar el elemento {indice} de {variable}", LI, "Quita un elemento de la lista (1 = primero).", "Quitar el elemento 2 de notas");
    a("eliminar_elemento", "eliminar el elemento {indice} de {variable}", LI, "Igual que Quitar.", "Eliminar el elemento i de notas");
    a("borrar_elemento", "borrar el elemento {indice} de {variable}", LI, "Igual que Quitar.", "Borrar el elemento 1 de notas");
    a("quitar_ultimo", "quitar el último elemento de {variable}", LI, "Quita el último elemento de la lista.", "Quitar el último elemento de notas");
    a("quitar_primero", "quitar el primer elemento de {variable}", LI, "Quita el primer elemento de la lista.", "Quitar el primer elemento de notas");
    a("invertir_lista", "invertir la lista {variable}", LI, "Invierte el orden de los elementos de la lista (el último pasa a ser el primero).", "Invertir la lista notas");
    a("invertir_orden", "invertir el orden de la lista {variable}", LI, "Igual que Invertir la lista.", "Invertir el orden de la lista notas");
    a("poner_elemento", "poner en el elemento {indice} de {variable} el valor {valor}", LI, "Cambia el valor de un elemento de la lista.",
      "Poner en el elemento 2 de notas el valor 8");
    a("cambiar_elemento", "cambiar el elemento {indice} de {variable} por {valor}", LI, "Igual que la anterior.", "Cambiar el elemento 1 de notas por 9");
    a("asignar_elemento", "asignar al elemento {indice} de {variable} el valor {valor}", LI, "Igual que la anterior.", "Asignar al elemento 1 de notas el valor 4");
    a("corchetes", "{variable}[{indice}] = {valor}", LI, "Cambia un elemento usando corchetes.", "notas[1] = 5");
    a("expr_elemento", "elemento {indice} de {lista}", LI, "Obtiene un elemento de la lista (1 = primero).", "Mostrar elemento 1 de notas");
    a("expr_primer", "primer elemento de {lista}", LI, "Obtiene el primer elemento.", "Mostrar primer elemento de notas");
    a("expr_ultimo", "último elemento de {lista}", LI, "Obtiene el último elemento.", "Mostrar último elemento de notas");
    a("expr_cantidad", "cantidad de elementos de {lista}", LI, "Cantidad de elementos de la lista.", "Mostrar cantidad de elementos de notas");

    // ------------------------------------------------------------ Funciones
    a("definir_funcion", "definir función {nombre}:{bloque}", FU, "Define una función sin parámetros.", "Definir función saludar:");
    a("definir_con_params", "definir función {nombre} que recibe {variable}, {variable}:{bloque}", FU,
      "Define una función con parámetros.", "Definir función sumar que recibe a, b:");
    a("definir_parentesis", "definir función {nombre}({variable}, ...):{bloque}", FU, "Define una función con paréntesis.", "Definir función doble(x):");
    a("crear_funcion", "crear función {nombre} que recibe {variable} y {variable}:{bloque}", FU, "Igual que Definir función.", "Crear función area que recibe base y altura:");
    a("funcion_corta", "función {nombre}({variable}):{bloque}", FU, "Forma corta de definir una función.", "Función cubo(x):");
    a("devolver", "devolver {valor}", FU, "Termina la función y entrega un valor.", "Devolver x * 2");
    a("retornar", "retornar {valor}", FU, "Igual que Devolver.", "Retornar resultado");
    a("devolver_nada", "devolver", FU, "Termina la función sin entregar valor.", "Devolver");
    a("llamar", "llamar a {nombre}", FU, "Ejecuta una función.", "Llamar a saludar");
    a("llamar_con", "llamar a {nombre} con {valor}, {valor}", FU, "Ejecuta una función con argumentos.", "Llamar a sumar con 3, 4");
    a("llamar_guardar", "llamar a {nombre} con {valor}, {valor} y guardar el resultado en {variable}", FU,
      "Ejecuta una función y guarda lo que devuelve.", "Llamar a sumar con 3, 4 y guardar el resultado en r");
    a("llamar_guardando", "llamar a {nombre} con {valor} guardando el resultado en {variable}", FU, "Igual que la anterior.",
      "Llamar a doble con 5 guardando el resultado en d");
    a("invocar", "invocar a {nombre}", FU, "Igual que Llamar.", "Invocar a saludar");
    a("ejecutar_funcion", "ejecutar {nombre}", FU, "Igual que Llamar.", "Ejecutar saludar");
    a("expr_resultado_de", "resultado de {nombre} con {valor}, {valor}", FU, "Usa lo que devuelve una función dentro de una expresión.",
      "Poner r en resultado de doble con 5");
    a("expr_llamada", "{nombre}({valor}, {valor})", FU, "Llamada a una función dentro de una expresión.", "Poner r en doble(5)");

    // ------------------------------------------------------------ Otros
    a("algoritmo", "algoritmo: {título}", OT, "Título opcional del programa (primera línea).", "Algoritmo: promedio de notas");
    a("comentario", "{frase} // {comentario}", OT, "Todo lo que va después de // se ignora.", R"(Mostrar "hola" // saludo)");

    return c;
}

}  // namespace

const std::vector<Plantilla>& catalogo() {
    static const std::vector<Plantilla> c = construir();
    return c;
}

}  // namespace alglen
