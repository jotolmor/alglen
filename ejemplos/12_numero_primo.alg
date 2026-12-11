Algoritmo: número primo
// Ejemplo 12: número primo
// Un número es primo si solo se puede dividir exactamente entre 1 y entre sí mismo.
// Prueba divisores desde 2 mientras divisor * divisor no supere a n. Se prueba con 29, 15 y 1.
// Entradas de prueba (una por línea en el archivo .entrada): 29, 15, 1

Repetir 3 veces:
    Pedir al usuario "Número a revisar:" y guardarlo en n.
    Poner esprimo en verdadero.
    Si n es menor que 2, poner esprimo en falso.
    Poner divisor en 2.
    Mientras divisor * divisor <= n y esprimo:
        Si n es múltiplo de divisor, poner esprimo en falso.
        Incrementar divisor.
    Si esprimo, mostrar n, "es primo".
    Si no, mostrar n, "no es primo".
