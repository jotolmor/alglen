Algoritmo: índice de masa corporal
// Ejemplo 37: índice de masa corporal
// IMC = peso / (altura * altura). Se clasifica con una cadena Si / Si no, si / Si no.
// Entradas de prueba (una por línea en el archivo .entrada): 70, 1.75

Pedir al usuario "Peso en kilos:" y guardarlo en peso.
Pedir al usuario "Altura en metros:" y guardarla en altura.
Calcular imc como peso / (altura * altura).
Mostrar "Tu IMC es", imc.
Si imc es menor que 18.5 entonces:
    Mostrar "Peso bajo".
Si no, si imc es menor que 25 entonces:
    Mostrar "Peso normal".
Si no, si imc es menor que 30 entonces:
    Mostrar "Sobrepeso".
Si no:
    Mostrar "Obesidad".
