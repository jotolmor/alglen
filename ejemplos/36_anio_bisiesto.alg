Algoritmo: año bisiesto
// Ejemplo 36: año bisiesto
// Un año es bisiesto si es múltiplo de 4, salvo los múltiplos de 100 que no lo sean de 400.
// Se prueba con 2000, 1900, 2024 y 2023.
// Entradas de prueba (una por línea en el archivo .entrada): 2000, 1900, 2024, 2023

Repetir 4 veces:
    Pedir al usuario "Año:" y guardarlo en anio.
    Si anio es múltiplo de 400 entonces:
        Mostrar anio, "es bisiesto".
    Si no, si anio es múltiplo de 100 entonces:
        Mostrar anio, "no es bisiesto".
    Si no, si anio es múltiplo de 4 entonces:
        Mostrar anio, "es bisiesto".
    Si no:
        Mostrar anio, "no es bisiesto".
