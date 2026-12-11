Algoritmo: adivina el número
// Ejemplo 23: adivina el número
// Repetir ... Hasta que: el bloque se ejecuta al menos una vez y se repite hasta acertar.
// El número secreto es 42; las entradas de prueba son 50, 30 y 42.
// Entradas de prueba (una por línea en el archivo .entrada): 50, 30, 42

Poner secreto en 42.
Poner intentos en 0.
Repetir:
    Pedir al usuario "¿Qué número crees que es?" y guardarlo en intento.
    Incrementar intentos.
    Si intento es mayor que secreto entonces:
        Mostrar "Muy alto".
    Si no, si intento es menor que secreto entonces:
        Mostrar "Muy bajo".
Hasta que intento es igual a secreto.
Mostrar "¡Adivinaste en", intentos, "intentos!".
