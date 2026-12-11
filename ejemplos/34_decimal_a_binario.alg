Algoritmo: decimal a binario
// Ejemplo 34: decimal a binario
// Divide entre 2 una y otra vez; los restos, leídos al revés, son el número en binario.
// Se prueba con 13 y 37.
// Entradas de prueba (una por línea en el archivo .entrada): 13, 37

Repetir 2 veces:
    Pedir al usuario "Número decimal:" y guardarlo en n.
    Poner copia en n.
    Poner binario en 0.
    Poner posicion en 1.
    Mientras copia es mayor que 0:
        Calcular bit como resto de copia entre 2.
        Calcular binario como binario + bit * posicion.
        Calcular posicion como posicion * 10.
        Calcular copia como entero(copia / 2).
    Mostrar n, "en binario es", binario.
