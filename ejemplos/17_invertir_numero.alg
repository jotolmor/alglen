Algoritmo: invertir un número
// Ejemplo 17: invertir un número
// Da la vuelta a las cifras de un número sacando la última cifra con el resto entre 10.
// (Invertir texto letra por letra no se incluye: el lenguaje v0.1 no puede leer letras sueltas.)
// Entradas de prueba (una por línea en el archivo .entrada): 12345

Pedir al usuario "Número:" y guardarlo en n.
Poner copia en n.
Poner invertido en 0.
Mientras copia es mayor que 0:
    Calcular digito como resto de copia entre 10.
    Calcular invertido como invertido * 10 + digito.
    Calcular copia como entero(copia / 10).
Mostrar n, "al revés es", invertido.
