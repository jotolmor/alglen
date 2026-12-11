Algoritmo: factorial recursivo
// Ejemplo 25: factorial recursivo
// Una función que se llama a sí misma: n! = n * (n-1)!, y el caso base 0! = 1! = 1.

Definir función factorial que recibe n:
    Si n es menor o igual que 1 entonces:
        Devolver 1.
    Devolver n * factorial(n - 1).

Para i desde 0 hasta 6:
    Mostrar i, "! =", factorial(i).
