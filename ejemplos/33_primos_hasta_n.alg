Algoritmo: primos hasta 30
// Ejemplo 33: primos hasta 30
// Reúne en una lista todos los primos hasta 30 probando todos los divisores posibles.

Crear la lista primos.
Para n desde 2 hasta 30:
    Poner esprimo en verdadero.
    Para d desde 2 hasta n - 1:
        Si n es múltiplo de d, poner esprimo en falso.
    Si esprimo, agregar n a primos.
Mostrar "Primos hasta 30:", primos.
