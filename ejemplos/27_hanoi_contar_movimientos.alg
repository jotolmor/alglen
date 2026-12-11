Algoritmo: torres de Hanoi: contar movimientos
// Ejemplo 27: torres de Hanoi: contar movimientos
// Mover n discos cuesta el doble de mover n-1 discos, más uno. Resultado: 2^n - 1 movimientos.

Definir función movimientos que recibe discos:
    Si discos es igual a 0 entonces:
        Devolver 0.
    Devolver 2 * movimientos(discos - 1) + 1.

Para n desde 1 hasta 5:
    Mostrar "Discos:", n, "- movimientos:", movimientos(n).
