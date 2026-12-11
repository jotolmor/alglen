Algoritmo: Fibonacci recursivo
// Ejemplo 26: Fibonacci recursivo
// fib(n) = fib(n-1) + fib(n-2). Es lento para números grandes, pero muy fácil de leer.

Definir función fib que recibe n:
    Si n es menor que 2 entonces:
        Devolver n.
    Devolver fib(n - 1) + fib(n - 2).

Para i desde 0 hasta 9:
    Mostrar "Fibonacci de", i, "es", fib(i).
