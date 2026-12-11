# Lenguaje de Alglen (núcleo obligatorio v0.1)

Fuente de verdad compartida por parser, catálogo, manual y ejemplos. El parser DEBE aceptar todo
lo de este documento y puede aceptar más sinónimos (el catálogo es un superconjunto).

## Reglas generales
- Una instrucción por línea. El punto final es opcional. Mayúsculas/minúsculas y tildes no importan
  (`Según` = `segun` = `SEGUN`).
- Los bloques terminan con `:` y su contenido va con sangría (4 espacios o un tab).
- Comentarios: desde `//` hasta fin de línea. Líneas en blanco se ignoran.
- Primera línea opcional: `Algoritmo: título libre`.
- Nombres de variable: una palabra (letras con tildes/ñ, dígitos, `_`), no empieza por dígito.
- Texto entre comillas dobles `"así"`. Números `3`, `2.5` (punto decimal). Lógicos `verdadero`/`falso`.
- Una variable se crea al asignarla por primera vez. Usar una no creada = error claro.

## Entrada y salida
- `Leer X.` · `Pedir X.` · `Preguntar X.`
- `Pedir al usuario "pregunta" y guardarlo en X.` (también `Preguntar "..." y guardarla en X`,
  `Leer "..." y guardar en X`). Si en lugar de comillas hay palabras
  (`Pedir al usuario la edad y guardarla en edad`), esas palabras son la pregunta.
- `Mostrar A, B y C.` · `Escribir …` · `Imprimir …` · `Decir …`
  Elementos separados por comas; el último puede ir precedido de ` y `. Se muestran unidos por un
  espacio en una línea. (Un `y` lógico dentro de un elemento debe ir entre paréntesis.)

## Variables y operaciones
- `Poner X en V.` · `Guardar V en X.` · `Asignar V a X.` · `X vale V.`
- `Calcular X como EXPRESIÓN.`
- `Sumar V a X.` · `Restar V de X.` · `Multiplicar X por V.` · `Dividir X entre V.`
- `Incrementar X.` / `Incrementar X en V.` · `Disminuir X.` / `Disminuir X en V.`

## Expresiones
- Aritmética: `+`, `-`, `*`, `/`, y en palabras `más`, `menos`, `por`, `entre` (división);
  `resto de A entre B`; `A elevado a B`; `raíz de A`; `valor absoluto de A`;
  paréntesis. Precedencia habitual.
- Texto: `A unido con B` (concatenar), `longitud de T`, `mayúsculas de T`, `minúsculas de T`.
- Comparaciones: `es igual a`, `es distinto de`, `es mayor que`, `es menor que`,
  `es mayor o igual que`, `es menor o igual que`, `es múltiplo de`, `es par`, `es impar`,
  `está entre A y B`, y los símbolos `== != < <= > >=`. `no es …` niega.
- Lógica: `y`, `o`, `no`.
- Listas: `elemento I de L` (1 = primero), `longitud de L`.
- Funciones: `NOMBRE(a, b)` o `resultado de NOMBRE con a, b`. Predefinidas: `raíz`, `abs`,
  `redondear`, `entero` (parte entera), `aleatorio(a, b)` (entero entre a y b), `texto`, `número`.

## Decisiones
- En una línea: `Si COND, FRASE.` y `Si no, FRASE.`
- En bloque: `Si COND entonces:` … `Si no, si COND entonces:` … `Si no:` …
- `Según X:` con casos `Si es V:` (o `Cuando es V:`) en bloque y `En otro caso:`.

## Bucles
- `Repetir N veces:`
- `Para I desde A hasta B:` · `Para I desde A hasta B de P en P:` (paso P, puede ser negativo)
- `Mientras COND:`
- `Repetir:` bloque, y luego en la misma sangría `Hasta que COND.` (se ejecuta al menos una vez)
- `Terminar.` (detiene el programa) · `Salir del bucle.` (opcional, v0.2)

## Listas
- `Crear la lista L.` · `Crear la lista L con 1, 2, 3.`
- `Agregar V a L.` · `Quitar el elemento I de L.`
- `Poner en el elemento I de L el valor V.`

## Funciones
- `Definir función NOMBRE:` o `Definir función NOMBRE que recibe a, b:` seguido del bloque.
  Dentro: `Devolver V.` Las funciones se definen en cualquier parte del archivo.
- Llamada como instrucción: `Llamar a NOMBRE con 3, 4.` ·
  `Llamar a NOMBRE con 3, 4 y guardar el resultado en R.`

## Ejemplo completo
```
Algoritmo: promedio de notas
Pedir al usuario "¿Cuántas notas?" y guardarlo en cantidad.
Poner suma en 0.
Para i desde 1 hasta cantidad:
    Pedir al usuario "Nota:" y guardarlo en nota.
    Sumar nota a suma.
Calcular promedio como suma entre cantidad.
Si promedio es mayor o igual que 5, mostrar "Aprobado".
Si no, mostrar "Reprobado".
Mostrar "El promedio es", promedio.
```
