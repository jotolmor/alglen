Algoritmo: suma de dígitos
// Ejemplo 29: suma de dígitos
// Suma las cifras de un número: 9875 -> 9 + 8 + 7 + 5.
// Entradas de prueba (una por línea en el archivo .entrada): 9875

Pedir al usuario "Número:" y guardarlo en n.
Poner copia en n.
Poner suma en 0.
Mientras copia es mayor que 0:
    Calcular digito como resto de copia entre 10.
    Sumar digito a suma.
    Calcular copia como entero(copia / 10).
Mostrar "La suma de las cifras de", n, "es", suma.
