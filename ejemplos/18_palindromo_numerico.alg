Algoritmo: palíndromo numérico
// Ejemplo 18: palíndromo numérico
// Un número es palíndromo si se lee igual de izquierda a derecha que de derecha a izquierda.
// Entradas de prueba (una por línea en el archivo .entrada): 12321, 12345

Repetir 2 veces:
    Pedir al usuario "Número:" y guardarlo en n.
    Poner copia en n.
    Poner invertido en 0.
    Mientras copia es mayor que 0:
        Calcular digito como resto de copia entre 10.
        Calcular invertido como invertido * 10 + digito.
        Calcular copia como entero(copia / 10).
    Si invertido es igual a n, mostrar n, "es palíndromo".
    Si no, mostrar n, "no es palíndromo".
