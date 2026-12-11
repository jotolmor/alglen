# Manual de Alglen

**Aprende a programar escribiendo en español.**

Bienvenido a Alglen, un programa para escribir *algoritmos* con frases normales, ejecutarlos paso a paso y ver su **diagrama de flujo** dibujado automáticamente. Este manual te acompaña desde el primer "Hola mundo" hasta la recursión, sin dar nada por sabido. No hace falta experiencia previa: solo ganas de probar.

Cómo está organizado:

| Parte | Capítulos | De qué trata |
|---|---|---|
| Empezar | 1 y 2 | Instalar, escribir tu primer algoritmo y conocer la ventana |
| El lenguaje | 3 al 9 | Variables, entrada y salida, operaciones, decisiones, bucles, listas y funciones |
| Las herramientas | 10 al 12 | Diagramas de flujo, ejecución paso a paso y exportación a C++ y Python |
| Consulta | 13 al 15 y glosario | Catálogo de frases, errores comunes, ejercicios resueltos |

**Contenido:** 1 Instalación y primer algoritmo · 2 Recorrido del IDE · 3 Variables y tipos · 4 Entrada y salida · 5 Operaciones y expresiones · 6 Decisiones · 7 Bucles · 8 Listas · 9 Funciones y recursión · 10 Diagramas de flujo · 11 Ejecución paso a paso y depuración · 12 Exportar a C++ y Python · 13 Catálogo de frases · 14 Errores comunes · 15 Ejercicios resueltos · Glosario.

**Cómo leer los ejemplos.** Los bloques de código con este aspecto son algoritmos de Alglen que puedes copiar y pegar en el editor:

```alg
Mostrar "Esto es un algoritmo".
```

Y los bloques de "Resultado" muestran lo que aparecería en la consola:

```text
Esto es un algoritmo
```

Al final de cada tema encontrarás un apartado **Ahora tú**: un mini ejercicio con su solución. Intenta resolverlo antes de mirarla; es la mejor manera de aprender.

Los ejemplos completos viven en la carpeta `ejemplos/` y los citamos con enlaces, por ejemplo [01_hola_mundo.alg](../ejemplos/01_hola_mundo.alg).

---

# Capítulo 1. Instalación y primer algoritmo

## 1.1 Qué es un algoritmo

Un **algoritmo** es una lista ordenada de pasos para lograr algo. Una receta de cocina es un algoritmo: "bate los huevos, añade la harina, hornea 30 minutos". Si sigues los pasos en orden, obtienes el pastel.

Programar es escribir esos pasos de forma tan clara que un ordenador pueda seguirlos. Alglen te deja escribirlos casi como se los dirías a una persona:

```alg
Pedir al usuario "¿Cómo te llamas?" y guardarlo en nombre.
Mostrar "Encantado de conocerte,", nombre.
```

## 1.2 Instalar Alglen

Alglen es un único archivo, `alglen.exe`, para Windows 11. No necesita instalador ni internet:

1. Copia la carpeta de Alglen donde quieras (por ejemplo, en Documentos). Dentro hay `alglen.exe`, la carpeta `ejemplos` y la carpeta `manual`.
2. Haz doble clic en `alglen.exe`. Se abre la ventana del programa.
3. Para ver este manual dentro del programa, pulsa **F1**.

> Si eres de los que compilan el programa tú mismo, el comando es `mingw32-make alglen`, con el compilador MinGW-w64 instalado. Para usar Alglen no hace falta.

## 1.3 Tu primer algoritmo

Abre Alglen. En el editor (la zona grande de la izquierda) escribe:

```alg
Mostrar "¡Hola mundo!".
```

Pulsa **F5** (o el menú **Ejecutar**). En la consola de abajo aparece:

```text
¡Hola mundo!
```

¡Ya programaste! La palabra `Mostrar` es una **instrucción**: le dice al ordenador que escriba algo. Lo que va entre comillas es un **texto** y se muestra tal cual.

Mira el diagrama de la derecha: Alglen ha dibujado un óvalo de inicio, un paralelogramo con tu mensaje y un óvalo de fin. En el capítulo 10 aprenderás a leerlo.

## 1.4 Las reglas del juego

Estas pocas reglas valen para todo el lenguaje:

- **Una instrucción por línea.** El punto final es opcional: `Mostrar "Hola".` y `Mostrar "Hola"` son lo mismo.
- **Mayúsculas y tildes no importan.** `Según`, `segun` y `SEGUN` significan lo mismo.
- **Los bloques terminan con dos puntos** (`:`) y su contenido va con **sangría**: 4 espacios o una tecla Tab. Lo verás en cuanto lleguemos a las decisiones.
- **Comentarios** con `//`: lo que va detrás, hasta el final de la línea, se ignora. Sirven para explicarte las cosas a ti mismo.
- **Título opcional.** La primera línea puede ser `Algoritmo: título libre`.
- Los **textos** van entre comillas dobles: `"así"`. Los **números** decimales usan punto: `2.5`.

```alg
Algoritmo: saludo con comentarios
// Esto es un comentario: el ordenador lo salta.
Mostrar "Primera línea".   // También puedo comentar al final de una línea
Mostrar "Segunda línea"
```

```text
Primera línea
Segunda línea
```

## 1.5 Ahora tú

Escribe un algoritmo que muestre tu nombre en una línea y tu ciudad en otra.

**Solución:**

```alg
Mostrar "Me llamo Carlos".
Mostrar "Vivo en Sevilla".
```

Ejemplo completo: [01_hola_mundo.alg](../ejemplos/01_hola_mundo.alg).

---

# Capítulo 2. Recorrido del IDE

El **IDE** (entorno de desarrollo) es la ventana donde escribes, ejecutas y depuras. Piensa en él como la cocina completa: la encimera para preparar (el editor), el horno (el intérprete), una pizarra con el esquema de la receta (el diagrama) y las ventanillas para ver qué pasa (consola y variables).

## 2.1 La ventana

```text
+--------------------------------------------------------------+
| Archivo  Editar  Ejecutar  Diagrama  Exportar  Ayuda         |
| [Nuevo] [Abrir] [Guardar] [Ejecutar] [Paso] [Detener] [Exp.] |
+-----------------------------+--------------------------------+
|                             |                                |
|   EDITOR                    |   DIAGRAMA DE FLUJO            |
|   (aquí escribes)           |   (se dibuja solo)             |
|                             |                                |
+-----------------------------+--------------------------------+
|   CONSOLA                   |   VARIABLES                    |
|   (entrada y salida)        |   (nombre y valor actual)      |
+-----------------------------+--------------------------------+
| Barra de estado: línea, columna, mensajes                    |
+--------------------------------------------------------------+
```

- **Editor (izquierda).** Es donde escribes. Tiene numeración de líneas, colores para distinguir las frases (resaltado) y un **autocompletado** que te propone frases mientras tecleas. Si una línea no se entiende, la verás **subrayada** y, al pasar el ratón, aparece el motivo.
- **Diagrama (derecha).** Se genera a partir de tu texto cada vez que cambias algo. Puedes acercarlo, alejarlo y desplazarlo. Mientras el algoritmo se ejecuta, la figura que se está ejecutando se **ilumina**.
- **Consola (abajo).** Aquí aparece lo que muestra tu algoritmo. Cuando el algoritmo te pide un dato, la consola te hace la pregunta y espera a que escribas la respuesta y pulses Intro.
- **Variables (abajo).** Una tabla con cada variable y su valor actual. Se actualiza al ejecutar, y es especialísima en el paso a paso.
- **Barra de estado.** Muestra la línea en la que estás y los mensajes del programa.
- **Tema claro y oscuro.** Puedes elegir el que cansa menos tus ojos.

## 2.2 Los menús

| Menú | Para qué sirve |
|---|---|
| **Archivo** | Nuevo, Abrir, Guardar, Guardar como y Salir. Los algoritmos se guardan con la extensión `.alg`. |
| **Editar** | Deshacer, Rehacer, Cortar, Copiar, Pegar y Buscar. |
| **Ejecutar** | Ejecutar (F5), Paso a paso (F10) y Detener. |
| **Diagrama** | Acercar, alejar, ajustar a la ventana y exportar el diagrama como imagen PNG o como SVG. |
| **Exportar** | Convertir tu algoritmo a código C++ o a Python. |
| **Ayuda** | Este manual (F1), el catálogo de frases y la información del programa. |

> Los nombres exactos de algunas opciones pueden cambiar un poco entre versiones del programa, pero cada menú contiene lo que se describe aquí.

## 2.3 Atajos de teclado

| Tecla | Acción |
|---|---|
| **F5** | Ejecutar el algoritmo completo |
| **F10** | Ejecutar paso a paso (una instrucción cada vez) |
| **F1** | Abrir la ayuda (este manual) |
| **Ctrl+S** | Guardar |
| **Ctrl+O** | Abrir un archivo |

Las mismas acciones están en los botones de la barra de herramientas: **Nuevo, Abrir, Guardar, Ejecutar, Paso, Detener y Exportar**.

## 2.4 Abrir un ejemplo

1. Pulsa **Ctrl+O**.
2. Entra en la carpeta `ejemplos` y elige, por ejemplo, `05_promedio_notas.alg`.
3. Pulsa **F5**. La consola te preguntará "¿Cuántas notas?". Escribe `3` y pulsa Intro; luego las tres notas.
4. Fíjate cómo el diagrama de la derecha se corresponde con el texto de la izquierda.

## 2.5 Ahora tú

Abre `08_tabla_multiplicar.alg`, ejecútalo con F5 y escribe `9` cuando pregunte. Luego cambia en el editor `hasta 10` por `hasta 12` y vuelve a ejecutar. ¿Cuántas líneas muestra ahora?

**Solución:** doce líneas, de `9 x 1 = 9` a `9 x 12 = 108`.

---

# Capítulo 3. Variables y tipos

## 3.1 Qué es una variable

Una **variable** es una cajita con nombre donde el algoritmo guarda un dato. Imagina las etiquetas de los tarros de la cocina: "azúcar", "harina". Puedes cambiar lo que hay dentro, pero la etiqueta es la misma.

En Alglen **no hay que declarar** las variables: una variable nace el momento en que le das un valor por primera vez.

```alg
Poner edad en 15.
Mostrar "Tienes", edad, "años".
```

```text
Tienes 15 años
```

## 3.2 Cuatro maneras de dar un valor

Todas hacen lo mismo; elige la que te suene más natural:

```alg
Poner edad en 15.
Guardar "Lucía" en nombre.
Asignar verdadero a estudiante.
precio vale 2.5.
Calcular doble como edad * 2.
Mostrar nombre, edad, estudiante, precio, doble.
```

```text
Lucía 15 verdadero 2.5 30
```

- `Poner X en V.` · `Guardar V en X.` · `Asignar V a X.` · `X vale V.`
- `Calcular X como EXPRESIÓN.` es la que usarás cuando el valor sale de una cuenta.

Para **cambiar** una variable, simplemente le das otro valor. Puedes usar su valor anterior para calcular el nuevo:

```alg
Poner puntos en 10.
Calcular puntos como puntos + 5.
Mostrar puntos.
```

```text
15
```

Lee `Calcular puntos como puntos + 5` como: "toma lo que hay en puntos, súmale 5 y guarda el resultado otra vez en puntos". No es una ecuación matemática; es una orden.

## 3.3 Atajos para cambiar una variable

Sumar, restar, multiplicar o dividir una variable es tan común que tiene frases propias:

```alg
Poner cuenta en 100.
Sumar 50 a cuenta.
Restar 30 de cuenta.
Multiplicar cuenta por 2.
Dividir cuenta entre 4.
Mostrar cuenta.
Incrementar cuenta.
Disminuir cuenta en 10.
Mostrar cuenta.
```

```text
60
51
```

Sigue la cuenta: 100, 150, 120, 240 y 60. Luego `Incrementar` suma 1 (61) y `Disminuir cuenta en 10` resta 10 (51).

## 3.4 Los cuatro tipos de datos

| Tipo | Qué guarda | Ejemplos |
|---|---|---|
| **Número** | Enteros y decimales (con punto) | `3`, `-7`, `2.5` |
| **Texto** | Letras, palabras y frases, entre comillas dobles | `"Hola"`, `"Madrid"` |
| **Lógico** | Verdadero o falso | `verdadero`, `falso` |
| **Lista** | Varios datos juntos (capítulo 8) | `[1, 2, 3]` |

Los enteros se muestran sin decimales (`5`, no `5.0`). `"5"` entre comillas es un *texto*, no un número: con él no se puede sumar.

## 3.5 Nombres de variable

- Una sola palabra, con letras (también con tildes y ñ), dígitos y guion bajo `_`.
- No puede empezar por un dígito: `nota1` vale, `1nota` no.
- Las mayúsculas no importan: `Edad` y `edad` son la misma variable.
- Procura **nombres que se entiendan**: `precio_final` es mejor que `pf`.
- Evita nombres que sean palabras de las frases, como `y`, `o`, `a`, `de`, `en`, `por`, `entre`, `lista`, `elemento`, `valor`, `resultado` o `longitud`. Alglen podría confundirlos con parte de una frase. Para un "resultado", usa `res`, `total` o `respuesta`.

## 3.6 Usar una variable que no existe

Si usas una variable antes de darle un valor, Alglen se detiene y te lo explica:

```text
Línea 2: La variable "total" todavía no tiene valor. Dale un valor antes de usarla (por ejemplo: Poner total en 0).
```

Ocurre casi siempre por un despiste o una errata en el nombre (`totl` en vez de `total`). Lo verás con más detalle en el capítulo 14.

## 3.7 Ahora tú

Guarda tu nombre en una variable y tu año de nacimiento en otra. Calcula tu edad aproximada en 2026 y muéstrala.

**Solución:**

```alg
Poner nombre en "Carlos".
Poner nacimiento en 2000.
Calcular edad como 2026 - nacimiento.
Mostrar nombre, "tiene", edad, "años".
```

```text
Carlos tiene 26 años
```

Ejemplo completo: [02_variables_y_mostrar.alg](../ejemplos/02_variables_y_mostrar.alg).

---

# Capítulo 4. Entrada y salida

La **entrada** es lo que el usuario le da al algoritmo; la **salida**, lo que el algoritmo le devuelve. Como un camarero: toma nota del pedido (entrada) y trae el plato (salida).

## 4.1 Mostrar

`Mostrar` escribe en la consola. Tiene los sinónimos `Escribir`, `Imprimir` y `Decir`.

```alg
Poner nombre en "Marta".
Mostrar "Hola".
Escribir "Me llamo", nombre.
Imprimir "Tengo", 3, "gatos".
Decir "Adiós".
```

```text
Hola
Me llamo Marta
Tengo 3 gatos
Adiós
```

Reglas de `Mostrar`:

- Cada `Mostrar` escribe **una línea**.
- Los elementos se separan con comas y se muestran **unidos por un espacio**.
- Puedes poner `y` antes del último elemento, como al hablar:

```alg
Mostrar "Rojo", "verde" y "azul".
```

```text
Rojo verde azul
```

- Si dentro de un elemento necesitas una `y` lógica, ponla **entre paréntesis** para que no se confunda con ese `y` de enumeración:

```alg
Poner ancho en 4.
Poner alto en 3.
Mostrar "¿Cabe?", (ancho es menor que 10 y alto es menor que 5).
```

```text
¿Cabe? verdadero
```

## 4.2 Leer datos del usuario

Hay tres verbos equivalentes: `Leer`, `Pedir` y `Preguntar`.

```alg
Leer edad.
```

Esta forma corta pregunta sin explicar nada, así que lo normal es usar la forma con **pregunta**:

```alg
Pedir al usuario "¿Cuántos años tienes?" y guardarlo en edad.
Mostrar "El año que viene tendrás", edad + 1.
```

Si el usuario escribe 15:

```text
El año que viene tendrás 16
```

Otras maneras de decir lo mismo:

```alg
Preguntar "¿Cómo te llamas?" y guardarlo en nombre.
Leer "¿Cuánto cuesta?" y guardar en precio.
Pedir al usuario la edad y guardarla en edad.
```

La última no lleva comillas: en ese caso las palabras (`la edad`) se usan como pregunta.

Detalles importantes:

- La pregunta **no forma parte de la salida**: aparece en la consola para el usuario, pero no es un `Mostrar`.
- Lo que el usuario escribe se guarda en la variable. Si parece un número, se trata como número y puedes hacer cuentas con él; si no, como texto.
- Una pregunta clara ahorra confusiones: "Nota (de 0 a 10):" es mejor que "Dato:".

## 4.3 Un ejemplo completo

```alg
Pedir al usuario "Primer número:" y guardarlo en n1.
Pedir al usuario "Segundo número:" y guardarlo en n2.
Calcular suma como n1 + n2.
Mostrar "La suma es", suma.
```

Con 7 y 5:

```text
La suma es 12
```

Ejemplos del curso: [03_suma_dos_numeros.alg](../ejemplos/03_suma_dos_numeros.alg), [04_area_circulo.alg](../ejemplos/04_area_circulo.alg) y [38_texto_basico.alg](../ejemplos/38_texto_basico.alg).

## 4.4 Ahora tú

Pide la base y la altura de un triángulo y muestra su área (base por altura entre 2).

**Solución:**

```alg
Pedir al usuario "Base:" y guardarla en base.
Pedir al usuario "Altura:" y guardarla en altura.
Calcular area como base * altura / 2.
Mostrar "El área es", area.
```

Con 6 y 4 muestra `El área es 12`.

---

# Capítulo 5. Operaciones y expresiones

Una **expresión** es una fórmula que se calcula para obtener un valor: `3 + 4`, `precio * cantidad`, `edad es mayor que 17`. Puedes usarlas en casi cualquier sitio donde iría un valor.

## 5.1 Aritmética

Puedes escribir los símbolos o las palabras:

| Operación | Símbolo | En palabras |
|---|---|---|
| Suma | `+` | `más` |
| Resta | `-` | `menos` |
| Multiplicación | `*` | `por` |
| División | `/` | `entre` |
| Resto de dividir | | `resto de A entre B` |
| Potencia | | `A elevado a B` |
| Raíz cuadrada | | `raíz de A` |
| Valor absoluto | | `valor absoluto de A` |

```alg
Poner x en 17.
Poner z en 5.
Mostrar x + z, x - z, x * z, x / z.
Mostrar "Resto:", resto de x entre z.
Mostrar "Potencia:", z elevado a 2.
Mostrar "Raíz:", raíz de 81.
Poner t en -7.
Mostrar "Absoluto:", valor absoluto de t.
```

```text
22 12 85 3.4
Resto: 2
Potencia: 25
Raíz: 9
Absoluto: 7
```

El **resto** es lo que sobra al dividir: 17 entre 5 cabe 3 veces (15) y sobran 2. Es muy útil para saber si un número es par o múltiplo de otro.

Con palabras queda muy natural:

```alg
Poner precio en 12.
Poner cantidad en 3.
Poner envio en 4.
Calcular total como precio por cantidad más envio.
Mostrar "Total:", total.
```

```text
Total: 40
```

> Consejo: cuando mezcles `entre` (división) con `resto de ... entre ...`, usa paréntesis para dejarlo claro.

## 5.2 Precedencia y paréntesis

Como en matemáticas, la multiplicación y la división se hacen antes que la suma y la resta. Los paréntesis mandan sobre todo:

```alg
Mostrar 2 + 3 * 4.
Mostrar (2 + 3) * 4.
```

```text
14
20
```

## 5.3 Operaciones con texto

| Quiero... | Escribo... |
|---|---|
| Pegar dos textos | `A unido con B` |
| Contar letras | `longitud de T` |
| Pasar a mayúsculas | `mayúsculas de T` |
| Pasar a minúsculas | `minúsculas de T` |

```alg
Poner nombre en "Marta".
Calcular saludo como "Hola " unido con nombre.
Mostrar saludo.
Mostrar "Tu nombre tiene", longitud de nombre, "letras".
Mostrar mayúsculas de nombre.
```

```text
Hola Marta
Tu nombre tiene 5 letras
MARTA
```

Observa el espacio dentro de `"Hola "`: `unido con` pega los textos sin añadir nada.

## 5.4 Comparaciones: preguntas con respuesta sí o no

Una comparación da un valor **lógico**: `verdadero` o `falso`.

| Frase | Símbolo |
|---|---|
| `es igual a` | `==` |
| `es distinto de` | `!=` |
| `es mayor que` | `>` |
| `es menor que` | `<` |
| `es mayor o igual que` | `>=` |
| `es menor o igual que` | `<=` |
| `es múltiplo de` | |
| `es par` / `es impar` | |
| `está entre A y B` | |

Y `no es ...` las niega: `no es igual a`, `no es menor que`, etc.

```alg
Poner n en 12.
Mostrar n es par.
Mostrar n es múltiplo de 5.
Mostrar (n está entre 10 y 20).
Mostrar n no es igual a 12.
```

```text
verdadero
falso
verdadero
falso
```

## 5.5 Lógica: y, o, no

Combina preguntas:

- `A y B` es verdadero solo si **las dos** lo son. ("Tengo hambre **y** hay pizza.")
- `A o B` es verdadero si **al menos una** lo es. ("Voy en bus **o** en tren.")
- `no A` da la vuelta al resultado.

```alg
Poner edad en 20.
Poner tiene_carnet en verdadero.
Si edad es mayor o igual que 18 y tiene_carnet, mostrar "Puede conducir".
Si no, mostrar "No puede conducir".
```

```text
Puede conducir
```

## 5.6 Funciones predefinidas

Se escriben con paréntesis, `nombre(dato)`:

| Función | Qué hace | Ejemplo | Resultado |
|---|---|---|---|
| `raíz(a)` | Raíz cuadrada | `raíz(16)` | 4 |
| `abs(a)` | Valor absoluto | `abs(-3)` | 3 |
| `redondear(a)` | Redondea al entero más cercano | `redondear(3.6)` | 4 |
| `entero(a)` | Parte entera (quita los decimales) | `entero(7.9)` | 7 |
| `aleatorio(a, b)` | Entero al azar entre a y b | `aleatorio(1, 6)` | 1, 2, 3, 4, 5 o 6 |
| `texto(a)` | Convierte a texto | `texto(42)` | "42" |
| `número(a)` | Convierte a número | `número("12")` | 12 |

```alg
Mostrar raíz(16), abs(-3), redondear(3.6), entero(7.9).
```

```text
4 3 4 7
```

Como `aleatorio` cambia cada vez, un dado se escribe así (la salida varía en cada ejecución):

```alg
Calcular dado como aleatorio(1, 6).
Mostrar "Ha salido un", dado.
```

## 5.7 Dos trampas habituales

- **Dividir** da decimales: `7 / 2` es `3.5`. Si solo quieres la parte entera, usa `entero(7 / 2)`, que da `3`.
- **Texto no es número**: `"5" + 1` no tiene sentido. Convierte con `número("5")`.

## 5.8 Ahora tú

Pide un número de segundos y muestra cuántos minutos completos son y cuántos segundos sobran.

**Solución:**

```alg
Pedir al usuario "Segundos:" y guardarlo en segundos.
Calcular minutos como entero(segundos / 60).
Calcular sobran como resto de segundos entre 60.
Mostrar minutos, "minutos y", sobran, "segundos".
```

Con 135 muestra `2 minutos y 15 segundos`.

Ejemplos del curso: [17_invertir_numero.alg](../ejemplos/17_invertir_numero.alg) y [29_suma_de_digitos.alg](../ejemplos/29_suma_de_digitos.alg), que usan `resto` y `entero`.


---

# Capítulo 6. Decisiones

Hasta ahora el algoritmo hacía siempre lo mismo. Con las **decisiones** puede elegir un camino u otro según las circunstancias, igual que haces tú: "**si** llueve, cojo el paraguas; **si no**, voy sin él".

## 6.1 La decisión en una línea

Para casos sencillos, todo en una línea: `Si CONDICIÓN, FRASE.` y, opcionalmente, `Si no, FRASE.` en la línea siguiente.

```alg
Pedir al usuario "¿Cuántos años tienes?" y guardarlo en edad.
Si edad es mayor o igual que 18, mostrar "Eres mayor de edad".
Si no, mostrar "Eres menor de edad".
```

Con 20:

```text
Eres mayor de edad
```

La **condición** es una comparación (capítulo 5) que da verdadero o falso. Si es verdadera, se hace la frase; si no, se salta (y se hace la del `Si no`, si existe).

## 6.2 La decisión en bloque

Cuando hay que hacer varias cosas, se usa `entonces:` y las instrucciones van **con sangría** debajo:

```alg
Pedir al usuario "Nota:" y guardarla en nota.
Si nota es mayor o igual que 5 entonces:
    Mostrar "Aprobado".
    Mostrar "¡Enhorabuena!".
Si no:
    Mostrar "Suspenso".
    Mostrar "A recuperar en septiembre".
```

Con 7:

```text
Aprobado
¡Enhorabuena!
```

La sangría no es adorno: **dice qué líneas pertenecen al bloque**. Cuando vuelves a escribir pegado al margen, el bloque ha terminado.

## 6.3 Varias alternativas: Si no, si

Si hay más de dos caminos, encadena `Si no, si`:

```alg
Pedir al usuario "Temperatura:" y guardarla en grados.
Si grados es mayor que 30 entonces:
    Mostrar "Hace calor".
Si no, si grados es mayor que 15 entonces:
    Mostrar "Templado".
Si no:
    Mostrar "Hace frío".
```

Con 22:

```text
Templado
```

Se prueban las condiciones **en orden** y se hace solo el primer bloque cuya condición sea verdadera. Si ninguna lo es, se hace el `Si no:` final. Por eso el orden importa: pon primero lo más restrictivo.

## 6.4 Decisiones dentro de decisiones

Un bloque puede contener otras decisiones. Cada nivel se indica con 4 espacios más de sangría:

```alg
Pedir al usuario "Edad:" y guardarla en edad.
Pedir al usuario "¿Tienes entrada? (1 = sí, 0 = no)" y guardarla en entrada.
Si edad es mayor o igual que 18 entonces:
    Si entrada es igual a 1 entonces:
        Mostrar "Puedes pasar".
    Si no:
        Mostrar "Necesitas comprar entrada".
Si no:
    Mostrar "Eres menor: no puedes pasar".
```

## 6.5 Según: elegir entre muchos valores

Cuando comparas **una misma variable** con muchos valores concretos, `Según` es más limpio que una cadena de `Si no, si`. Es como el menú de un restaurante: según lo que elijas, te traen un plato.

```alg
Pedir al usuario "Día de la semana (1 a 7):" y guardarlo en dia.
Según dia:
    Si es 1:
        Mostrar "Lunes".
    Cuando es 6:
        Mostrar "Sábado".
    Cuando es 7:
        Mostrar "Domingo".
    En otro caso:
        Mostrar "Entre semana".
```

Con 6:

```text
Sábado
```

- Cada caso se escribe `Si es VALOR:` o `Cuando es VALOR:` (son sinónimos).
- `En otro caso:` recoge todo lo demás y es opcional.
- Los casos también pueden ser textos: `Si es "rojo":`.

Ejemplo completo: [21_calculadora_segun.alg](../ejemplos/21_calculadora_segun.alg).

## 6.6 Errores típicos con las decisiones

- **Olvidar el `entonces:` o los dos puntos** al final de un bloque.
- **Olvidar la sangría** de las líneas del bloque.
- **Poner un `Si no` suelto**, sin un `Si` justo antes y al mismo nivel de sangría.
- **Condiciones imposibles**: `Si n es mayor que 5 y n es menor que 3` nunca será verdadera.
- **Usar `=` en vez de `es igual a`**: para comparar, escribe `es igual a` o `==`.

## 6.7 Ahora tú

Pide un número y di si es positivo, negativo o cero.

**Solución:**

```alg
Pedir al usuario "Número:" y guardarlo en n.
Si n es mayor que 0 entonces:
    Mostrar "Positivo".
Si no, si n es menor que 0 entonces:
    Mostrar "Negativo".
Si no:
    Mostrar "Es cero".
```

Más ejemplos: [06_par_o_impar.alg](../ejemplos/06_par_o_impar.alg), [07_mayor_de_tres.alg](../ejemplos/07_mayor_de_tres.alg), [35_clasificar_nota.alg](../ejemplos/35_clasificar_nota.alg), [36_anio_bisiesto.alg](../ejemplos/36_anio_bisiesto.alg) y [37_indice_masa_corporal.alg](../ejemplos/37_indice_masa_corporal.alg).

---

# Capítulo 7. Bucles

Un **bucle** repite instrucciones. Si tuvieras que mostrar los números del 1 al 1000, no escribirías mil líneas: dirías "cuenta de 1 a 1000". Los bucles son esa orden.

Hay cuatro tipos; elige según lo que sepas de antemano.

| Si sabes... | Usa... |
|---|---|
| Cuántas veces exactamente | `Repetir N veces:` |
| Desde dónde y hasta dónde cuentas | `Para I desde A hasta B:` |
| Que se repite mientras algo siga siendo cierto | `Mientras CONDICIÓN:` |
| Que hay que hacerlo al menos una vez | `Repetir:` ... `Hasta que CONDICIÓN.` |

## 7.1 Repetir N veces

```alg
Repetir 3 veces:
    Mostrar "¡Hola!".
```

```text
¡Hola!
¡Hola!
¡Hola!
```

## 7.2 Para: contar con una variable

`Para` usa una variable **contador** que va cambiando sola en cada vuelta:

```alg
Para i desde 1 hasta 5:
    Mostrar "Vuelta", i.
```

```text
Vuelta 1
Vuelta 2
Vuelta 3
Vuelta 4
Vuelta 5
```

Puedes saltar de P en P, y el paso puede ser negativo para contar hacia atrás:

```alg
Para i desde 10 hasta 0 de -2 en -2:
    Mostrar i.
```

```text
10
8
6
4
2
0
```

Dentro del bucle puedes usar el contador en cualquier cuenta. Esta es la tabla de multiplicar del 3:

```alg
Para i desde 1 hasta 3:
    Mostrar "3 x", i, "=", 3 * i.
```

```text
3 x 1 = 3
3 x 2 = 6
3 x 3 = 9
```

### Acumuladores

Un patrón utilísimo: una variable que **acumula** cosas vuelta tras vuelta. Piensa en una hucha donde vas echando monedas:

```alg
Poner suma en 0.
Para i desde 1 hasta 10:
    Sumar i a suma.
Mostrar "La suma de 1 a 10 es", suma.
```

```text
La suma de 1 a 10 es 55
```

Observa que `suma` se pone a 0 **antes** del bucle. Si la dejaras sin valor, daría error (capítulo 14).

## 7.3 Mientras: repetir mientras se cumpla algo

`Mientras` comprueba la condición **antes** de cada vuelta. Si ya es falsa desde el principio, el bloque no se ejecuta ni una vez. Es como "mientras tengas hambre, sigue comiendo".

```alg
Poner saldo en 100.
Poner meses en 0.
Mientras saldo es mayor que 0:
    Restar 30 de saldo.
    Incrementar meses.
Mostrar "El dinero dura", meses, "meses".
```

```text
El dinero dura 4 meses
```

Sigue la variable `saldo`: 100, 70, 40, 10 y -20. En ese momento la condición (`saldo es mayor que 0`) falla y el bucle termina.

**Cuidado con el bucle infinito:** la condición debe poder volverse falsa. Si en el ejemplo anterior olvidaras `Restar 30 de saldo`, el saldo seguiría siendo 100 para siempre. Alglen te avisa cuando un algoritmo da demasiados pasos (ver capítulo 14).

## 7.4 Repetir ... Hasta que

Es la versión "hazlo y luego comprueba": el bloque se ejecuta **al menos una vez**. Ideal para pedir un dato hasta que sea válido:

```alg
Repetir:
    Pedir al usuario "Clave:" y guardarla en clave.
Hasta que clave es igual a 1234.
Mostrar "Bienvenido".
```

Si el usuario escribe 1111, 4321 y 1234, la consola pide la clave tres veces y, al final, muestra:

```text
Bienvenido
```

Fíjate: `Hasta que` va **alineado con `Repetir:`**, no dentro del bloque. Y la condición dice cuándo **parar** (no cuándo seguir), al revés que en `Mientras`.

## 7.5 Terminar el programa

`Terminar.` detiene todo el algoritmo en ese mismo punto. Es útil como salida de emergencia:

```alg
Poner total en 0.
Mientras verdadero:
    Pedir al usuario "Gasto (negativo para salir):" y guardarlo en gasto.
    Si gasto es menor que 0 entonces:
        Mostrar "Total gastado:", total.
        Terminar.
    Sumar gasto a total.
```

Un `Mientras verdadero` nunca acabaría solo; por eso necesita el `Terminar.` Ejemplo completo: [40_terminar_programa.alg](../ejemplos/40_terminar_programa.alg).

> Nota: la frase `Salir del bucle.` (salir de un bucle sin terminar el programa) es opcional y puede no estar disponible en tu versión. Si no la tienes, ajusta la condición del bucle para que termine.

## 7.6 Bucles dentro de bucles

Un bucle puede contener otro. Por cada vuelta del exterior, el interior da todas sus vueltas, como las horas y los minutos de un reloj:

```alg
Para fila desde 1 hasta 3:
    Para columna desde 1 hasta 2:
        Mostrar "fila", fila, "columna", columna.
```

```text
fila 1 columna 1
fila 1 columna 2
fila 2 columna 1
fila 2 columna 2
fila 3 columna 1
fila 3 columna 2
```

El [ordenamiento de burbuja](../ejemplos/14_ordenamiento_burbuja.alg) y los [números perfectos](../ejemplos/32_numeros_perfectos.alg) usan bucles anidados.

## 7.7 Ahora tú

Muestra la suma de los números pares del 1 al 20.

**Solución:**

```alg
Poner suma en 0.
Para i desde 2 hasta 20 de 2 en 2:
    Sumar i a suma.
Mostrar "La suma de los pares es", suma.
```

```text
La suma de los pares es 110
```

Más ejemplos: [08_tabla_multiplicar.alg](../ejemplos/08_tabla_multiplicar.alg), [09_suma_1_a_n.alg](../ejemplos/09_suma_1_a_n.alg), [10_factorial.alg](../ejemplos/10_factorial.alg), [22_cuenta_regresiva.alg](../ejemplos/22_cuenta_regresiva.alg), [23_adivina_el_numero.alg](../ejemplos/23_adivina_el_numero.alg), [39_sumar_hasta_cero.alg](../ejemplos/39_sumar_hasta_cero.alg) y [43_paso_de_dos.alg](../ejemplos/43_paso_de_dos.alg).

---

# Capítulo 8. Listas

Una **lista** es una variable que guarda **varios datos en orden**. Imagina una cajonera con los cajones numerados: cada cajón (posición) guarda una cosa. En Alglen **el primer cajón es el 1**.

## 8.1 Crear una lista

```alg
Crear la lista notas con 7, 5, 9.
Crear la lista compras.
Mostrar notas.
Mostrar compras.
```

```text
[7, 5, 9]
[]
```

La segunda lista está vacía: se puede llenar después.

## 8.2 Leer un elemento y medir la lista

`elemento I de L` es el elemento que ocupa la posición I (empezando por 1). `longitud de L` es cuántos elementos hay.

```alg
Crear la lista notas con 7, 5, 9.
Mostrar "El primero es", elemento 1 de notas.
Mostrar "El último es", elemento 3 de notas.
Mostrar "Hay", longitud de notas, "notas".
Calcular ultimo como longitud de notas.
Mostrar "Y el último, otra vez:", elemento ultimo de notas.
```

```text
El primero es 7
El último es 9
Hay 3 notas
Y el último, otra vez: 9
```

Para pedir un elemento que no existe (por ejemplo el 4 en una lista de 3) Alglen avisará de que la posición está fuera de la lista.

## 8.3 Agregar, quitar y cambiar

```alg
Crear la lista frutas con "manzana", "pera".
Agregar "uva" a frutas.
Mostrar frutas.
Quitar el elemento 1 de frutas.
Mostrar frutas.
Poner en el elemento 2 de frutas el valor "kiwi".
Mostrar frutas.
```

```text
[manzana, pera, uva]
[pera, uva]
[pera, kiwi]
```

- `Agregar V a L.` añade al final.
- `Quitar el elemento I de L.` elimina esa posición; los siguientes se corren un lugar.
- `Poner en el elemento I de L el valor V.` sustituye el contenido de una posición.

## 8.4 Recorrer una lista

Lo habitual es un `Para` desde 1 hasta `longitud de` la lista:

```alg
Crear la lista precios con 10, 25, 5.
Poner total en 0.
Para i desde 1 hasta longitud de precios:
    Sumar elemento i de precios a total.
Mostrar "Total:", total.
```

```text
Total: 40
```

El patrón del **máximo**: empieza suponiendo que el primero es el mayor y compara con los demás:

```alg
Crear la lista datos con 8, 3, 15, 4.
Calcular maximo como elemento 1 de datos.
Para i desde 2 hasta longitud de datos:
    Si elemento i de datos es mayor que maximo, calcular maximo como elemento i de datos.
Mostrar "El mayor es", maximo.
```

```text
El mayor es 15
```

## 8.5 Algoritmos clásicos con listas

- **Ordenar** (burbuja): [14_ordenamiento_burbuja.alg](../ejemplos/14_ordenamiento_burbuja.alg).
- **Buscar** en orden, uno por uno: [15_busqueda_lineal.alg](../ejemplos/15_busqueda_lineal.alg).
- **Buscar** en una lista ordenada partiéndola por la mitad: [16_busqueda_binaria.alg](../ejemplos/16_busqueda_binaria.alg).
- **Máximo y mínimo**: [13_maximo_minimo_lista.alg](../ejemplos/13_maximo_minimo_lista.alg).
- **Construir una lista** mientras se calcula: [11_fibonacci.alg](../ejemplos/11_fibonacci.alg) y [33_primos_hasta_n.alg](../ejemplos/33_primos_hasta_n.alg).

## 8.6 Ahora tú

Crea una lista con cinco números y muestra cuántos son mayores que 10.

**Solución:**

```alg
Crear la lista datos con 4, 12, 18, 7, 30.
Poner cuantos en 0.
Para i desde 1 hasta longitud de datos:
    Si elemento i de datos es mayor que 10, incrementar cuantos.
Mostrar "Mayores que 10:", cuantos.
```

```text
Mayores que 10: 3
```

Ejemplo relacionado: [30_listas_agregar_quitar.alg](../ejemplos/30_listas_agregar_quitar.alg) y [31_contar_pares_impares.alg](../ejemplos/31_contar_pares_impares.alg).

---

# Capítulo 9. Funciones y recursión

## 9.1 Para qué sirve una función

Una **función** es un trozo de algoritmo con nombre que puedes usar cuantas veces quieras. Como la tecla "calcular raíz" de una calculadora: le das un número y te devuelve otro, sin que tengas que saber cómo lo hace por dentro.

Ventajas: no repites código, el algoritmo queda más corto y cada pieza se puede probar por separado.

## 9.2 Definir una función

```alg
Definir función cuadrado que recibe n:
    Devolver n * n.
```

- `Definir función NOMBRE que recibe a, b:` abre el bloque. Los datos que recibe se llaman **parámetros**.
- `Devolver V.` entrega el resultado y termina la función.
- Las funciones se pueden definir **en cualquier parte** del archivo (al principio, al final...).

## 9.3 Usar una función

De tres maneras equivalentes:

```alg
Definir función cuadrado que recibe n:
    Devolver n * n.

Llamar a cuadrado con 5 y guardar el resultado en c1.
Calcular c2 como cuadrado(6).
Calcular c3 como resultado de cuadrado con 7.
Mostrar c1, c2, c3.
```

```text
25 36 49
```

- `Llamar a NOMBRE con 3, 4 y guardar el resultado en R.` guarda el resultado en una variable.
- `NOMBRE(a, b)` se usa dentro de una expresión, como `raíz(16)`.
- `resultado de NOMBRE con a, b` es la versión "en palabras".

Una función no tiene por qué devolver nada; puede limitarse a mostrar cosas:

```alg
Definir función saludar que recibe nombre:
    Mostrar "Hola", nombre.

Llamar a saludar con "Ana".
Llamar a saludar con "Luis".
```

```text
Hola Ana
Hola Luis
```

## 9.4 Cada función tiene sus propias variables

Las variables creadas **dentro** de una función son privadas de esa función: viven solo mientras se ejecuta y no se mezclan con las de fuera. Es como una cocina ajena: lo que cocinas allí no sale de allí, salvo lo que entregues con `Devolver`. Por eso, pasa a la función todo lo que necesite como **parámetro**.

```alg
Definir función potencia que recibe base, exponente:
    Poner res en 1.
    Repetir exponente veces:
        Multiplicar res por base.
    Devolver res.

Llamar a potencia con 2, 10 y guardar el resultado en r.
Mostrar "2 elevado a 10 es", r.
```

```text
2 elevado a 10 es 1024
```

Ejemplos: [24_potencia_con_funcion.alg](../ejemplos/24_potencia_con_funcion.alg) y [42_funcion_promedio.alg](../ejemplos/42_funcion_promedio.alg).

## 9.5 Recursión: una función que se llama a sí misma

Una función **recursiva** se resuelve apoyándose en una versión más pequeña de sí misma. Imagina las muñecas rusas: para abrir la muñeca grande abres la mediana, que contiene la pequeña, hasta llegar a la última, que ya no tiene nada dentro.

Toda recursión necesita dos cosas:

1. **Caso base:** el caso tan sencillo que se resuelve sin más llamadas (la muñeca pequeña).
2. **Caso recursivo:** el caso que se reduce a uno más pequeño (abrir la siguiente muñeca).

El ejemplo clásico es el **factorial**: 5! = 5 · 4 · 3 · 2 · 1 = 5 · 4!. Y 1! vale 1 (caso base).

```alg
Definir función factorial que recibe n:
    Si n es menor o igual que 1 entonces:
        Devolver 1.
    Devolver n * factorial(n - 1).

Mostrar "5! =", factorial(5).
```

```text
5! = 120
```

Cómo se calcula `factorial(3)`, paso a paso:

```text
factorial(3) = 3 * factorial(2)
                    factorial(2) = 2 * factorial(1)
                                        factorial(1) = 1     (caso base)
                    factorial(2) = 2 * 1 = 2
factorial(3) = 3 * 2 = 6
```

Las llamadas se van "apilando" hasta el caso base y luego los resultados vuelven hacia arriba.

**Si olvidas el caso base** (o nunca se alcanza), la función se llama sin parar. Alglen corta la ejecución al llegar a 1000 llamadas anidadas con el mensaje de "recursión demasiado profunda" (capítulo 14).

Otro clásico, la serie de Fibonacci (0, 1, 1, 2, 3, 5, 8, ...) donde cada número es la suma de los dos anteriores:

```alg
Definir función fib que recibe n:
    Si n es menor que 2 entonces:
        Devolver n.
    Devolver fib(n - 1) + fib(n - 2).

Mostrar fib(10).
```

```text
55
```

## 9.6 Las torres de Hanoi

Un rompecabezas con tres torres (A, B, C) y varios discos. Hay que pasar todos de A a C moviendo uno cada vez y sin poner un disco grande sobre uno pequeño. La solución recursiva cabe en cuatro líneas: "mueve los n-1 discos de arriba a la torre auxiliar, mueve el disco grande, y mueve los n-1 de nuevo encima".

```alg
Definir función mover que recibe discos, origen, destino, auxiliar:
    Si discos es igual a 0 entonces:
        Devolver 0.
    Llamar a mover con discos - 1, origen, auxiliar, destino.
    Mostrar "Mover disco", discos, "de", origen, "a", destino.
    Llamar a mover con discos - 1, auxiliar, destino, origen.

Llamar a mover con 2, "A", "C", "B".
```

```text
Mover disco 1 de A a B
Mover disco 2 de A a C
Mover disco 1 de B a C
```

Ejemplos completos: [25_factorial_recursivo.alg](../ejemplos/25_factorial_recursivo.alg), [26_fibonacci_recursivo.alg](../ejemplos/26_fibonacci_recursivo.alg), [27_hanoi_contar_movimientos.alg](../ejemplos/27_hanoi_contar_movimientos.alg) y [28_hanoi_pasos.alg](../ejemplos/28_hanoi_pasos.alg).

## 9.7 Ahora tú

Escribe una función `suma_hasta` que reciba n y devuelva 1 + 2 + ... + n **de forma recursiva** (pista: la suma hasta n es n más la suma hasta n-1; la suma hasta 0 es 0).

**Solución:**

```alg
Definir función suma_hasta que recibe n:
    Si n es igual a 0 entonces:
        Devolver 0.
    Devolver n + suma_hasta(n - 1).

Mostrar suma_hasta(4).
```

```text
10
```


---

# Capítulo 10. Diagramas de flujo

Un **diagrama de flujo** es el dibujo de un algoritmo: figuras unidas por flechas que indican el orden de los pasos. Es como el plano de un metro: no te dice cómo es cada estación por dentro, pero te enseña por dónde puedes ir y dónde hay bifurcaciones.

En Alglen **no tienes que dibujarlo**: el panel de la derecha lo genera solo a partir del texto, y siempre corresponde con tu código.

## 10.1 Los símbolos

| Figura | Nombre | Qué significa | Ejemplo de texto |
|---|---|---|---|
| Óvalo | **Inicio / Fin** | Dónde empieza y dónde termina el algoritmo | `Inicio`, `Fin` |
| Rectángulo | **Proceso** | Una acción o un cálculo | `suma = suma + i` |
| Paralelogramo | **Entrada / Salida** | Se lee o se muestra un dato | `Leer edad`, `Mostrar suma` |
| Rombo | **Decisión** | Una pregunta con dos salidas: **Sí** y **No** | `edad >= 18` |
| Rectángulo con barras laterales | **Subproceso** | Una llamada a una función | `factorial(5)` |
| Círculo pequeño | **Conector** | Un punto donde se juntan caminos | (sin texto) |
| Flecha | **Flujo** | Indica la dirección: de una figura a la siguiente | |

## 10.2 Cómo leer un diagrama

1. Empieza en el óvalo de **Inicio** y sigue las flechas **de arriba abajo**.
2. En un rectángulo o paralelogramo, haz lo que dice y pasa a la siguiente flecha.
3. En un **rombo**, responde la pregunta: sigue la flecha **Sí** si es verdadera y la **No** si es falsa.
4. Si una flecha **vuelve hacia arriba**, es un bucle: estás repitiendo pasos.
5. Termina al llegar al óvalo de **Fin**.

## 10.3 Ejemplo 1: una decisión

Este es el código:

```alg
Pedir al usuario "Edad:" y guardarla en edad.
Si edad es mayor o igual que 18, mostrar "Mayor de edad".
Si no, mostrar "Menor de edad".
```

Y este es su diagrama (en el IDE tiene colores y figuras de verdad; aquí lo dibujamos con texto):

```text
              (  Inicio  )
                   |
             / Leer edad /
                   |
            < edad >= 18 ? >
             Sí /      \ No
               /        \
 / Mostrar "Mayor     / Mostrar "Menor
   de edad" /           de edad" /
               \        /
                \      /
                  ( o )          <- conector: aquí se juntan los dos caminos
                    |
               (    Fin    )
```

Paso a paso:

1. **Inicio:** el algoritmo arranca.
2. **Paralelogramo "Leer edad":** la consola pregunta "Edad:" y guarda lo que escribas.
3. **Rombo "edad >= 18":** el programa responde la pregunta. Con 20 sale por **Sí**; con 15, por **No**.
4. **Un paralelogramo de salida** en cada rama: solo se recorre una de las dos.
5. Las ramas se juntan en el **conector** y se llega a **Fin**.

## 10.4 Ejemplo 2: un bucle

```alg
Poner suma en 0.
Para i desde 1 hasta 3:
    Sumar i a suma.
Mostrar suma.
```

```text
          (  Inicio  )
               |
         [ suma = 0 ]
               |
          [ i = 1 ]
               |
               v
        <  i <= 3 ?  >-------- No --------+
               | Sí                       |
               v                          v
      [ suma = suma + i ]          / Mostrar suma /
               |                          |
          [ i = i + 1 ]               (   Fin   )
               |
               +----> (vuelve al rombo)
```

El rombo es el "guardia" del bucle: mientras la respuesta sea **Sí**, entra al cuerpo; cuando es **No**, sale hacia abajo. La flecha que vuelve arriba es lo que hace que se repita. Si ejecutas el algoritmo con F10, verás cómo la figura iluminada recorre el dibujo:

| Paso | Figura | `i` | `suma` |
|---|---|---|---|
| 1 | `suma = 0` | | 0 |
| 2 | `i = 1` | 1 | 0 |
| 3 | `i <= 3 ?` → Sí | 1 | 0 |
| 4 | `suma = suma + i` | 1 | 1 |
| 5 | `i <= 3 ?` → Sí | 2 | 1 |
| 6 | `suma = suma + i` | 2 | 3 |
| 7 | `i <= 3 ?` → Sí | 3 | 3 |
| 8 | `suma = suma + i` | 3 | 6 |
| 9 | `i <= 3 ?` → No | 4 | 6 |
| 10 | `Mostrar suma` (muestra 6) | 4 | 6 |

## 10.5 Cómo se dibuja cada estructura

- **Decisión `Si`:** un rombo con dos ramas que se unen después.
- **`Si no, si`:** rombos encadenados, uno en la salida **No** del anterior.
- **`Según`:** una sucesión de rombos, uno por cada caso, más la salida `En otro caso`.
- **`Para`, `Mientras`, `Repetir N veces`:** un rombo antes del cuerpo, con una flecha que regresa a él.
- **`Repetir ... Hasta que`:** el cuerpo va primero y el rombo después, con la flecha de vuelta hacia arriba si la condición aún no se cumple.
- **Funciones:** cada función tiene su propio diagrama, con su Inicio y Fin; las llamadas se ven como subproceso.

## 10.6 Controles del panel de diagrama

- **Acercar y alejar** con el menú **Diagrama** o con la rueda del ratón.
- **Desplazar** arrastrando.
- **Figura en ejecución resaltada** cuando ejecutas (F5) o avanzas con F10.
- **Exportar** el diagrama como imagen **PNG** o como dibujo vectorial **SVG** (menú **Diagrama**), para ponerlo en un documento o presentación.

## 10.7 Ahora tú

Dibuja en papel el diagrama de este algoritmo y luego compáralo con el que genera Alglen:

```alg
Pedir al usuario "Número:" y guardarlo en n.
Si n es par, mostrar "Par".
Si no, mostrar "Impar".
```

**Solución:** Inicio, un paralelogramo `Leer n`, un rombo `n es par ?`, un paralelogramo `Mostrar "Par"` en la rama **Sí**, otro `Mostrar "Impar"` en la rama **No**, las dos ramas se unen y terminan en Fin.

---

# Capítulo 11. Ejecución paso a paso y depuración

## 11.1 Dos maneras de ejecutar

- **F5, Ejecutar:** corre el algoritmo de una vez hasta el final.
- **F10, Paso a paso:** ejecuta **una sola instrucción** cada vez que lo pulsas. Es como ver una película fotograma a fotograma.

Con el paso a paso verás a la vez:

- **El editor:** la línea que se va a ejecutar a continuación.
- **El diagrama:** la figura correspondiente, iluminada.
- **La tabla de variables:** el valor de cada variable justo en ese instante.
- **La consola:** lo que se ha mostrado hasta ahora (y las preguntas pendientes).

El botón **Detener** (menú **Ejecutar**) interrumpe la ejecución en cualquier momento.

## 11.2 Un ejemplo para seguir

Abre este algoritmo y pulsa **F10** repetidas veces, mirando la tabla de variables:

```alg
Poner a_pagar en 100.
Poner descuento en 10.
Calcular a_pagar como a_pagar - a_pagar * descuento / 100.
Mostrar "Pagas", a_pagar.
```

| Tras la línea | `a_pagar` | `descuento` |
|---|---|---|
| 1 | 100 | |
| 2 | 100 | 10 |
| 3 | 90 | 10 |
| 4 (muestra `Pagas 90`) | 90 | 10 |

## 11.3 Qué es depurar

**Depurar** es encontrar y arreglar los errores de un algoritmo (en inglés *bugs*, "bichos"). La técnica más fiable tiene tres pasos:

1. **Predice.** Antes de pulsar F10, piensa qué valor deberían tener las variables después de la línea.
2. **Observa.** Pulsa F10 y mira la tabla de variables.
3. **Compara.** Si coinciden, sigue. Si no, **ahí está el error**: justo en la línea que acabas de ejecutar.

Es el método del detective: no mires todo el código a ver si algo salta a la vista; avanza hasta que lo observado deje de coincidir con lo esperado.

## 11.4 Un error para cazar

Este algoritmo quiere sumar los números del 1 al 5, pero muestra 10 en vez de 15:

```alg
Poner suma en 0.
Para i desde 1 hasta 4:
    Sumar i a suma.
Mostrar suma.
```

Con F10 verás que el bucle sale cuando `i` vale 5, sin haber sumado el 5: el `hasta` debería ser 5. Es un fallo típico, **de uno de menos** (en inglés, *off-by-one*), uno de los más frecuentes en programación.

## 11.5 Trucos para depurar

- **Mostrar a mano.** Añade `Mostrar "aquí, i vale", i.` dentro del bucle para ver qué ocurre. Cuando lo arregles, bórralo.
- **Reducir el problema.** Prueba primero con datos pequeños (3 notas, no 300).
- **Un cambio a la vez.** Cambia una cosa, ejecuta y comprueba.
- **Cuando hay un error,** mira la línea que indica el mensaje y también **la anterior**: a veces el fallo nace antes.
- **Sigue el diagrama.** Si el camino iluminado no es el que esperabas, la condición de un rombo no dice lo que crees.

## 11.6 Ahora tú

Abre `12_numero_primo.alg`, ejecútalo con F10 y escribe 15. ¿Qué valor tiene `esprimo` al final y qué divisor lo ha cambiado?

**Solución:** `esprimo` pasa a `falso` cuando `divisor` vale 3 (porque 15 es múltiplo de 3); el bucle termina a continuación y se muestra `15 no es primo`.

---

# Capítulo 12. Exportar a C++ y Python

Cuando tu algoritmo funciona, puedes **traducirlo** a un lenguaje de programación profesional con el menú **Exportar**:

- **Exportar a C++...** genera un archivo `.cpp`.
- **Exportar a Python...** genera un archivo `.py`.

Es como pasar tu receta a otro idioma: el plato es el mismo y por eso es una buena forma de **empezar a leer código real**: compara tu texto en español con el resultado.

## 12.1 Un ejemplo

Este es tu algoritmo:

```alg
Pedir al usuario "Primer número:" y guardarlo en n1.
Pedir al usuario "Segundo número:" y guardarlo en n2.
Calcular suma como n1 + n2.
Mostrar "La suma es", suma.
```

Y esto es, aproximadamente, lo que obtendrás en **Python**:

```python
n1 = float(input("Primer número:"))
n2 = float(input("Segundo número:"))
suma = n1 + n2
print("La suma es", suma)
```

Y en **C++**:

```cpp
#include <iostream>

int main() {
    double n1, n2, suma;
    std::cout << "Primer número:";
    std::cin >> n1;
    std::cout << "Segundo número:";
    std::cin >> n2;
    suma = n1 + n2;
    std::cout << "La suma es" << " " << suma << std::endl;
    return 0;
}
```

> El código exacto que genera Alglen puede diferir en detalles (nombres, espacios, comentarios), pero tiene el mismo significado.

## 12.2 Cómo usar el resultado

- **Python:** guarda el archivo como `suma.py` y ejecútalo con `python suma.py` (necesitas tener Python instalado).
- **C++:** guarda como `suma.cpp` y compila con `g++ -std=c++17 suma.cpp -o suma`; luego ejecuta `suma`.

## 12.3 Correspondencias útiles

| En Alglen | En C++ | En Python |
|---|---|---|
| `Mostrar` | `std::cout <<` | `print(...)` |
| `Pedir al usuario` | `std::cin >>` | `input(...)` |
| `Si ... entonces:` | `if (...) { }` | `if ...:` |
| `Para i desde 1 hasta 5:` | `for (int i = 1; i <= 5; ++i)` | `for i in range(1, 6):` |
| `Mientras ...:` | `while (...) { }` | `while ...:` |
| `Crear la lista L` | `std::vector<...>` | `L = []` |
| `Definir función` | una función de C++ | `def` |

Dos diferencias a recordar: en Alglen las listas empiezan en la posición **1**, y en C++ y Python en la **0**; el exportador ya se ocupa de ajustarlo. Y en Python y C++ los bloques se delimitan con `:` y llaves, no con la palabra `entonces`.

## 12.4 Ahora tú

Exporta `10_factorial.alg` a Python y localiza en el archivo generado el bucle `for`. ¿Con qué número empieza y en cuál termina el contador?

**Solución:** empieza en 2 y, como `range` no incluye el último valor, termina en `n + 1` (se ejecuta hasta `n`).

---

# Capítulo 13. Catálogo de frases

Esta es la lista completa de frases que entiende Alglen, por categorías. Las reglas para leerla:

- Lo que va entre `[corchetes]` es **opcional**.
- `(a|b|c)` son **sinónimos**: puedes usar cualquiera.
- `{valor}` es una expresión (un número, una variable, una cuenta...), `{variable}` es un nombre y `{texto}` es un texto entre comillas.
- `{bloque}` indica que debajo va un bloque de instrucciones con sangría.
- El punto final de cada frase es opcional.

El catálogo se puede **regenerar automáticamente** desde el propio programa ejecutando `manual/generar_catalogo.ps1`. Lo que sigue es la versión escrita a mano a partir de la especificación del lenguaje.

<!--CATALOGO-->

### Entrada y salida

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `(Leer\|Pedir\|Preguntar) {variable}` | Pide un dato al usuario y lo guarda | `Leer edad.` |
| `(Pedir [al usuario]\|Preguntar\|Leer) {texto} y (guardarlo\|guardarla\|guardar) en {variable}` | Muestra una pregunta y guarda la respuesta | `Pedir al usuario "¿Cuántas notas?" y guardarlo en cantidad.` |
| `Pedir al usuario {palabras} y (guardarlo\|guardarla) en {variable}` | Igual, usando palabras como pregunta | `Pedir al usuario la edad y guardarla en edad.` |
| `(Mostrar\|Escribir\|Imprimir\|Decir) {valor}, {valor} [y {valor}]` | Muestra uno o varios elementos en una línea, separados por un espacio | `Mostrar "Total:", total.` |

### Variables

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Poner {variable} en {valor}` | Da un valor a una variable | `Poner suma en 0.` |
| `Guardar {valor} en {variable}` | Igual | `Guardar 5 en cantidad.` |
| `Asignar {valor} a {variable}` | Igual | `Asignar verdadero a activo.` |
| `{variable} vale {valor}` | Igual | `precio vale 2.5.` |
| `Calcular {variable} como {valor}` | Guarda el resultado de una fórmula | `Calcular area como base * altura / 2.` |
| `Sumar {valor} a {variable}` | Aumenta la variable | `Sumar nota a suma.` |
| `Restar {valor} de {variable}` | Disminuye la variable | `Restar 30 de saldo.` |
| `Multiplicar {variable} por {valor}` | Multiplica la variable | `Multiplicar fact por i.` |
| `Dividir {variable} entre {valor}` | Divide la variable | `Dividir cuenta entre 4.` |
| `Incrementar {variable} [en {valor}]` | Suma 1 (o el valor dado) | `Incrementar contador.` |
| `Disminuir {variable} [en {valor}]` | Resta 1 (o el valor dado) | `Disminuir n en 3.` |

### Operaciones y expresiones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `{a} (+\|más) {b}` | Suma | `3 más 4` |
| `{a} (-\|menos) {b}` | Resta | `10 - 3` |
| `{a} (*\|por) {b}` | Multiplica | `precio por cantidad` |
| `{a} (/\|entre) {b}` | Divide | `suma entre cantidad` |
| `resto de {a} entre {b}` | Resto de la división | `resto de n entre 10` |
| `{a} elevado a {b}` | Potencia | `2 elevado a 10` |
| `raíz de {a}` | Raíz cuadrada | `raíz de 81` |
| `valor absoluto de {a}` | Valor sin signo | `valor absoluto de t` |
| `{a} unido con {b}` | Pega dos textos | `"Hola " unido con nombre` |
| `longitud de {texto o lista}` | Número de letras o de elementos | `longitud de nombre` |
| `mayúsculas de {texto}` | Pasa a mayúsculas | `mayúsculas de nombre` |
| `minúsculas de {texto}` | Pasa a minúsculas | `minúsculas de nombre` |
| `elemento {i} de {lista}` | Lee una posición de una lista (1 = primero) | `elemento 1 de datos` |
| `{nombre}({a}, {b})` o `resultado de {nombre} con {a}, {b}` | Llama a una función en una expresión | `factorial(5)` |
| `raíz(a)`, `abs(a)`, `redondear(a)`, `entero(a)`, `aleatorio(a, b)`, `texto(a)`, `número(a)` | Funciones predefinidas | `entero(7 / 2)` |
| `{a} es igual a {b}` (o `==`) | Comparación de igualdad | `n es igual a 0` |
| `{a} es distinto de {b}` (o `!=`) | Comparación de desigualdad | `q es distinto de 0` |
| `{a} es mayor que {b}` (o `>`) | Mayor que | `edad es mayor que 17` |
| `{a} es menor que {b}` (o `<`) | Menor que | `nota es menor que 5` |
| `{a} es mayor o igual que {b}` (o `>=`) | Mayor o igual | `promedio es mayor o igual que 5` |
| `{a} es menor o igual que {b}` (o `<=`) | Menor o igual | `i es menor o igual que 10` |
| `{a} es múltiplo de {b}` | Divisible exactamente | `n es múltiplo de 3` |
| `{a} es par` / `{a} es impar` | Par o impar | `n es par` |
| `{a} está entre {b} y {c}` | Está dentro de un rango | `nota está entre 5 y 10` |
| `{a} no es ...` | Niega la comparación | `n no es igual a 0` |
| `{a} y {b}` / `{a} o {b}` / `no {a}` | Lógica | `edad es mayor que 17 y tiene_carnet` |

### Decisiones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Si {condición}, {frase}` | Decisión en una línea | `Si n es par, mostrar "Par".` |
| `Si no, {frase}` | Alternativa en una línea | `Si no, mostrar "Impar".` |
| `Si {condición} entonces: {bloque}` | Decisión en bloque | `Si nota es mayor que 4 entonces:` |
| `Si no, si {condición} entonces: {bloque}` | Otra alternativa en bloque | `Si no, si grados es mayor que 15 entonces:` |
| `Si no: {bloque}` | Lo que se hace si nada se cumplió | `Si no:` |
| `Según {valor}: {bloque}` | Elige entre varios casos | `Según opcion:` |
| `(Si\|Cuando) es {valor}: {bloque}` | Un caso dentro de Según | `Cuando es 2:` |
| `En otro caso: {bloque}` | Caso por defecto del Según | `En otro caso:` |

### Bucles

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Repetir {n} veces: {bloque}` | Repite un número fijo de veces | `Repetir 3 veces:` |
| `Para {variable} desde {a} hasta {b}: {bloque}` | Cuenta de a en 1 | `Para i desde 1 hasta 10:` |
| `Para {variable} desde {a} hasta {b} de {p} en {p}: {bloque}` | Cuenta con paso (puede ser negativo) | `Para i desde 10 hasta 0 de -2 en -2:` |
| `Mientras {condición}: {bloque}` | Repite mientras se cumpla | `Mientras n es mayor que 0:` |
| `Repetir: {bloque}` y después `Hasta que {condición}` | Repite al menos una vez, hasta que se cumpla | `Hasta que intento es igual a secreto.` |
| `Terminar` | Detiene el algoritmo | `Terminar.` |
| `Salir del bucle` | Sale del bucle actual (opcional, puede no estar disponible) | `Salir del bucle.` |

### Listas

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Crear la lista {variable}` | Crea una lista vacía | `Crear la lista compras.` |
| `Crear la lista {variable} con {valor}, {valor}, ...` | Crea una lista con datos | `Crear la lista datos con 1, 2, 3.` |
| `Agregar {valor} a {lista}` | Añade al final | `Agregar "uva" a frutas.` |
| `Quitar el elemento {i} de {lista}` | Elimina una posición | `Quitar el elemento 1 de frutas.` |
| `Poner en el elemento {i} de {lista} el valor {valor}` | Cambia una posición | `Poner en el elemento 2 de datos el valor 9.` |

### Funciones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Definir función {nombre}: {bloque}` | Crea una función sin datos de entrada | `Definir función saludar:` |
| `Definir función {nombre} que recibe {a}, {b}: {bloque}` | Crea una función con parámetros | `Definir función potencia que recibe base, exponente:` |
| `Devolver {valor}` | Entrega el resultado y sale de la función | `Devolver res.` |
| `Llamar a {nombre} con {a}, {b}` | Usa la función | `Llamar a mover con 3, "A", "C", "B".` |
| `Llamar a {nombre} con {a}, {b} y guardar el resultado en {variable}` | Usa la función y guarda lo que devuelve | `Llamar a potencia con 2, 10 y guardar el resultado en r.` |

### Otros

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `Algoritmo: {título}` | Título opcional (primera línea) | `Algoritmo: promedio de notas` |
| `// comentario` | Comentario: se ignora hasta el final de la línea | `// esto es una nota` |

<!--/CATALOGO-->

Reglas generales que se aplican a todo el catálogo: una instrucción por línea, el punto final es opcional, y las mayúsculas y las tildes no importan.

---

# Capítulo 14. Errores comunes

Equivocarse es parte de programar; todo el mundo lo hace. Alglen intenta que cada error te diga **en qué línea ocurre, qué ha pasado y cómo arreglarlo**. Los textos exactos de los mensajes pueden variar un poco entre versiones, pero el sentido es el que sigue.

## 14.1 Errores al escribir (antes de ejecutar)

### Frase no entendida

```text
Mostar "hola".
```

Alglen no ha encontrado ninguna frase con ese aspecto y te lo dice, con la **sugerencia** más parecida:

```text
Línea 1: No entiendo esta frase: Mostar "hola".
¿Quisiste decir: Mostrar "hola"?
```

**Cómo arreglarlo:** casi siempre es una errata. Mira la sugerencia o busca la frase en el catálogo (capítulo 13). Si lo que querías hacer no tiene frase, descomponlo en pasos más simples.

### Bloque sin cerrar o con mala sangría

```text
Si edad es mayor que 17 entonces
Mostrar "Adulto".
```

**Cómo arreglarlo:** el `Si ... entonces` necesita **dos puntos** al final y las líneas de su bloque deben ir **con sangría** (4 espacios o Tab):

```alg
Poner edad en 20.
Si edad es mayor que 17 entonces:
    Mostrar "Adulto".
```

### Comillas sin cerrar

```text
Mostrar "Hola.
```

**Cómo arreglarlo:** todo texto abre y cierra con comillas dobles: `Mostrar "Hola".`

### Un `Si no` huérfano

Un `Si no` debe ir justo después de un `Si` (o `Si no, si`) **al mismo nivel de sangría**. Si queda separado por otras instrucciones, no sabe a qué decisión pertenece.

## 14.2 Errores al ejecutar

### La variable no tiene valor

```text
Poner suma en 0.
Para i desde 1 hasta 3:
    Sumar i a total.
```

```text
Línea 3: La variable "total" todavía no tiene valor.
```

**Cómo arreglarlo:** la variable `total` no existe porque no se le dio valor antes. Casi siempre es un nombre mal escrito (`total` en vez de `suma`) o falta una línea como `Poner total en 0.` **antes** del bucle.

### División entre cero

```text
Poner n en 0.
Calcular inverso como 1 / n.
```

```text
Línea 2: No se puede dividir entre cero.
```

**Cómo arreglarlo:** comprueba antes que el divisor no sea cero:

```alg
Poner n en 0.
Si n es distinto de 0 entonces:
    Calcular inverso como 1 / n.
    Mostrar inverso.
Si no:
    Mostrar "No se puede dividir entre cero".
```

### Bucle infinito

```text
Poner n en 10.
Mientras n es mayor que 0:
    Mostrar n.
```

Aquí `n` nunca cambia, así que la condición siempre es verdadera. Alglen cuenta los pasos y, al pasar de un millón, se detiene:

```text
Línea 2: Parece un bucle infinito: el algoritmo ha dado más de 1000000 pasos y no termina.
```

**Cómo arreglarlo:** asegúrate de que algo dentro del bucle cambia la condición. Aquí falta `Disminuir n.`:

```alg
Poner n en 3.
Mientras n es mayor que 0:
    Mostrar n.
    Disminuir n.
```

También puedes pulsar **Detener** si ves que no acaba. Con **F10** descubrirás enseguida qué variable no cambia.

### Recursión demasiado profunda

```text
Definir función contar que recibe n:
    Devolver contar(n + 1).
```

La función se llama a sí misma sin caso base. Cada llamada queda "en espera", y al llegar a 1000 se detiene:

```text
Línea 2: Recursión demasiado profunda: la función "contar" se ha llamado a sí misma más de 1000 veces. ¿Falta el caso base?
```

**Cómo arreglarlo:** añade un caso base que pare y comprueba que cada llamada se acerque a él:

```alg
Definir función cuenta_atras que recibe n:
    Si n es menor o igual que 0 entonces:
        Devolver 0.
    Mostrar n.
    Devolver cuenta_atras(n - 1).

Llamar a cuenta_atras con 3.
```

### Posición fuera de la lista

```text
Crear la lista datos con 5, 6, 7.
Mostrar elemento 4 de datos.
```

```text
Línea 2: La lista "datos" tiene 3 elementos; no existe el elemento 4.
```

**Cómo arreglarlo:** las posiciones van de 1 a `longitud de` la lista. Revisa los límites del `Para`.

### Mezclar texto y números

`"5" + 1` no tiene sentido. Convierte con `número("5")` si el texto contiene un número. Y al contrario: `texto(5)`.

### Se acabaron los datos

Si tu algoritmo pide más datos de los que el usuario da (por ejemplo, al ejecutar con datos de prueba), se detiene al no haber más entrada. Cuenta cuántos `Pedir` se ejecutan realmente.

## 14.3 El error que no avisa: el resultado incorrecto

Lo más difícil no son los errores que Alglen detecta, sino los algoritmos que **funcionan pero dan un resultado equivocado**. Ejemplos:

- Un bucle que se queda **uno corto** (`hasta 4` en vez de `hasta 5`).
- Olvidar poner un acumulador a 0 al principio **cuando se reutiliza**.
- Escribir `es mayor que` donde iba `es mayor o igual que`.

La cura es el **paso a paso** (capítulo 11) y probar siempre con **datos pequeños de los que ya conoces el resultado**.

## 14.4 Lista rápida de comprobación

1. ¿Terminan los bloques con `:` y tienen sangría?
2. ¿Todas las variables tienen valor antes de usarse?
3. ¿Cambia algo dentro del bucle para que algún día termine?
4. ¿Hay un caso base en la función recursiva?
5. ¿Empiezan las listas en 1, no en 0?
6. ¿Están todos los textos entre comillas?

## 14.5 Ahora tú

Este algoritmo debería mostrar los números del 1 al 3, pero se queda colgado. ¿Por qué? Arréglalo.

```text
Poner i en 1.
Mientras i es menor o igual que 3:
    Mostrar i.
```

**Solución:** falta `Incrementar i.` dentro del bucle, así que `i` vale siempre 1.

```alg
Poner i en 1.
Mientras i es menor o igual que 3:
    Mostrar i.
    Incrementar i.
```

---

# Capítulo 15. Ejercicios resueltos

Diez ejercicios, de menor a mayor dificultad. Intenta cada uno por tu cuenta y mira después la solución comentada. Todos los archivos están en la carpeta `ejemplos`.

## Ejercicio 1. Hola con tu nombre

**Enunciado:** pregunta el nombre al usuario y salúdalo.

```alg
// Pedimos el nombre y lo guardamos en una variable
Pedir al usuario "¿Cómo te llamas?" y guardarlo en nombre.
// Unimos el saludo con el nombre
Mostrar "Hola", nombre.
```

Con `Marta` muestra `Hola Marta`. Ejemplos relacionados: [01_hola_mundo.alg](../ejemplos/01_hola_mundo.alg) y [38_texto_basico.alg](../ejemplos/38_texto_basico.alg).

## Ejercicio 2. Operaciones con dos números

**Enunciado:** pide dos números y muestra su suma, su resta y su producto.

```alg
Pedir al usuario "Primer número:" y guardarlo en p.
Pedir al usuario "Segundo número:" y guardarlo en q.
Mostrar "Suma:", p + q.
Mostrar "Resta:", p - q.
Mostrar "Producto:", p * q.
```

Con 7 y 5: `Suma: 12`, `Resta: 2`, `Producto: 35`. Ver [03_suma_dos_numeros.alg](../ejemplos/03_suma_dos_numeros.alg).

## Ejercicio 3. Par o impar

**Enunciado:** di si un número es par o impar.

```alg
Pedir al usuario "Número:" y guardarlo en n.
// "es par" es verdadero cuando el resto de dividir entre 2 es 0
Si n es par entonces:
    Mostrar n, "es par".
Si no:
    Mostrar n, "es impar".
```

Ver [06_par_o_impar.alg](../ejemplos/06_par_o_impar.alg).

## Ejercicio 4. Tabla de multiplicar

**Enunciado:** muestra la tabla del número que elija el usuario, del 1 al 10.

```alg
Pedir al usuario "¿Qué tabla quieres?" y guardarlo en n.
// El contador i recorre 1, 2, 3 ... 10
Para i desde 1 hasta 10:
    Mostrar n, "x", i, "=", n * i.
```

Con 7 muestra `7 x 1 = 7` ... `7 x 10 = 70`. Ver [08_tabla_multiplicar.alg](../ejemplos/08_tabla_multiplicar.alg).

## Ejercicio 5. Factorial

**Enunciado:** calcula el factorial de un número (n! = 1 · 2 · ... · n).

```alg
Pedir al usuario "¿Factorial de qué número?" y guardarlo en n.
// Un acumulador que MULTIPLICA debe empezar en 1 (no en 0)
Poner fact en 1.
Para i desde 2 hasta n:
    Multiplicar fact por i.
Mostrar "El factorial de", n, "es", fact.
```

Con 5 muestra `El factorial de 5 es 120`. Ver [10_factorial.alg](../ejemplos/10_factorial.alg) y la versión recursiva [25_factorial_recursivo.alg](../ejemplos/25_factorial_recursivo.alg).

## Ejercicio 6. El mayor de tres

**Enunciado:** pide tres números y muestra el mayor.

```alg
Pedir al usuario "Primero:" y guardarlo en p.
Pedir al usuario "Segundo:" y guardarlo en q.
Pedir al usuario "Tercero:" y guardarlo en r.
// Suponemos que el primero es el mayor y lo comparamos con los otros
Poner maximo en p.
Si q es mayor que maximo, poner maximo en q.
Si r es mayor que maximo, poner maximo en r.
Mostrar "El mayor es", maximo.
```

Con 12, 45 y 30 muestra `El mayor es 45`. Ver [07_mayor_de_tres.alg](../ejemplos/07_mayor_de_tres.alg).

## Ejercicio 7. ¿Es primo?

**Enunciado:** di si un número es primo (solo divisible entre 1 y entre sí mismo).

```alg
Pedir al usuario "Número a revisar:" y guardarlo en n.
// Suponemos que es primo y buscamos un divisor que lo desmienta
Poner esprimo en verdadero.
Si n es menor que 2, poner esprimo en falso.
Poner divisor en 2.
// Basta probar divisores hasta la raíz de n
Mientras divisor * divisor <= n y esprimo:
    Si n es múltiplo de divisor, poner esprimo en falso.
    Incrementar divisor.
Si esprimo, mostrar n, "es primo".
Si no, mostrar n, "no es primo".
```

Con 29 muestra `29 es primo`. Es una "bandera": una variable lógica que cambia si ocurre algo. Ver [12_numero_primo.alg](../ejemplos/12_numero_primo.alg) y [33_primos_hasta_n.alg](../ejemplos/33_primos_hasta_n.alg).

## Ejercicio 8. Ordenar una lista

**Enunciado:** ordena una lista de menor a mayor.

```alg
Crear la lista datos con 5, 2, 9, 1, 7.
Calcular n como longitud de datos.
// En cada pasada, el mayor va "subiendo" hacia el final como una burbuja
Para pasada desde 1 hasta n - 1:
    Para j desde 1 hasta n - pasada:
        // Si dos vecinos están al revés, los intercambiamos con una variable auxiliar
        Si elemento j de datos es mayor que elemento (j + 1) de datos entonces:
            Calcular temporal como elemento j de datos.
            Poner en el elemento j de datos el valor elemento (j + 1) de datos.
            Poner en el elemento (j + 1) de datos el valor temporal.
Mostrar datos.
```

Muestra `[1, 2, 5, 7, 9]`. Ver [14_ordenamiento_burbuja.alg](../ejemplos/14_ordenamiento_burbuja.alg).

## Ejercicio 9. Máximo común divisor

**Enunciado:** calcula el MCD de dos números con el método de Euclides.

```alg
Pedir al usuario "Primer número:" y guardarlo en primero.
Pedir al usuario "Segundo número:" y guardarlo en segundo.
Poner p en primero.
Poner q en segundo.
// Euclides: el MCD de (p, q) es el MCD de (q, resto de p entre q)
Mientras q es distinto de 0:
    Calcular r como resto de p entre q.
    Poner p en q.
    Poner q en r.
Mostrar "El MCD de", primero, "y", segundo, "es", p.
```

Con 48 y 18 muestra `El MCD de 48 y 18 es 6`. Ver [19_mcd_euclides.alg](../ejemplos/19_mcd_euclides.alg).

## Ejercicio 10. Torres de Hanoi: cuántos movimientos

**Enunciado:** calcula cuántos movimientos hacen falta para mover n discos, usando recursión.

```alg
// Para mover n discos: se mueven n-1, se mueve el grande (1) y se mueven otra vez n-1
Definir función movimientos que recibe discos:
    // Caso base: sin discos no hay nada que mover
    Si discos es igual a 0 entonces:
        Devolver 0.
    Devolver 2 * movimientos(discos - 1) + 1.

Para n desde 1 hasta 5:
    Mostrar "Discos:", n, "- movimientos:", movimientos(n).
```

```text
Discos: 1 - movimientos: 1
Discos: 2 - movimientos: 3
Discos: 3 - movimientos: 7
Discos: 4 - movimientos: 15
Discos: 5 - movimientos: 31
```

Hay una fórmula directa: 2 elevado a n, menos 1. Ver [27_hanoi_contar_movimientos.alg](../ejemplos/27_hanoi_contar_movimientos.alg) y [28_hanoi_pasos.alg](../ejemplos/28_hanoi_pasos.alg).

## Para seguir practicando

Estos ejemplos no están resueltos en el manual, pero sí en la carpeta `ejemplos`. Antes de abrirlos, intenta escribirlos tú:

- [18_palindromo_numerico.alg](../ejemplos/18_palindromo_numerico.alg): ¿un número se lee igual al revés?
- [20_conversor_temperaturas.alg](../ejemplos/20_conversor_temperaturas.alg): de Celsius a Fahrenheit y al revés, con menú.
- [23_adivina_el_numero.alg](../ejemplos/23_adivina_el_numero.alg): el juego de adivinar.
- [34_decimal_a_binario.alg](../ejemplos/34_decimal_a_binario.alg): cambiar de base.
- [41_interes_compuesto.alg](../ejemplos/41_interes_compuesto.alg): cómo crece el dinero en el banco.

---

# Glosario

**Acumulador.** Variable que va guardando un total vuelta tras vuelta en un bucle (una suma, un producto...).

**Algoritmo.** Lista ordenada y precisa de pasos para resolver un problema.

**Argumento.** El dato concreto que se entrega a una función al llamarla (`potencia con 2, 10`: los argumentos son 2 y 10).

**Bandera.** Variable lógica (verdadero o falso) que recuerda si ha ocurrido algo.

**Bloque.** Grupo de instrucciones con sangría que pertenecen a una decisión, un bucle o una función.

**Bucle.** Estructura que repite instrucciones.

**Bucle infinito.** Bucle cuya condición nunca deja de cumplirse, de modo que el algoritmo no termina.

**Caso base.** En una función recursiva, el caso más sencillo que se resuelve sin volver a llamarse.

**Catálogo.** La lista de todas las frases que entiende Alglen (capítulo 13).

**Centinela.** Valor especial que significa "se acabaron los datos" (por ejemplo, un 0 que indica fin).

**Comentario.** Texto que empieza por `//` y que el programa ignora; sirve para explicar el código.

**Condición.** Pregunta cuya respuesta es verdadero o falso y que decide qué camino sigue el algoritmo.

**Consola.** Zona del IDE donde se muestra la salida y se escriben los datos de entrada.

**Contador.** Variable que cuenta cuántas veces pasa algo o la vuelta en la que va un bucle.

**Depurar.** Buscar y corregir errores en un algoritmo.

**Diagrama de flujo.** Dibujo de un algoritmo con figuras y flechas.

**Entrada.** Datos que el usuario proporciona al algoritmo.

**Expresión.** Fórmula que se calcula y da un valor (`precio * cantidad`).

**Función.** Trozo de algoritmo con nombre que se puede usar muchas veces.

**IDE.** Entorno de desarrollo integrado: la ventana con editor, diagrama, consola y variables.

**Índice.** Posición de un elemento en una lista (en Alglen, el primero es el 1).

**Instrucción.** Una orden del algoritmo, una por línea.

**Intérprete.** La parte del programa que lee tu algoritmo y lo ejecuta instrucción por instrucción.

**Lista.** Variable que guarda varios datos en orden.

**Lógico.** Tipo de dato con solo dos valores: `verdadero` y `falso`.

**Parámetro.** Variable de una función que recibe un dato cuando la llaman.

**Recursión.** Técnica en la que una función se llama a sí misma con un problema más pequeño.

**Resto.** Lo que sobra al dividir (el resto de 17 entre 5 es 2).

**Salida.** Lo que el algoritmo muestra al usuario.

**Sangría.** Espacios (o Tab) al principio de una línea que indican a qué bloque pertenece.

**Subproceso.** Figura del diagrama que representa la llamada a una función.

**Tipo.** Clase de dato que guarda una variable: número, texto, lógico o lista.

**Variable.** Cajita con nombre donde se guarda un dato que puede cambiar.
