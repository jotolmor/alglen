Algoritmo: conversor de temperaturas
// Ejemplo 20: conversor de temperaturas
// Menú con Según: 1 convierte de Celsius a Fahrenheit, 2 de Fahrenheit a Celsius.
// Se prueba con las opciones 1, 2 y una opción no válida (3).
// Entradas de prueba (una por línea en el archivo .entrada): 1, 100, 2, 212, 3, 0

Repetir 3 veces:
    Pedir al usuario "Elige 1 para C a F o 2 para F a C:" y guardarlo en opcion.
    Pedir al usuario "Temperatura:" y guardarla en grados.
    Según opcion:
        Si es 1:
            Calcular convertida como grados * 9 / 5 + 32.
            Mostrar grados, "°C son", convertida, "°F".
        Si es 2:
            Calcular convertida como (grados - 32) * 5 / 9.
            Mostrar grados, "°F son", convertida, "°C".
        En otro caso:
            Mostrar "Opción no válida".
