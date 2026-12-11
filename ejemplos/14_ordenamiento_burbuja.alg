Algoritmo: ordenamiento de burbuja
// Ejemplo 14: ordenamiento de burbuja
// Ordena una lista de menor a mayor intercambiando vecinos que están al revés.

Crear la lista datos con 5, 2, 9, 1, 7.
Calcular n como longitud de datos.
Mostrar "Antes:", datos.
Para pasada desde 1 hasta n - 1:
    Para j desde 1 hasta n - pasada:
        Si elemento j de datos es mayor que elemento (j + 1) de datos entonces:
            Calcular temporal como elemento j de datos.
            Poner en el elemento j de datos el valor elemento (j + 1) de datos.
            Poner en el elemento (j + 1) de datos el valor temporal.
Mostrar "Después:", datos.
