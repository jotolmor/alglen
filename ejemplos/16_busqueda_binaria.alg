Algoritmo: búsqueda binaria
// Ejemplo 16: búsqueda binaria
// Busca en una lista ORDENADA partiéndola por la mitad una y otra vez.
// Se busca el 23 (está) y el 50 (no está).
// Entradas de prueba (una por línea en el archivo .entrada): 23, 50

Crear la lista datos con 2, 5, 8, 12, 16, 23, 38, 56, 72, 91.
Repetir 2 veces:
    Pedir al usuario "¿Qué número buscas?" y guardarlo en buscado.
    Poner bajo en 1.
    Calcular alto como longitud de datos.
    Poner posicion en 0.
    Poner pasos en 0.
    Mientras bajo <= alto y posicion es igual a 0:
        Calcular medio como entero((bajo + alto) / 2).
        Incrementar pasos.
        Si elemento medio de datos es igual a buscado entonces:
            Poner posicion en medio.
        Si no, si elemento medio de datos es menor que buscado entonces:
            Calcular bajo como medio + 1.
        Si no:
            Calcular alto como medio - 1.
    Si posicion es igual a 0 entonces:
        Mostrar buscado, "no está; se hicieron", pasos, "comparaciones".
    Si no:
        Mostrar buscado, "está en la posición", posicion, "tras", pasos, "comparaciones".
