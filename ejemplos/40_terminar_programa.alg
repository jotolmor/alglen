Algoritmo: terminar el programa
// Ejemplo 40: terminar el programa
// Terminar. detiene todo el algoritmo en cualquier punto; aquí corta un bucle que nunca acabaría solo.
// Entradas de prueba (una por línea en el archivo .entrada): 12.5, 7.5, 30, -1

Poner total en 0.
Mientras verdadero:
    Pedir al usuario "Gasto (negativo para salir):" y guardarlo en gasto.
    Si gasto es menor que 0 entonces:
        Mostrar "Total gastado:", total.
        Terminar.
    Sumar gasto a total.
Mostrar "Esto no se muestra nunca".
