Algoritmo: búsqueda lineal
// Ejemplo 15: búsqueda lineal
// Recorre la lista de principio a fin hasta encontrar el valor buscado.
// Se busca el 23 (está) y el 99 (no está).
// Entradas de prueba (una por línea en el archivo .entrada): 23, 99

Crear la lista datos con 4, 8, 15, 16, 23, 42.
Repetir 2 veces:
    Pedir al usuario "¿Qué número buscas?" y guardarlo en buscado.
    Poner i en 1.
    Poner posicion en 0.
    Mientras i <= longitud de datos y posicion es igual a 0:
        Si elemento i de datos es igual a buscado, poner posicion en i.
        Incrementar i.
    Si posicion es igual a 0 entonces:
        Mostrar buscado, "no está en la lista".
    Si no:
        Mostrar buscado, "está en la posición", posicion.
