Algoritmo: números perfectos
// Ejemplo 32: números perfectos
// Un número es perfecto si es igual a la suma de sus divisores menores que él (6 = 1 + 2 + 3).
// Busca los perfectos hasta 30.

Para n desde 2 hasta 30:
    Poner suma en 0.
    Para d desde 1 hasta n - 1:
        Si n es múltiplo de d, sumar d a suma.
    Si suma es igual a n, mostrar n, "es un número perfecto".
