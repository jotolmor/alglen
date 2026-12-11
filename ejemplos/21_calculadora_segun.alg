Algoritmo: calculadora con Según
// Ejemplo 21: calculadora con Según
// Aplica las cuatro operaciones a dos números usando Según, con las dos formas de escribir un caso.
// Entradas de prueba (una por línea en el archivo .entrada): 12, 4

Pedir al usuario "Primer número:" y guardarlo en p.
Pedir al usuario "Segundo número:" y guardarlo en q.
Para operacion desde 1 hasta 4:
    Según operacion:
        Si es 1:
            Mostrar p, "+", q, "=", p + q.
        Cuando es 2:
            Mostrar p, "-", q, "=", p - q.
        Si es 3:
            Mostrar p, "x", q, "=", p * q.
        Cuando es 4:
            Si q es igual a 0 entonces:
                Mostrar "No se puede dividir entre cero".
            Si no:
                Mostrar p, "/", q, "=", p / q.
