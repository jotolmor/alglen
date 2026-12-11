Algoritmo: máximo común divisor (Euclides)
// Ejemplo 19: máximo común divisor (Euclides)
// Euclides: se reemplaza (p, q) por (q, resto de p entre q) hasta que q vale 0. Entonces p es el MCD.
// Entradas de prueba (una por línea en el archivo .entrada): 48, 18

Pedir al usuario "Primer número:" y guardarlo en primero.
Pedir al usuario "Segundo número:" y guardarlo en segundo.
Poner p en primero.
Poner q en segundo.
Mientras q es distinto de 0:
    Calcular r como resto de p entre q.
    Poner p en q.
    Poner q en r.
Mostrar "El MCD de", primero, "y", segundo, "es", p.
