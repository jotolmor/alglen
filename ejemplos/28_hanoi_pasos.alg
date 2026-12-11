Algoritmo: torres de Hanoi: los movimientos
// Ejemplo 28: torres de Hanoi: los movimientos
// Muestra cada movimiento para pasar 3 discos de la torre A a la torre C usando la B de ayuda.

Definir función mover que recibe discos, origen, destino, auxiliar:
    Si discos es igual a 0 entonces:
        Devolver 0.
    Llamar a mover con discos - 1, origen, auxiliar, destino.
    Mostrar "Mover disco", discos, "de", origen, "a", destino.
    Llamar a mover con discos - 1, auxiliar, destino, origen.

Llamar a mover con 3, "A", "C", "B".
