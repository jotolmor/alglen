Algoritmo: sumar hasta que llegue un cero
// Ejemplo 39: sumar hasta que llegue un cero
// Lee números hasta que el usuario escribe 0 (el centinela), y muestra cuántos fueron y cuánto suman.
// Entradas de prueba (una por línea en el archivo .entrada): 5, 10, 3, 0

Poner suma en 0.
Poner cantidad en 0.
Repetir:
    Pedir al usuario "Número (0 para terminar):" y guardarlo en n.
    Si n es distinto de 0 entonces:
        Sumar n a suma.
        Incrementar cantidad.
Hasta que n es igual a 0.
Mostrar "Escribiste", cantidad, "números que suman", suma.
