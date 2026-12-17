# Manual de Alglen

**Aprende a programar escribiendo en español.**

Bienvenido a Alglen, un programa para escribir *algoritmos* con frases normales, ejecutarlos paso a paso y ver su **diagrama de flujo** dibujado automáticamente. Este manual te acompaña desde el primer "Hola mundo" hasta la recursión, sin dar nada por sabido. No hace falta experiencia previa: solo ganas de probar.

Cómo está organizado:

| Parte | Capítulos | De qué trata |
|---|---|---|
| Empezar | 1 y 2 | Instalar, escribir tu primer algoritmo y conocer la ventana |
| El lenguaje | 3 al 9 | Variables, entrada y salida, operaciones, decisiones, bucles, listas y funciones |
| Las herramientas | 10 al 12 | Diagramas de flujo (también para editar el algoritmo), ejecución paso a paso y exportación a C++ y Python |
| Consulta | 13 al 15, apéndices y glosario | Catálogo de frases, errores comunes, ejercicios resueltos |

**Contenido:** 1 Instalación y primer algoritmo · 2 Recorrido del IDE · 3 Variables y tipos · 4 Entrada y salida · 5 Operaciones y expresiones · 6 Decisiones · 7 Bucles · 8 Listas · 9 Funciones y recursión · 10 Diagramas de flujo · 11 Ejecución paso a paso y depuración · 12 Exportar a C++ y Python · 13 Catálogo de frases · 14 Errores comunes · 15 Ejercicios resueltos · Apéndice A Novedades de la versión 0.1 · Apéndice B Novedades de la versión 0.2 · Apéndice C Novedades de la versión 0.3 · Apéndice D Novedades de la versión 0.4 · Apéndice E Novedades de la versión 0.5 · Apéndice F Novedades de la versión 0.6 · Apéndice G Novedades de la versión 0.7 · Apéndice H Novedades de la versión 0.8 · Apéndice I Novedades de la versión 0.9 · Glosario.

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

Alglen es un **programa portátil**: no tiene instalador ni necesita internet ni instalar nada más (ni Java, ni Python, ni compiladores). Todo el programa es un único archivo, `alglen.exe`, que funciona en Windows 11.

Tu copia de Alglen vive en la carpeta **Documentos\Alglen** (en inglés, `Documents\Alglen`). Dentro encontrarás:

| Elemento | Para qué sirve |
|---|---|
| `alglen.exe` | El programa. Un solo archivo, sin dependencias. |
| `ejemplos` | 43 algoritmos de ejemplo (archivos `.alg`) que se citan a lo largo de este manual. |
| `manual` | Este manual (`manual.html` para leerlo en el navegador y `manual.md`). |
| `asociar_alg.ps1` | Un pequeño script que hace que los archivos `.alg` se abran con Alglen (ver más abajo). |

Además, en el **Escritorio** hay un acceso directo llamado **Alglen**.

**Para abrir Alglen:** haz doble clic en el acceso directo **Alglen** del Escritorio o directamente en `alglen.exe`. Se abre la ventana del programa.

**Para abrir un algoritmo ya guardado** tienes tres caminos:

1. **Doble clic en un archivo `.alg`.** Se abre en Alglen, en una pestaña (explicamos enseguida cómo se configura esto). Si ya tienes Alglen abierto, el archivo se añade como una pestaña nueva de esa misma ventana (y la ventana pasa al frente); si no, se abre Alglen con él. Así puedes hacer doble clic en varios `.alg` desde el Explorador y acabar con todos en pestañas de una sola ventana. Si la ventana abierta está ocupada con un cuadro de diálogo, o si lanzas `alglen.exe` sin ningún archivo, se abre una ventana nueva.
2. **Menú Archivo > Abrir** (o **Ctrl+O**) dentro del programa, y eliges el archivo; se abre en una pestaña nueva.
3. **Arrastrar el archivo `.alg`** encima del icono de `alglen.exe` (o del acceso directo del Escritorio), o directamente **dentro de la ventana de Alglen** si ya está abierta: la puedes soltar sobre el editor, el diagrama, la consola o cualquier otra zona. Si arrastras varios archivos a la vez, **cada uno se abre en su propia pestaña** (ver el apartado 2.9). Si ya tenías ese archivo abierto, Alglen solo cambia a su pestaña; no lo abre dos veces.

**Para leer este manual dentro del programa**, pulsa **F1** (o el menú **Ayuda > Manual**). Se abre `manual.html` en tu navegador; Alglen lo busca en la carpeta `manual` que está junto a `alglen.exe`.

### Asociar los archivos .alg (doble clic)

Para que el doble clic en un `.alg` abra Alglen, Windows necesita saberlo. Esa "asociación" se hace con el script `asociar_alg.ps1`, que viene en la carpeta de Alglen. Se aplica solo a **tu usuario** (no pide permisos de administrador) y no toca nada más del sistema.

Si no estuviera hecha, o si **mueves la carpeta de Alglen a otro sitio** (por ejemplo, a un pendrive o a otra ubicación), hay que ejecutar el script otra vez desde la nueva carpeta. Abre una ventana de PowerShell en la carpeta de Alglen (en el Explorador, clic derecho en un hueco de la carpeta y **Abrir en Terminal**) y escribe:

```text
powershell -ExecutionPolicy Bypass -File asociar_alg.ps1
```

Si todo va bien, el script termina con el mensaje `Listo: los archivos .alg ahora se abren con Alglen.`

Si mueves la carpeta, recuerda también que el acceso directo del Escritorio sigue apuntando al lugar antiguo: crea uno nuevo (clic derecho sobre `alglen.exe`, **Mostrar más opciones > Enviar a > Escritorio**).

> Si eres de los que compilan el programa tú mismo, el comando es `mingw32-make alglen`, con el compilador MinGW-w64 instalado. Para usar Alglen no hace falta.

## 1.3 Tu primer algoritmo paso a paso

Vamos a ejecutar un algoritmo completo en cinco pasos.

**Paso 1. Abre Alglen.** El editor (la zona grande de arriba a la izquierda) ya contiene un algoritmo de muestra, para que puedas probar enseguida:

```alg
Algoritmo: Mi primer algoritmo
// Escribe una frase por línea. Pulsa F5 para ejecutar o F10 para ir paso a paso.
Pedir al usuario "¿Cómo te llamas?" y guardarlo en nombre.
Mostrar "Hola,", nombre.
```

**Paso 2. Pulsa F5** (o el botón **▶ Ejecutar**, o el menú **Ejecutar > Ejecutar**). Alglen analiza el texto y empieza a ejecutarlo.

**Paso 3. Responde en la consola.** La consola (abajo a la izquierda) muestra la pregunta `¿Cómo te llamas?` y aparece una casilla para escribir. Teclea tu nombre, por ejemplo `Marta`, y pulsa **Intro**.

**Paso 4. Mira el resultado.** Lo que escribiste queda en la consola precedido de `>`, y debajo aparece la salida del algoritmo. Al final, Alglen avisa de que ha acabado:

```text
¿Cómo te llamas?
> Marta
Hola, Marta
— El programa terminó —
```

**Paso 5. Mira el resto de la ventana.** En la tabla **Variables** (abajo a la derecha) aparece `nombre`, de tipo `texto`, con el valor `"Marta"`. Y en el **diagrama** (arriba a la derecha) tienes el dibujo del algoritmo: un óvalo de inicio, un paralelogramo `Leer nombre`, otro con `Mostrar "Hola,", nombre` y un óvalo de fin. En el capítulo 10 aprenderás a leerlo. La barra de estado, abajo del todo, dice `Terminó correctamente`.

Ahora escribe tu propio algoritmo. Pulsa **Ctrl+A** (seleccionar todo), escribe esto encima y vuelve a pulsar **F5**:

```alg
Mostrar "¡Hola mundo!".
```

En la consola aparece:

<!--nocomprobar-->
```text
¡Hola mundo!
— El programa terminó —
```

¡Ya programaste! La palabra `Mostrar` es una **instrucción**: le dice al ordenador que escriba algo. Lo que va entre comillas es un **texto** y se muestra tal cual.

Dos cosas más que conviene saber desde el principio:

- Si Alglen no entiende una línea, no ejecuta nada: la subraya en rojo, pone un punto rojo junto al número de línea y escribe el motivo en la consola. Lo verás con detalle en el capítulo 14.
- Si quieres ir más despacio, pulsa **F10** en lugar de F5: ejecutarás **una instrucción cada vez**. Es el tema del capítulo 11.

## 1.4 Las reglas del juego

Estas pocas reglas valen para todo el lenguaje:

- **Una instrucción por línea.** El punto final es opcional: `Mostrar "Hola".` y `Mostrar "Hola"` son lo mismo.
- **Mayúsculas y tildes no importan.** `Según`, `segun` y `SEGUN` significan lo mismo.
- **Los bloques terminan con dos puntos** (`:`) y su contenido va con **sangría**: 4 espacios o una tecla Tab. Lo verás en cuanto lleguemos a las decisiones.
- **Comentarios** con `//`: lo que va detrás, hasta el final de la línea, se ignora. Sirven para explicarte las cosas a ti mismo.
- **Título opcional.** La primera línea puede ser `Algoritmo: título libre`. Ese título aparece sobre el diagrama.
- Los **textos** van entre comillas dobles: `"así"` (también valen las comillas curvas “así”). Los **números** decimales usan punto: `2.5`.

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
+---------------------------------------------------------------------------+
| Archivo  Editar  Ejecutar  Diagrama  Exportar  Ver  Ayuda                 |
| Nuevo Abrir Guardar | > Ejecutar  Paso a paso  Detener  Reiniciar |       |
|   Acercar Alejar Ajustar | PNG SVG C++ Python | Manual                    |
+--------------------------------+------------------------------------------+
| hola.alg x  Sin título • x  +  |                                          |
+--------------------------------+------------------------------------------+
|  1  Algoritmo: ...             |                                          |
|  2  Pedir al usuario ...       |   DIAGRAMA DE FLUJO                      |
|  3  Mostrar ...                |   (se dibuja solo)                       |
|     EDITOR                     |                                          |
+--------------------------------+------------------------------------------+
|  CONSOLA                       |  VARIABLES                               |
|  (entrada y salida)            |  Nombre | Tipo | Valor                   |
+--------------------------------+------------------------------------------+
| Estado | Línea 3, Col 1 | Zoom 100% | UTF-8                               |
+---------------------------------------------------------------------------+
```

(La barra de botones real es una sola fila; aquí se ha partido para que quepa.)

- **Pestañas (encima del editor).** Una por algoritmo abierto; ver el apartado 2.9.
- **Editor (arriba a la izquierda).** Es donde escribes. Tiene numeración de líneas, colores para distinguir las frases (resaltado) y un **autocompletado** que te propone frases (lo verás en 2.5). Si una línea no se entiende, la verás **subrayada con una línea ondulada roja** y con un punto rojo junto a su número.
- **Diagrama (arriba a la derecha).** Se genera a partir de tu texto: se redibuja una fracción de segundo (0,4 s) después de que dejas de teclear. En el paso a paso, la figura de la instrucción que toca se **ilumina**.
- **Consola (abajo a la izquierda).** Aquí aparece lo que muestra tu algoritmo. Cuando el algoritmo te pide un dato, la consola escribe la pregunta y te da una casilla para la respuesta; al pulsar Intro, tu respuesta queda escrita con un `>` delante. Los errores salen en rojo.
- **Variables (abajo a la derecha).** Una tabla con tres columnas: **Nombre**, **Tipo** (número, texto, lógico o lista) y **Valor**. Es especialísima en el paso a paso, porque marca en amarillo lo que acaba de cambiar.
- **Barra de estado (abajo del todo).** Tiene cuatro zonas: un mensaje (`Listo`, `Ejecutando...`, `Terminó correctamente`...), la posición del cursor (`Línea 3, Col 1`), el zoom del diagrama (`Zoom 100%`) y la codificación de los archivos (`UTF-8`).
- **Los separadores se arrastran.** Hay tres líneas de separación (entre editor y diagrama, entre editor y consola, entre diagrama y variables). Arrástralas con el ratón para dar más sitio a lo que más uses. Alglen recuerda la disposición al cerrarlo (apartado 2.10).

El título de la ventana muestra el nombre del archivo de la pestaña activa y, si has cambiado algo sin guardar, un asterisco: `ejemplo.alg * — Alglen`. Un algoritmo nuevo se llama `Sin título`.

## 2.2 Los menús

| Menú | Opciones |
|---|---|
| **Archivo** | Nueva pestaña (Ctrl+N), Abrir... en una pestaña nueva (Ctrl+O), Guardar (Ctrl+S), Guardar como... (Ctrl+Mayús+S), Cerrar pestaña (Ctrl+W), Cerrar todas las pestañas, Reabrir pestaña cerrada (Ctrl+Mayús+T) y Salir (Alt+F4). Los algoritmos se guardan con extensión `.alg`. |
| **Editar** | Deshacer (Ctrl+Z), Rehacer (Ctrl+Y), Cortar (Ctrl+X), Copiar (Ctrl+C), Pegar (Ctrl+V), Seleccionar todo (Ctrl+A), Buscar... (Ctrl+F), Buscar siguiente (F3), Buscar anterior (Mayús+F3), Reemplazar... (Ctrl+H) y Autocompletar (Ctrl+Espacio). |
| **Ejecutar** | Ejecutar (F5), Paso a paso (F10), Detener (Mayús+F5) y Reiniciar (Ctrl+F5). |
| **Diagrama** | Acercar (Ctrl++), Alejar (Ctrl+-), Ajustar a la ventana (Ctrl+0), Exportar como PNG... y Exportar como SVG... |
| **Exportar** | Exportar a C++... y Exportar a Python... (muestran el código en una ventana; ver capítulo 12). |
| **Ver** | Tema oscuro (activa o desactiva el tema oscuro), Recordar pestañas al salir (casilla; ver 2.10), Pestaña siguiente (Ctrl+Tab) y Pestaña anterior (Ctrl+Mayús+Tab). |
| **Ayuda** | Manual (F1), Frases disponibles y Acerca de Alglen. |

## 2.3 Atajos de teclado

| Tecla | Acción |
|---|---|
| **F5** | Ejecutar el algoritmo completo. Si estás en pleno paso a paso, continúa hasta el final. |
| **F10** | Paso a paso: ejecuta **una instrucción** cada vez. Si pulsas F10 mientras corre un F5, lo pausa. |
| **Mayús+F5** | Detener la ejecución (también cuando está esperando un dato). |
| **Ctrl+F5** | Reiniciar: vuelve al principio y se queda parado en la primera instrucción, listo para F10. |
| **F1** | Abrir el manual (este documento) en el navegador. |
| **Ctrl+N** / **Ctrl+O** / **Ctrl+S** | Nueva pestaña / Abrir en una pestaña nueva / Guardar. |
| **Ctrl+W** | Cerrar la pestaña activa. |
| **Ctrl+Tab** / **Ctrl+Mayús+Tab** | Pestaña siguiente / anterior (con vuelta). |
| **Ctrl+1** a **Ctrl+9** | Ir a la pestaña 1 a 9. |
| **Ctrl+Mayús+S** | Guardar como... |
| **Ctrl+Mayús+T** | Reabrir la última pestaña cerrada (hasta 10). |
| **Ctrl+Espacio** | Autocompletar una frase. |
| **Ctrl+F** | Buscar texto en el editor (abre el cuadro Buscar y reemplazar). |
| **F3** / **Mayús+F3** | Ir a la coincidencia siguiente / anterior. |
| **Ctrl+H** | Buscar y reemplazar (abre el mismo cuadro, con el cursor en "Reemplazar por"). |
| **Ctrl++**, **Ctrl+-**, **Ctrl+0** | Acercar, alejar y ajustar el diagrama a la ventana. |
| **F2** | Editar la frase de la figura seleccionada en el diagrama (abre el cuadro **Editar frase**). |
| **Intro** | Con una figura seleccionada en el diagrama, lo mismo que F2. |
| **Supr** | Eliminar la sentencia seleccionada en el diagrama (con todo su bloque, si lo tiene). |
| **Esc** | Quitar la selección de la figura del diagrama. |
| **Doble clic** en una figura | Editar su frase. (Doble clic en un espacio vacío del diagrama sigue siendo **Ajustar**.) |
| **Clic derecho** en una figura o flecha | Menú contextual: editar, insertar, mover, eliminar y copiar la frase (apartado 10.8). |
| **Tab** / **Mayús+Tab** | Sangrar / quitar sangría (también con varias líneas seleccionadas). |
| **Alt+F4** | Salir. |

Los botones de la barra de herramientas hacen lo mismo que los menús, y al dejar el ratón encima de uno aparece una ayuda con su atajo. De izquierda a derecha son:

| Grupo | Botones |
|---|---|
| Archivo | **Nuevo**, **Abrir**, **Guardar** |
| Ejecución | **▶ Ejecutar**, **Paso a paso**, **■ Detener**, **Reiniciar** |
| Diagrama | **Acercar**, **Alejar**, **Ajustar** |
| Exportar | **PNG**, **SVG**, **C++**, **Python** |
| Ayuda | **Manual** |

El botón **Detener** está apagado (gris) cuando no hay nada ejecutándose.

## 2.4 Escribir cómodamente en el editor

- **Sangría automática.** Al pulsar **Intro**, la nueva línea empieza con la misma sangría que la anterior; y si la línea anterior acababa en `:` o en `entonces`, añade 4 espacios más.
- **Tab** inserta 4 espacios. Con varias líneas seleccionadas, las sangra todas; **Mayús+Tab** quita la sangría.
- **Pegar** siempre pega como texto plano (sin formatos de Word ni de la web).
- **Ir a una línea.** Haz clic sobre un número de la columna de numeración (a la izquierda del editor) y el cursor salta al principio de esa línea. Es muy útil con los mensajes de error, que siempre te dicen la línea.
- **Colores.** Los verbos (`Mostrar`, `Poner`, `Si`...) salen en negrita azul, los conectores (`en`, `y`, `como`...) en otro color, los textos entre comillas en naranja, los números en verde y los comentarios en gris.
- **Errores.** Una línea con problemas lleva un subrayado ondulado rojo y un punto rojo junto a su número. Si colocas el cursor en ella, la barra de estado dice `Error en la línea N:` seguido del motivo (y la frase parecida que Alglen te sugiere, si la encuentra).
- **Deshacer y rehacer** (Ctrl+Z, Ctrl+Y) funcionan con normalidad: el coloreado no ensucia el historial.

### El autocompletado

Escribe el principio de una frase en una línea, por ejemplo `Mos`, y pulsa **Ctrl+Espacio** (o el menú **Editar > Autocompletar**). Se abre una lista con las frases del catálogo que empiezan así: cada fila muestra la frase con los colores del editor y su categoría, y al pie aparece la explicación de la seleccionada. Muévete con las flechas, inserta con Intro, Tab o doble clic y cierra con Esc. Si lo que escribiste no está al principio de ninguna frase, la lista muestra las que lo contienen; y si no coincide ninguna, las muestra todas. En este último caso, si la línea ya se entiende, lo que elijas se escribe **debajo** y tu línea se conserva.

- Con **↑ y ↓** (o **RePág y AvPág**) te mueves por la lista, y la lista se va filtrando mientras sigues escribiendo.
- **Intro**, **Tab** o un **doble clic** insertan la frase elegida, **sustituyendo lo que habías escrito en esa línea** (salvo en el caso de arriba, en que se escribe debajo).
- **Esc** cierra la lista sin insertar nada.

La frase insertada es un ejemplo completo (por ejemplo `Poner suma en 0`): cambia los nombres y los valores por los tuyos.

La lista aparece **solo cuando la pides** con Ctrl+Espacio; no salta sola mientras escribes.

### Ver todas las frases

El menú **Ayuda > Frases disponibles** abre una ventana con todo el catálogo: tres columnas (**Categoría**, **Ejemplo** y **Qué hace**), un buscador arriba (`Buscar una frase...`) y un contador (`153 frases`, o las que coincidan con tu búsqueda). Selecciona una y pulsa **Insertar en el editor** para escribirla en tu algoritmo.

### Buscar y reemplazar

Pulsa **Ctrl+F** (o **Editar > Buscar...**) para buscar texto en tu algoritmo, o **Ctrl+H** (**Editar > Reemplazar...**) para buscar y cambiar. Se abre un cuadro flotante, **Buscar y reemplazar**, que no bloquea la ventana: puedes dejarlo abierto mientras sigues escribiendo.

| Elemento | Para qué sirve |
|---|---|
| **Buscar** | El texto que quieres encontrar. Si tenías algo seleccionado en el editor (en una sola línea), se copia aquí automáticamente. Mientras escribes, Alglen ya salta a la primera coincidencia. |
| **Reemplazar por** | El texto nuevo. Puede quedar vacío para borrar lo encontrado. |
| **Coincidir mayúsculas** | Si la marcas, `hola` y `Hola` son distintos. Si no, da igual cómo estén escritas las mayúsculas: `ñ` es lo mismo que `Ñ`, y `á` lo mismo que `Á`. Las tildes sí cuentan: `arbol` no encuentra `árbol`. |
| **Palabra completa** | Solo cuenta si lo encontrado es una palabra entera: al buscar `casa` no coincide con `casas` ni con `casaca`. |
| **Anterior** / **Siguiente** | Selecciona la coincidencia anterior o siguiente, y la lleva a la vista. Al llegar al final del texto, da la vuelta y sigue por el principio (y te lo avisa). |
| **Reemplazar** | Cambia la coincidencia que está seleccionada y salta a la siguiente. Si no había ninguna seleccionada, solo te lleva a la primera. |
| **Reemplazar todo** | Cambia todas las coincidencias de una vez. |

Debajo de los botones, una etiqueta te dice cuántas coincidencias hay: `3 coincidencias`, `2 de 3 coincidencias` (cuando la seleccionada es la segunda) o `Sin resultados`.

- **F3** y **Mayús+F3** van a la siguiente y a la anterior coincidencia **sin abrir el cuadro**, aunque lo hayas cerrado (usan lo último que buscaste). Si todavía no has buscado nada, abren el cuadro.
- **Intro** en el campo "Buscar" equivale a **Siguiente** (con **Mayús+Intro**, a **Anterior**). **Esc** cierra el cuadro.
- **Reemplazar todo se deshace de una vez:** un solo **Ctrl+Z** devuelve el texto a como estaba antes de reemplazar. Lo mismo con **Reemplazar** de una en una: cada Ctrl+Z deshace un reemplazo.
- Buscar y reemplazar trabaja sobre el editor; el resto de la ventana no cambia. Si reemplazas mientras se está ejecutando el algoritmo, la ejecución se detiene (como cuando cambias el texto).

## 2.5 El diagrama

- **Zoom:** con **Ctrl+rueda del ratón** sobre el diagrama, con los botones **Acercar** y **Alejar** o con **Ctrl++** y **Ctrl+-**. El zoom va del 10 % al 400 % y se ve en la barra de estado.
- **Mover:** **arrastra** el diagrama con el ratón. También sirven la rueda (arriba y abajo) y **Mayús+rueda** (izquierda y derecha).
- **Ajustar:** **doble clic** en el diagrama, el botón **Ajustar** o **Ctrl+0** encajan el dibujo entero en el panel.
- **Exportar:** **PNG** (imagen) o **SVG** (dibujo vectorial) desde el menú **Diagrama** o desde los botones de la barra. Lo vemos en el capítulo 10.

- **Seleccionar y editar:** desde la versión 0.4 el diagrama también sirve para **cambiar el algoritmo**. Un clic en una figura la selecciona (contorno azul grueso, y su línea queda marcada en el editor); con **F2** o doble clic editas su frase, con **Supr** la eliminas, y con el **clic derecho** abres un menú para insertar, mover o copiar. Todo se explica en el apartado 10.8.

El texto sigue siendo la única fuente de verdad: lo que haces en el diagrama se convierte en un cambio en el texto del editor, y el diagrama se vuelve a dibujar a partir de él. Por eso cada acción se puede deshacer con **Ctrl+Z**.

## 2.6 Ejecutar, detener y reiniciar

- **F5** ejecuta de una vez. El algoritmo corre en segundo plano, así que la ventana no se congela; en la tabla de variables ves los valores, y la **línea que se está ejecutando** se marca en el editor (fondo amarillo y flecha naranja) y en el diagrama (figura iluminada). Con F5 esa marca se actualiza unas diez veces por segundo, así que en un bucle rápido verás "saltar" la marca entre las líneas del bucle, sin ralentizar el programa. Al terminar o detener, la marca desaparece. Si pide un dato, la consola muestra la pregunta y la casilla de entrada.
- **F10** ejecuta una sola instrucción por pulsación. La primera vez deja el programa **parado en la primera instrucción sin ejecutarla**. A partir de ahí cada F10 ejecuta una. La línea que se va a ejecutar a continuación se marca en el editor con un **fondo amarillo y una flecha naranja**, y su figura se ilumina en el diagrama.
- **Mayús+F5** detiene todo en cualquier momento. Escribe en la consola `Ejecución detenida.`
- **Ctrl+F5** empieza de nuevo, en modo paso a paso.
- Si **cambias el texto** mientras hay una ejecución en marcha, se detiene.

Antes de ejecutar, Alglen **analiza** el algoritmo. Si hay errores, no ejecuta nada: los lista en la consola (en rojo) y termina con `No se puede ejecutar: corrige los errores marcados en el editor.` Los **avisos** (por ejemplo, un bloque vacío) salen en la consola pero no impiden ejecutar.

Cuando termina bien, la consola escribe `— El programa terminó —`. Si hay un error mientras se ejecuta, escribe `Error en la línea N:` y el motivo en rojo, y marca esa línea en el editor. Todos los mensajes están en el capítulo 14.

## 2.7 Abrir un ejemplo

1. Pulsa **Ctrl+O**.
2. Entra en la carpeta `ejemplos` y elige, por ejemplo, `05_promedio_notas.alg`.
3. Pulsa **F5**. La consola te preguntará `¿Cuántas notas?`. Escribe `3` y pulsa Intro; luego las tres notas.
4. Fíjate cómo el diagrama de la derecha se corresponde con el texto de la izquierda.

Si prefieres que el programa avance despacio, abre el mismo ejemplo y pulsa **F10** varias veces (capítulo 11).

## 2.8 Tema claro y oscuro

El menú **Ver > Tema oscuro** cambia **toda la ventana** a una paleta oscura que cansa menos la vista de noche, y el cambio es inmediato, sin reiniciar y sin parpadeos. Cubre:

- la **barra de título** de Windows, la **barra de menús** y todos los **menús desplegables y contextuales** (con sus atajos de teclado: **Alt+letra**, las flechas y la letra subrayada de cada opción siguen funcionando igual);
- la **barra de botones** (con resalte al pasar el ratón, al pulsar y para los botones desactivados), la **barra de estado** y los **separadores** entre paneles;
- el **editor**, la **consola**, la **tabla de variables** (con su cabecera oscura y rayas suaves), las **barras de desplazamiento**, la lista de autocompletado y los **globos de ayuda** de las pestañas;
- el **diagrama** (la figura que se está ejecutando se resalta en ámbar);
- los **cuadros de diálogo** de Alglen: *Buscar y reemplazar* (también si está abierto mientras cambias de tema), *Editar frase*, *Acerca de*, *Frases disponibles*, la ventana del código exportado y las preguntas de "¿Guardar los cambios?" y de aviso.

Si cambias entre claro y oscuro con alguno de esos cuadros abiertos, se actualiza al instante. Alglen recuerda tu elección entre sesiones (apartado 2.10). **La primera vez** que lo abres, si nunca elegiste un tema, usa el de Windows (Configuración > Personalización > Colores); Alglen solo *lee* esa opción y nunca la cambia. Desde ese momento tu elección en el menú Ver manda.

Al exportar el diagrama como PNG o SVG se usa siempre la paleta clara con fondo blanco, para que se vea bien en un documento.

**Lo que Windows no deja pintar.** Los cuadros **Abrir** y **Guardar como** son de Windows y conservan su aspecto del sistema; el menú contextual propio del editor de texto (clic derecho sobre el texto) sigue el modo oscuro de la aplicación en Windows 10 y 11 recientes, pero en versiones antiguas puede verse claro.

## 2.9 Trabajar con varias pestañas

Desde la versión 0.3 puedes tener **varios algoritmos abiertos a la vez**, cada uno en su pestaña. Las pestañas están en una fila justo encima del editor.

```text
+------------------------------------------------+
| hola.alg  x | promedio.alg •  x | Sin título  x | +
+------------------------------------------------+
|  1  Algoritmo: promedio                        |
```

- **Cada pestaña es un documento independiente**: tiene su propio texto, su propia selección y posición de desplazamiento, y **su propio historial de deshacer**. Si escribes en una pestaña, cambias a otra y vuelves, **Ctrl+Z** deshace lo que escribiste en la primera, nunca lo de la otra.
- **El título** es el nombre del archivo, sin la carpeta (`promedio.alg`). Un algoritmo nuevo se llama `Sin título`, `Sin título 2`, `Sin título 3`... Si la pestaña tiene **cambios sin guardar**, el título lleva un punto (`promedio.alg •`). Al dejar el ratón sobre una pestaña aparece una ayuda con la **ruta completa** del archivo.
- **Crear una pestaña:** **Ctrl+N**, el botón **Nuevo**, el botón **+** de la fila de pestañas o doble clic en un hueco de la fila.
- **Abrir un archivo:** **Ctrl+O** (o arrastrarlo a la ventana) lo abre **en una pestaña nueva**; desde la versión 0.8 el cuadro Abrir permite **elegir varios archivos a la vez** (Ctrl+clic o Mayús+clic) y cada uno va a su pestaña, quedando activo el último. Dos excepciones, pensadas para que no se amontonen pestañas inútiles: si ese archivo **ya está abierto**, Alglen solo cambia a su pestaña; y si la pestaña actual es un `Sin título` **vacío y sin modificar** (por ejemplo, la que aparece al arrancar), se usa esa en lugar de abrir otra.
- **Cerrar una pestaña:** **Ctrl+W**, el menú **Archivo > Cerrar pestaña**, la **x** de la propia pestaña o un clic con el **botón central** del ratón sobre ella. **Archivo > Cerrar todas las pestañas** las cierra todas. Si cierras la última, Alglen deja un `Sin título` vacío: la ventana nunca se queda sin documento.
- **Si hay cambios sin guardar**, Alglen pregunta **Guardar / No guardar / Cancelar** por **cada** pestaña modificada, tanto al cerrar una pestaña como al cerrarlas todas o al cerrar la ventana. Cancelar detiene todo el cierre y no se pierde nada. Si eliges Guardar en un `Sin título`, se abre "Guardar como"; si cancelas ese cuadro, la pestaña **no** se cierra.
- **Moverse entre pestañas:** haz clic en ella, o usa **Ctrl+Tab** (siguiente) y **Ctrl+Mayús+Tab** (anterior); al llegar a la última se vuelve a la primera. **Ctrl+1** a **Ctrl+9** van directamente a la pestaña 1 a 9.
- **Si hay muchas pestañas** y no caben, la fila se desplaza: aparecen dos flechas junto al **+**, y también se mueve con la rueda del ratón. La pestaña activa siempre se mantiene a la vista.
- **Reordenar:** arrastra una pestaña con el ratón a otra posición.
- **Reabrir una cerrada:** **Ctrl+Mayús+T** (apartado 2.10).
- **Menú de la pestaña:** clic con el botón derecho sobre una pestaña para **Cerrar**, **Cerrar las demás**, **Cerrar todas** o **Copiar ruta**.

**Qué pasa al cambiar de pestaña.** Todo lo que hace Alglen (analizar, dibujar el diagrama, ejecutar, buscar, exportar...) actúa sobre la **pestaña activa**. Al cambiar de una a otra:

1. Si había una **ejecución en marcha** (F5, F10 o esperando un dato), se **detiene**, y la barra de estado lo avisa: `Ejecución detenida: cambiaste de pestaña`. El texto de ninguna pestaña se toca.
2. Se **limpian la consola y la tabla de variables**, que pertenecían a la ejecución anterior.
3. Se **analiza de nuevo** el texto de la nueva pestaña y se **redibuja el diagrama**; el título de la ventana, los errores subrayados y la posición del cursor pasan a ser los de ella.
4. El foco vuelve al editor, listo para escribir.

El cuadro **Buscar y reemplazar** (Ctrl+F / Ctrl+H) trabaja siempre sobre la pestaña activa: si lo dejas abierto y cambias de pestaña, sigue funcionando sobre la nueva y recalcula su contador de coincidencias.

**Arrastrar varios archivos.** Si arrastras varios archivos `.alg` a la ventana (sobre el editor, el diagrama, la consola o cualquier otra zona), **cada uno se abre en su pestaña**; la última queda activa. Lo mismo ocurre si escribes varios archivos al lanzar Alglen desde una línea de comandos: `alglen.exe uno.alg dos.alg`.

## 2.10 Recordar las pestañas

Desde la versión 0.5 Alglen **se acuerda de lo que tenías abierto**. Cierras el programa un viernes con tres algoritmos en pestañas y el lunes, al abrirlo, están otra vez ahí, cada uno en su sitio, con el cursor donde lo dejaste.

**Qué se recuerda**

- Las **pestañas que tienen archivo**, en su orden, y cuál era la **activa**. Si no tenían cambios, al volver a abrirlas se lee el archivo **tal como está ahora en el disco** (si lo cambiaste desde otro programa, verás la versión nueva) y quedan **sin modificar**.
- **Los cambios sin guardar de las pestañas con archivo** (desde la versión 0.8). Si estabas editando `promedio.alg` y Alglen se cierra de golpe (un corte de luz, un cierre forzado, el cierre de sesión de Windows), al volver la pestaña reaparece **con el texto que tenías escrito**, marcada como modificada (`•`) y con su archivo de siempre, de modo que **Ctrl+S** lo guarda donde estaba. Alglen escribe ese texto en un *borrador* aparte y **nunca toca tu archivo real** hasta que tú lo guardas.
- En cada pestaña, la **posición del cursor** (línea y columna) y cuánto estaba **desplazado** el texto.
- La **disposición de los paneles** (dónde pusiste los tres separadores), el **tamaño y la posición de la ventana** (y si estaba maximizada) y si usabas el **tema oscuro**.
- Los `Sin título` **con texto sin guardar**: su texto se guarda aparte, en un *borrador*, y al volver aparecen como pestañas `Sin título` **marcadas como modificadas** (con el punto `•`). Así **nunca pierdes lo que habías escrito** aunque no le hubieras puesto nombre. Por eso, al cerrar la ventana, Alglen **no te pregunta** por esas pestañas: su texto está a salvo. (Las pestañas **con archivo** y cambios siguen preguntando Guardar / No guardar / Cancelar al cerrar la ventana a propósito; el borrador de arriba es la red de seguridad para los cierres bruscos.) (Si desactivas la memoria de pestañas, como se explica más abajo, vuelve a preguntar por todo, como antes.) Un `Sin título` vacío, o con el texto de bienvenida sin tocar, no se recuerda.

**Cuándo se guarda.** Al **cerrar la ventana** (después de las preguntas Guardar / No guardar / Cancelar de las pestañas con archivo y cambios: lo que decidas ahí es lo que se recuerda, de modo que si eliges **No guardar**, la pestaña volverá con lo que hay en el disco). Además Alglen apunta el estado **poco después de abrir, cerrar, cambiar o reordenar pestañas**, **a los 1,5 segundos de cada cambio de texto** y **cada 30 segundos** (solo si algo cambió), para que un apagón o un cierre brusco del programa no te cueste ni las pestañas ni lo que habías escrito. Los borradores de una pestaña **desaparecen en cuanto la guardas, la cierras tú a propósito (Cerrar pestaña, Cerrar todas, «No guardar») o deja de tener cambios**: no se acumulan. Guardar la sesión es silencioso y casi instantáneo.

**Cuándo se restaura.** Al arrancar Alglen cuando **no hay otra ventana de Alglen abierta**. Si lo lanzas con un archivo (por ejemplo con doble clic en un `.alg`) y no había ninguna ventana, se restauran **igualmente** las pestañas de la vez anterior y el archivo se **añade al final** y queda como pestaña activa; si ese archivo ya estaba entre las recordadas, simplemente se activa. La pestaña de bienvenida del arranque solo aparece cuando no había nada que restaurar.

**Si el archivo cambió o desapareció mientras tanto.** Con cambios sin guardar nunca se pierde nada: Alglen restaura **siempre tu texto** y te lo cuenta con un aviso discreto en la barra de estado. Si otro programa **modificó el archivo** en el disco, verás `«promedio.alg» cambió en disco desde que lo editaste: se recuperó tu texto sin guardar`; al guardar con **Ctrl+S** esa versión se reemplazará por la tuya (si quieres comparar, usa antes **Guardar como** con otro nombre). Si el archivo **ya no existe** (lo borraron o lo movieron), la pestaña reaparece con su nombre y tu texto pero **sin ruta**, y **Guardar** abre el cuadro **Guardar como** con el nombre original sugerido.

**Si falta algún archivo.** Los archivos **sin cambios** que ya no existen (los borraste, los moviste, o están en una unidad de red a la que no llegas) **se omiten sin ningún cuadro de error**, y la barra de estado dice, por ejemplo, `No se encontraron 2 archivos de la sesión anterior`. Alglen no se queda esperando a una unidad de red caída: comprueba cada una durante un par de segundos como máximo. Si el archivo reaparece, vuelve a abrirlo con **Ctrl+O**.

**Varias ventanas.** Solo la **primera ventana que abres** restaura y guarda la sesión. Las ventanas que abras después (por ejemplo, lanzando Alglen otra vez sin archivos) empiezan limpias y **no tocan** la sesión, para que no se pisen entre sí. Si cierras la primera mientras sigues con otra, esa otra no pasa a ser la principal hasta que la reinicies.

**Dónde se guarda.** En archivos de texto normales dentro de tu carpeta de datos de aplicaciones, nunca en el registro de Windows:

```text
%APPDATA%\Alglen\sesion.txt        pestañas, ventana, paneles y tema
%APPDATA%\Alglen\ajustes.txt       la casilla "Recordar pestañas al salir"
%APPDATA%\Alglen\borradores\       texto sin guardar: sinTitulo_N.alg (los "Sin título")
                                   y archivo_<código>.alg (pestañas con archivo)
```

(Para abrir esa carpeta pega `%APPDATA%\Alglen` en la barra de direcciones del Explorador.) Si el archivo de sesión está estropeado, vacío o lo escribió una versión futura de Alglen, **se ignora sin avisar** y el programa arranca como siempre; los borradores que contenga la carpeta se recuperan de todos modos (como pestañas `Sin título` modificadas). Los borradores que ya no pertenecen a ninguna pestaña se limpian solos al arrancar. Puedes borrar la carpeta entera sin riesgo: lo único que pierdes es la memoria de pestañas. Se recuerdan **como máximo 50 pestañas**.

**Desactivarlo.** Menú **Ver > Recordar pestañas al salir** (viene activado). Al desactivarlo se **borran** el archivo de sesión y los borradores y Alglen vuelve a arrancar siempre con una pestaña nueva; al cerrar vuelve a preguntar por todo lo que tenga cambios sin guardar. Al volver a activarlo se vuelve a apuntar el estado.

**Reabrir una pestaña cerrada.** ¿Cerraste una pestaña sin querer? **Archivo > Reabrir pestaña cerrada** (**Ctrl+Mayús+T**) vuelve a abrir la última pestaña con archivo que cerraste, con el cursor donde estaba; si lo repites, reabre la anterior, hasta **10** pestañas. Salta las que ya se han vuelto a abrir o cuyo archivo ya no existe. Esta lista solo vive mientras Alglen está abierto (no se guarda en la sesión), y no incluye los `Sin título`.

## 2.11 Limitaciones conocidas

Para que no busques lo que no existe, estas son las cosas que Alglen **no** hace en esta versión:

- **Los cambios sin guardar** solo se recuerdan mientras la memoria de pestañas esté activada (**Ver > Recordar pestañas al salir**, apartado 2.10); si la desactivas, un cierre brusco sí puede costarte lo que no hubieras guardado.
- **En el diagrama no se arrastran figuras** para reordenarlas, no se pueden seleccionar varias a la vez y no hay portapapeles de sentencias completas (solo se copia la frase). El resto de límites de la edición desde el diagrama está en el apartado 10.8.
- **Ctrl+rueda en el editor** está desactivado a propósito (cambiar el tamaño de la letra descuadraría la numeración).
- La pantalla se ajusta a la escala de Windows (DPI), pero solo se ha comprobado con la escala del 100 %.

## 2.12 Ahora tú

Abre `08_tabla_multiplicar.alg`, ejecútalo con F5 y escribe `9` cuando pregunte. Luego cambia en el editor `hasta 10` por `hasta 12` y vuelve a ejecutar. ¿Cuántas líneas muestra ahora?

**Solución:** doce líneas, de `9 x 1 = 9` a `9 x 12 = 108`.

Y para practicar con el editor: escribe `Mos` en una línea nueva, pulsa Ctrl+Espacio y elige `Mostrar "Hola mundo"` con Intro.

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
Error en la línea 2: La variable 'total' no tiene valor todavía
```

Ocurre casi siempre por un despiste o una errata en el nombre (`totl` en vez de `total`), o por olvidar un `Poner total en 0.` antes de usar la variable. Lo verás con más detalle en el capítulo 14.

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

<!--entrada: 15-->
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

<!--entrada: 7;5-->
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

Desde la versión 0.9 también puedes decir la operación **como un nombre**, que se lee casi como una frase:

| Operación | Forma | Equivale a |
|---|---|---|
| Suma | `suma de 3 y 4` (admite más: `suma de a, b y c`) | `3 + 4` |
| Resta | `resta de 10 y 4` | `10 - 4` |
| Multiplicación | `producto de 6 y 7` (admite más) | `6 * 7` |
| División | `cociente de 20 entre 4` (o `división de 20 entre 4`) | `20 / 4` |

Se pueden usar en cualquier sitio donde va un valor, con o sin artículo: `Mostrar la suma de 3 y 4.`, `Calcular total como producto de precio y cantidad.` Si el valor es una cuenta, se calcula antes: `suma de 2 * 3 y 4` da `10`. Tampoco te quita el nombre de variable `suma`: `Inicializar suma en 0` y `suma + 1` siguen funcionando.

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
- **Texto no es número**: `"5" + 1` **no suma**: como uno de los lados es un texto, Alglen los pega y da el texto `51`. Y `"5" * 2` da un error (`Se esperaba un número pero se encontró el texto "5"`). Convierte con `número("5")` antes de calcular.
- **Otras formas de escribirlo**: `resto(17, 5)` es lo mismo que `resto de 17 entre 5` (da `2`) y `potencia(2, 10)` lo mismo que `2 elevado a 10` (da `1024`).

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

<!--entrada: 20-->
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

<!--entrada: 7-->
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

<!--entrada: 22-->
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

<!--entrada: 6-->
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

- **Olvidar el `entonces:` o los dos puntos** al final de un bloque. Alglen perdona los dos puntos si la línea siguiente tiene sangría, pero si no hay ni dos puntos ni sangría da el error `Esta frase abre un bloque, pero falta «:» al final de la línea.`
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

<!--entrada: 1111;4321;1234-->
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

> Nota: en Alglen no existe «Salir del bucle» (si lo escribes, da un error). Para terminar un bucle, haz que su condición deje de cumplirse; el capítulo 13 y el capítulo 14 lo explican.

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

Si no necesitas la posición, hay una forma más corta, `Para cada`, que toma uno a uno los elementos:

```alg
Crear la lista precios con 10, 25, 5.
Poner total en 0.
Para cada precio en precios:
    Sumar precio a total.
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
Definir función potencia_de que recibe base, exponente:
    Poner res en 1.
    Repetir exponente veces:
        Multiplicar res por base.
    Devolver res.

Llamar a potencia_de con 2, 10 y guardar el resultado en r.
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

En Alglen **no tienes que dibujarlo**: el panel de la derecha lo genera solo a partir del texto, y siempre corresponde con tu código. Se actualiza unas décimas de segundo después de que dejas de teclear.  Desde la versión 0.4 además puedes **editar el algoritmo desde el propio diagrama** (apartado 10.8): seleccionar figuras, cambiar su frase, insertar, mover y eliminar sentencias con el ratón.

## 10.1 Los símbolos

| Figura | Nombre | Color | Qué significa | Texto de ejemplo |
|---|---|---|---|---|
| Óvalo | **Inicio / Fin** | Verde | Dónde empieza y dónde termina el algoritmo | `Inicio`, `Fin` |
| Rectángulo | **Proceso** | Azul | Una acción o un cálculo | `suma ← suma + i` |
| Paralelogramo | **Entrada / Salida** | Naranja claro | Se lee o se muestra un dato | `Leer edad`, `Mostrar suma` |
| Rombo | **Decisión** | Amarillo | Una pregunta con dos salidas: **Sí** y **No** | `¿edad ≥ 18?` |
| Rectángulo con barras laterales | **Subproceso** | Lila | Una llamada a una función | `d ← doble(4)` |
| Círculo pequeño | **Conector** | Gris | Un punto donde se juntan caminos | (sin texto) |
| Flecha | **Flujo** | | Indica la dirección: de una figura a la siguiente | |

### Cómo escribe Alglen el texto de las figuras

El diagrama no copia tus frases: las traduce a una notación corta, la misma de siempre en los diagramas de flujo.

| Tú escribes | La figura dice |
|---|---|
| `Poner suma en 0.` / `Calcular suma como suma + nota.` | `suma ← 0` / `suma ← suma + nota` (la flecha `←` significa "guarda en") |
| `Sumar nota a suma.`, `Incrementar i.` | `suma ← suma + nota`, `i ← i + 1` |
| `Leer edad.` / `Pedir al usuario "Edad:" y guardarla en edad.` | `Leer edad` |
| `Mostrar "Hola", nombre.` | `Mostrar "Hola", nombre` |
| `Si edad es mayor o igual que 18` | `¿edad ≥ 18?` |
| `Mientras n es mayor que 0:` | `¿n > 0?` |
| `Si n es igual a 0` / `es distinto de` | `¿n = 0?` / `¿n ≠ 0?` |
| `a por b`, `a entre b` | `a × b`, `a ÷ b` |
| `resto de 17 entre 5` | `17 mod 5` |
| `2 elevado a 3` | `2 ^ 3` |
| `Crear la lista notas con 5, 7.` | `notas ← [5, 7]` |
| `Agregar 3 a notas.` | `Agregar 3 a notas` |
| `Quitar el elemento 2 de notas.` | `Quitar elemento 2 de notas` |
| `Poner en el elemento 1 de notas el valor 9.` | `notas[1] ← 9` |
| `elemento 1 de notas` | `notas[1]` |
| `Llamar a doble con 4 y guardar el resultado en d.` | `d ← doble(4)` |
| `Llamar a saludar con "Ana".` | `Llamar saludar("Ana")` |
| `Devolver n * 2.` | `Devolver n × 2` |
| `Terminar.` | `Detener` (en un óvalo verde) |

Los símbolos de comparación son `=`, `≠`, `<`, `>`, `≤` y `≥`. Las condiciones con `y`, `o` y `no` se escriben tal cual: `¿r ≠ 0 y no (p mod 2 = 0)?`. Fíjate también en que los nombres de funciones predefinidas salen sin tilde (`raiz(9)`).

## 10.2 Cómo leer un diagrama

1. Empieza en el óvalo de **Inicio** y sigue las flechas **de arriba abajo**.
2. En un rectángulo o paralelogramo, haz lo que dice y pasa a la siguiente flecha.
3. En un **rombo**, responde la pregunta: sigue la flecha **Sí** si es verdadera y la **No** si es falsa.
4. Si una flecha **vuelve hacia arriba**, es un bucle: estás repitiendo pasos.
5. Termina al llegar al óvalo de **Fin**.

Si la primera línea de tu algoritmo es `Algoritmo: título`, ese título aparece escrito encima del diagrama.

## 10.3 Ejemplo 1: una decisión

Este es el código:

```alg
Pedir al usuario "Edad:" y guardarla en edad.
Si edad es mayor o igual que 18, mostrar "Mayor de edad".
Si no, mostrar "Menor de edad".
```

Estas son las figuras que genera Alglen, en este orden: `Inicio`, `Leer edad`, `¿edad ≥ 18?`, `Mostrar "Mayor de edad"` (salida **Sí**), `Mostrar "Menor de edad"` (salida **No**), un conector y `Fin`. En el IDE tiene colores y figuras de verdad; aquí lo dibujamos con texto:

<!--nocomprobar-->
```text
              (  Inicio  )
                   |
             / Leer edad /
                   |
            < ¿edad ≥ 18? >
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
2. **Paralelogramo `Leer edad`:** la consola pregunta "Edad:" y guarda lo que escribas.
3. **Rombo `¿edad ≥ 18?`:** el programa responde la pregunta. Con 20 sale por **Sí**; con 15, por **No**.
4. **Un paralelogramo de salida** en cada rama: solo se recorre una de las dos.
5. Las ramas se juntan en el **conector** y se llega a **Fin**.

## 10.4 Ejemplo 2: un bucle

```alg
Poner suma en 0.
Para i desde 1 hasta 3:
    Sumar i a suma.
Mostrar suma.
```

Al ejecutarlo muestra `6`. Y este es su diagrama, con las figuras tal como las genera Alglen:

<!--nocomprobar-->
```text
          (  Inicio  )
               |
         [ suma ← 0 ]
               |
          [ i ← 1 ]
               |
               v
  +------> < ¿i ≤ 3? > ----- No ------+
  |            | Sí                    |
  |            v                       v
  |   [ suma ← suma + i ]      / Mostrar suma /
  |            |                       |
  |     [ i ← i + 1 ]              (  Fin  )
  |            |
  +------------+
```

El rombo es el "guardia" del bucle: mientras la respuesta sea **Sí**, entra al cuerpo; cuando es **No**, sale hacia abajo. La flecha que vuelve arriba es lo que hace que se repita. Si sigues el dibujo con el dedo, pasas por las figuras en este orden:

| Figura | `i` | `suma` |
|---|---|---|
| `suma ← 0` | | 0 |
| `i ← 1` | 1 | 0 |
| `¿i ≤ 3?` → Sí | 1 | 0 |
| `suma ← suma + i` | 1 | 1 |
| `i ← i + 1` | 2 | 1 |
| `¿i ≤ 3?` → Sí | 2 | 1 |
| `suma ← suma + i` | 2 | 3 |
| `i ← i + 1` | 3 | 3 |
| `¿i ≤ 3?` → Sí | 3 | 3 |
| `suma ← suma + i` | 3 | 6 |
| `i ← i + 1` | 4 | 6 |
| `¿i ≤ 3?` → No | 4 | 6 |
| `Mostrar suma` (muestra 6) | 4 | 6 |

Ojo: este recorrido es más detallado que el del paso a paso. En el diagrama, la preparación del contador (`i ← 1`), la pregunta (`¿i ≤ 3?`) y el avance (`i ← i + 1`) son figuras separadas, mientras que el intérprete las junta en un único paso del `Para` (capítulo 11).

## 10.5 Cómo se dibuja cada estructura

- **Decisión `Si`:** un rombo `¿condición?` con dos ramas, **Sí** y **No**, que se unen después en un conector. Si no hay `Si no`, la rama **No** va directa al conector.
- **`Si no, si`:** rombos encadenados, uno en la salida **No** del anterior.
- **`Según`:** una cadena de rombos, uno por cada caso, con el texto `¿valor = caso?` (por ejemplo `¿op = 1?`, `¿op = 2?`). Si ninguno se cumple, se sigue por el último **No**, que es el `En otro caso`.
- **`Para i desde A hasta B`:** primero un rectángulo `i ← A`; luego un rombo `¿i ≤ B?` (si el paso es negativo, `¿i ≥ B?`); en la salida **Sí**, el cuerpo y un rectángulo final `i ← i + 1` (o `i ← i - 3` si el paso es -3) con una flecha que **vuelve al rombo**; en la salida **No**, el resto del programa.
- **`Para cada X en L`:** se dibuja como un `Para` sobre una posición oculta: `_posicion_x ← 1`, el rombo `¿_posicion_x ≤ longitud(L)?`, la asignación `x ← L[_posicion_x]`, el cuerpo y `_posicion_x ← _posicion_x + 1`. (Esa variable `_posicion_x` solo existe en el dibujo.)
- **`Repetir N veces`:** igual que un `Para`, pero con un contador ficticio llamado `contador`: `contador ← 1`, `¿contador ≤ N?`, el cuerpo y `contador ← contador + 1`.
- **`Mientras`:** un rombo antes del cuerpo y, al final del cuerpo, una flecha que regresa a él.
- **`Repetir ... Hasta que`:** el cuerpo va primero y el rombo después. En el rombo, la salida **Sí** (la condición ya se cumple) sigue adelante y la salida **No** vuelve hacia arriba, al principio del cuerpo.
- **`Llamar a` y llamadas con resultado:** `Llamar a doble con 4 y guardar el resultado en d` es un **subproceso** `d ← doble(4)`; `Llamar a saludar con "Ana"` es el subproceso `Llamar saludar("Ana")`. En cambio, una función usada dentro de una cuenta (`Calcular e como doble(5)`) sale como un rectángulo normal, `e ← doble(5)`.
- **Funciones:** cada función tiene **su propio diagrama**, con su propio inicio (`Función doble(n)`) y su fin. Aparecen debajo del diagrama principal, cada uno con su título (`Programa principal`, `Función: doble`).
- **`Terminar`:** un óvalo verde con el texto `Detener`.

## 10.6 Limitaciones del diagrama

El diagrama es una ayuda visual, y tiene algunas simplificaciones que conviene conocer:

- **`Terminar` corta solo esa rama.** Se dibuja un óvalo `Detener` sin flecha de salida; lo que va después de él en esa rama no se dibuja. Las demás ramas siguen hasta el `Fin` normal.
- **`Devolver` no corta el flujo en el dibujo.** Dentro de una función, `Devolver 1` es un rectángulo y el dibujo **continúa** con lo siguiente, aunque en la ejecución real la función termina ahí. Es solo una simplificación del dibujo; el programa se comporta bien.
- **Los algoritmos con muchas estructuras anidadas salen anchos y altos** (un `Para` dentro de otro `Para` con un `Si` dentro, por ejemplo). Usa **Ajustar** (doble clic en el diagrama) o el zoom para verlos enteros, o exporta la imagen y ábrela en otro programa.
- **El dibujo no se modifica directamente:** puedes seleccionar figuras y editar el algoritmo desde el diagrama (apartado 10.8), pero lo que cambia es siempre el texto; no se arrastran ni se redimensionan figuras. Algunas líneas (los casos de un `Según` o `Definir función`) no tienen figura propia.
- **Si el algoritmo tiene errores de escritura**, el diagrama se dibuja con lo que Alglen ha podido entender.

## 10.7 Controles del panel de diagrama

- **Acercar y alejar** con **Ctrl+rueda del ratón**, los botones **Acercar** y **Alejar** o los atajos **Ctrl++** y **Ctrl+-**.
- **Desplazar** arrastrando con el ratón (también con la rueda y con Mayús+rueda). Arrastrar sigue desplazando aunque empieces sobre una figura; solo un clic sin arrastre la selecciona.
- **Seleccionar** una figura con un clic (contorno azul grueso); **editar** con F2 o doble clic; **eliminar** con Supr; **menú contextual** con el clic derecho. Se explica en el apartado 10.8.
- **Ajustar a la ventana:** doble clic en el diagrama, el botón **Ajustar** o **Ctrl+0**.
- **Figura resaltada** durante la ejecución: la figura de la instrucción que se ejecuta (con **F5**) o que toca ejecutar (con **F10** o en pausa) se rellena de amarillo con borde naranja. Con **F5** la marca se refresca unas diez veces por segundo y desaparece al terminar o detener.
- **Exportar** el diagrama como imagen **PNG** o como dibujo vectorial **SVG** (menú **Diagrama** o botones **PNG** y **SVG**), para ponerlo en un documento o presentación. El **PNG** incluye todos los diagramas (el principal y los de las funciones), a doble resolución y con fondo blanco. El **SVG** guarda un archivo por diagrama (ver más abajo).

### Exportar SVG con funciones

**Diagrama > Exportar como SVG...** guarda siempre el diagrama del programa principal en el archivo que elijas (por ejemplo `mi_algoritmo.svg`). Si el algoritmo tiene **funciones**, Alglen te lo pregunta: *¿Quieres guardar también el diagrama de cada función, en la misma carpeta?* y te enseña la lista de archivos que va a crear. Si respondes **Sí**, guarda **un archivo SVG por función**, con el nombre del principal más un guion bajo y el nombre de la función. Por ejemplo, con un programa que define `doble`:

```alg
Definir función doble que recibe n:
    Devolver n * 2.

Llamar a doble con 4 y guardar el resultado en r.
Mostrar r.
```

al exportar como `mi_algoritmo.svg` y responder Sí se crean `mi_algoritmo.svg` (el principal) y `mi_algoritmo_doble.svg` (la función, con el título `Función doble(n)`). Si ya existían, se sobrescriben. Si respondes **No**, solo se guarda el principal. Cada archivo es un SVG completo e independiente, y abre bien en un navegador o en un programa de dibujo vectorial.

## 10.8 Editar el algoritmo desde el diagrama

Desde la versión 0.4 el diagrama no es solo para mirar: también sirve para **cambiar el algoritmo**. Haces clic en una figura, y puedes editar su frase, insertar una sentencia nueva antes, después o dentro, moverla arriba o abajo, eliminarla o copiarla.

La idea clave es esta: **el texto sigue siendo la única fuente de verdad**. El diagrama se genera del texto, y cada acción que haces en el diagrama es, en realidad, un cambio en el texto del editor de la pestaña activa. Después, Alglen vuelve a analizar el texto y a dibujar el diagrama. Por eso:

- Cada acción es **una sola operación de deshacer**: **Ctrl+Z** la revierte entera y **Ctrl+Y** la rehace, igual que si la hubieras escrito a mano.
- El documento queda **marcado como modificado** (punto en la pestaña, asterisco en el título) hasta que lo guardes.
- Si había una ejecución en marcha, **se detiene** (es lo que ocurre siempre que cambia el texto).
- Funciona con cualquier zoom, con el diagrama desplazado, con el tema claro y el oscuro, y en cualquier pestaña.

### Seleccionar una figura

Haz **clic izquierdo** sobre una figura (sin arrastrar). Pasa esto:

- La figura se rodea de un **contorno azul grueso**. Como algunas sentencias generan varias figuras (un `Para` o un `Repetir N veces` dibujan la preparación, la pregunta y el avance), el contorno se pone en **todas las figuras de esa línea**.
- En el editor se **selecciona esa línea** y se lleva a la vista, aunque el algoritmo sea largo.
- El **foco se queda en el diagrama**, para que puedas pulsar enseguida **Supr** o **F2** sin volver a hacer clic.

Para **quitar la selección**: clic en un espacio vacío del diagrama, clic en una flecha, clic en `Inicio`, `Fin` o en un conector, o pulsa **Esc**. **Arrastrar** sigue desplazando el diagrama (un clic con arrastre no selecciona nada). El cursor se convierte en una **mano** al pasar sobre una figura que se puede seleccionar.

La selección se mantiene mientras la línea siga teniendo figura tras volver a analizar (por ejemplo, al editar su frase); si deja de tenerla, se limpia, y también al cambiar de pestaña.

También funciona al revés: la figura de la **línea donde está el cursor del editor** se marca con un contorno tenue, para que veas qué parte del diagrama corresponde a lo que estás escribiendo.

### Editar la frase de una figura

Selecciona la figura y pulsa **F2** (o **Intro**), haz **doble clic** sobre ella, o elige **Editar frase...** en su menú contextual. Se abre un cuadro con un campo de una línea que contiene **tu frase original**, tal como la escribiste, sin sangría, sin el punto final, sin los dos puntos de las cabeceras de bloque y sin el comentario `//` (esas partes se conservan al reescribir la línea; si tú tecleas los `:` no se duplican).

```text
+-----------------------------------------------------+
|  Editar frase (línea 4)                             |
|  +-----------------------------------------------+  |
|  | Calcular promedio como (a + b) / 2            |  |
|  +-----------------------------------------------+  |
|                          [ Aceptar ]  [ Cancelar ]  |
+-----------------------------------------------------+
```

Al pulsar **Aceptar**, Alglen **comprueba la frase con el analizador**:

- Si está bien, sustituye la línea del texto y vuelve a dibujar el diagrama.
- Si la línea nueva produce un **error**, el cuadro muestra el mensaje y la sugerencia `¿Quisiste decir...?` y **no aplica nada**. Aparece entonces un botón **Aplicar de todos modos** que fuerza el cambio (por si quieres dejar la línea a medias para terminarla en el editor).
- Si no cambiaste la frase, no se toca el texto ni el historial de deshacer.

En un bucle `Repetir: ... Hasta que`, la figura de decisión es la condición, así que **F2 sobre ese rombo edita la línea `Hasta que ...`**.

### Insertar una sentencia nueva (menú contextual)

**Clic derecho** sobre una figura: la selecciona y abre este menú.

```text
  Editar frase...                 F2
  Insertar antes             >
  Insertar después           >
  Insertar dentro (al principio del bloque)  >   (solo en cabeceras de bloque)
  --------------------------
  Mover arriba
  Mover abajo
  --------------------------
  Eliminar                      Supr
  Copiar frase
```

- **Insertar antes** pone la nueva línea justo encima de la sentencia, con su misma sangría.
- **Insertar después** la pone debajo. Si la sentencia abre un bloque (`Si`, `Mientras`, `Para`...), se inserta **tras el bloque entero**, y en un `Si` tras toda su cadena `Si no, si` / `Si no`.
- **Insertar dentro** la pone como **primera línea del bloque**. Solo se ofrece en cabeceras de bloque: `Si`, `Mientras`, `Para`, `Repetir`, `Según`, funciones... No existe en una sentencia simple como `Mostrar`.

Cada submenú lista las plantillas del **catálogo** (capítulo 13) por categoría: **Entrada y salida**, **Variables**, **Operaciones**, **Decisiones**, **Bucles**, **Listas**, **Funciones** y **Otros**. De cada una ves la **descripción corta** y, a la derecha, el **ejemplo**. Al elegir una:

1. Se inserta una **línea nueva con el ejemplo** y la sangría correcta.
2. Si la plantilla abre un bloque (por ejemplo `Si nota < 5:`), se inserta la cabecera **más una línea hija** `Mostrar "texto".`, para que el bloque no quede vacío. Un `Según` inserta un caso `Si es 1:` con su hija; `Repetir:` inserta además su `Hasta que x >= 10` de cierre.
3. La línea insertada **queda seleccionada** y se abre automáticamente **Editar frase** para que completes los datos. Si cancelas ese cuadro, **la inserción se mantiene**: con **Ctrl+Z** la deshaces.

**Qué plantillas se ofrecen.** Para no proponer frases que no tendrían sentido en ese sitio:

| Dónde insertas | Qué se ofrece |
|---|---|
| Un lugar normal | Todas las sentencias del catálogo, **menos** los fragmentos que solo sirven dentro de una expresión (`longitud de ...`, `elemento 1 de ...`), el título `Algoritmo:`, el comentario, `Hasta que` y los `Si no` y los casos de `Según`. |
| Dentro de un `Según`, o antes o después de uno de sus casos | Solo los casos: `Si es...`, `Cuando es...`, `Caso...` y `En otro caso:` (este último, únicamente si el `Según` no tiene ya uno). |
| Después de un `Si` cuya cadena sigue abierta (sin `Si no:` final) | Lo normal, y además las tres formas de `Si no`: en una línea, en bloque y `Si no, si...`. |

Las líneas `Si no` y `Hasta que` **no admiten insertar antes ni después** (la entrada aparece deshabilitada, en gris): son parte de la sentencia a la que cierran.

### Insertar desde una flecha

También puedes hacer **clic derecho en una flecha**. Si el sitio tiene sentido, el menú ofrece **Insertar aquí**, con los mismos submenús, y la sentencia se inserta justo donde apunta la flecha:

| La flecha... | Inserta |
|---|---|
| Sin etiqueta, sale de una sentencia simple (`Leer`, `Mostrar`, `Poner`, `Llamar`...) | **Después** de esa sentencia, dentro de su bloque. Incluye la flecha que vuelve a un bucle desde la última sentencia del cuerpo. |
| Sin etiqueta, sale de `Inicio` o de un conector hacia la primera figura de una sentencia | **Antes** de esa sentencia. |
| **Sí** de la decisión de un `Si`, `Mientras`, `Para` o `Repetir N veces` con bloque | **Dentro**, al principio del bloque. |
| **No** de la decisión de un `Mientras`, `Para` o `Repetir N veces` | **Después** del bucle. |
| **Sí** de un `Repetir ... Hasta que` | **Después** del bloque. |

**No** se ofrece en la rama **No** de un `Si`, en las ramas de un `Según` ni en las flechas internas de un `Para` o un `Repetir N veces` (las del contador): ahí lo más seguro es editar el texto. Para acertar con una flecha tienes unos 6 píxeles de margen en pantalla.

### Eliminar

Selecciona la figura y pulsa **Supr** (o elige **Eliminar** en el menú). Se borra la sentencia, y si es una **cabecera** se borra **el bloque entero**:

- `Si`: todo el `Si` con su cadena `Si no, si` / `Si no`.
- `Mientras`, `Para`, `Repetir N veces`: la cabecera con su cuerpo.
- `Repetir: ... Hasta que`: el bloque y también su `Hasta que`.
- `Según` y `Definir función`: la cabecera con todo lo que contienen.

Si se van a borrar **más de una línea**, Alglen pregunta antes: **Sí / No**. Si seleccionas solo la rama `Si no`, se borra únicamente esa rama. Si eliminas la última línea de un bloque, el bloque queda vacío (el analizador te lo advertirá con un aviso, no con un error).

### Mover arriba y abajo

**Mover arriba** y **Mover abajo** intercambian la sentencia, **con su bloque como una sola unidad**, con la hermana anterior o siguiente: la que tiene la **misma sangría y el mismo bloque padre**. Una cadena `Si` / `Si no` es una sola unidad, y `Repetir:` junto con su `Hasta que` también. Detalles:

- Si no hay hermana en esa dirección, no ocurre nada, y la entrada del menú aparece **deshabilitada**.
- No se mueven por separado un `Si no` ni un `Hasta que`, ni se puede pasar por encima del título `Algoritmo:`. Los casos de un `Según` se mueven entre sí.
- Las **líneas en blanco y los comentarios** que hay entre dos sentencias se quedan en su sitio.
- La **selección sigue a la sentencia** movida: puedes repetir **Mover abajo** varias veces.

### Copiar frase

**Copiar frase** pone en el portapapeles la frase original de la figura (la misma que ves al editar), lista para pegarla donde quieras, por ejemplo en otra línea del editor.

### Un ejemplo completo, paso a paso

Vamos a cambiar un algoritmo sin escribir en el editor. Copia este texto en una pestaña nueva:

```alg
Algoritmo: promedio de notas
Pedir al usuario "Nota 1:" y guardarla en a.
Pedir al usuario "Nota 2:" y guardarla en b.
Calcular promedio como (a + b) / 2.
Si promedio es mayor o igual que 5, mostrar "Aprobado".
Si no, mostrar "Suspenso".
```

**Paso 1. Seleccionar.** Haz clic en el rectángulo `promedio ← (a + b) / 2`. Lo que verás (captura descrita en texto):

```text
 EDITOR                                    DIAGRAMA
  1  Algoritmo: promedio de notas               (  Inicio  )
  2  Pedir al usuario "Nota 1:" ...                  |
  3  Pedir al usuario "Nota 2:" ...             / Leer a /
 [4] Calcular promedio como (a + b) / 2.            |
  5  Si promedio es mayor o igual ...           / Leer b /
  6  Si no, mostrar "Suspenso".                     |
                                              ##########################
                                              # promedio ← (a + b) / 2 #   <- contorno azul grueso
                                              ##########################
                                                    |
                                               < ¿promedio ≥ 5? >
                                                     ...
 ([4] = línea resaltada y a la vista; el foco sigue en el diagrama)
```

**Paso 2. Editar la frase con un error.** Con la figura seleccionada pulsa **F2**. El cuadro muestra `Calcular promedio como (a + b) / 2`. Imagina que al cambiarla escribes mal el verbo (`Calculer promedio como (a + b) / 2`) y pulsas **Aceptar**: el cuadro no cierra, te enseña el mensaje de error y la sugerencia `¿Quisiste decir...?`, y aparece el botón **Aplicar de todos modos**. Corrige el verbo y pulsa **Aceptar** otra vez. Como la frase vuelve a ser válida, se aplica sin más avisos.

**Paso 3. Insertar después.** Haz **clic derecho** sobre la misma figura y elige **Insertar después > Entrada y salida** y, en la lista, la entrada «Muestra un valor o un texto en pantalla.» (a su derecha ves el ejemplo `Mostrar "Hola mundo"`). Alglen inserta la línea 5, la deja seleccionada y abre **Editar frase**. Escribe `Mostrar "El promedio es", promedio` y pulsa **Aceptar**. El algoritmo queda así:

```alg
Algoritmo: promedio de notas
Pedir al usuario "Nota 1:" y guardarla en a.
Pedir al usuario "Nota 2:" y guardarla en b.
Calcular promedio como (a + b) / 2.
Mostrar "El promedio es", promedio.
Si promedio es mayor o igual que 5, mostrar "Aprobado".
Si no, mostrar "Suspenso".
```

**Paso 4. Cambiar la condición.** Haz doble clic en el rombo `¿promedio ≥ 5?` (o selecciona su figura y pulsa **F2**). El cuadro muestra `Si promedio es mayor o igual que 5, mostrar "Aprobado"`, y tú cambias el 5 por un 6:

```alg
Algoritmo: promedio de notas
Pedir al usuario "Nota 1:" y guardarla en a.
Pedir al usuario "Nota 2:" y guardarla en b.
Calcular promedio como (a + b) / 2.
Mostrar "El promedio es", promedio.
Si promedio es mayor o igual que 6, mostrar "Aprobado".
Si no, mostrar "Suspenso".
```

**Paso 5. Mover.** Selecciona la figura `Mostrar "El promedio es", promedio` y, en su menú contextual, elige **Mover abajo**. Se intercambia con la sentencia siguiente, que es el `Si` con su `Si no`, como una sola unidad, y la selección sigue a la figura movida:

```alg
Algoritmo: promedio de notas
Pedir al usuario "Nota 1:" y guardarla en a.
Pedir al usuario "Nota 2:" y guardarla en b.
Calcular promedio como (a + b) / 2.
Si promedio es mayor o igual que 6, mostrar "Aprobado".
Si no, mostrar "Suspenso".
Mostrar "El promedio es", promedio.
```

Para comprobar que es una sola operación, pulsa **Ctrl+Z**: todo vuelve a como estaba antes del movimiento. **Ctrl+Y** lo rehace. Déjalo movido para el paso siguiente.

**Paso 6. Eliminar.** Selecciona la figura de la decisión (el `Si`) y pulsa **Supr**. Como se va a borrar más de una línea (el `Si` y su `Si no`), Alglen pregunta: `Se van a eliminar 2 líneas (de la 5 a la 6), con todo su bloque. ¿Quieres continuar? (Ctrl+Z lo deshace)`. Si respondes **Sí**, desaparecen las dos y queda:

```alg
Algoritmo: promedio de notas
Pedir al usuario "Nota 1:" y guardarla en a.
Pedir al usuario "Nota 2:" y guardarla en b.
Calcular promedio como (a + b) / 2.
Mostrar "El promedio es", promedio.
```

(Con **Ctrl+Z** recuperas el `Si`.)

**Paso 7. Insertar dentro de un bloque.** Con este otro algoritmo:

```alg
Poner n en 1.
Mientras n <= 3:
    Mostrar n.
    Poner n en n + 1.
```

haz clic derecho sobre el rombo `¿n ≤ 3?` y elige **Insertar dentro > Decisiones** y, en la lista, la entrada «Si se cumple la condición, ejecuta el bloque (sin "entonces")» (ejemplo `Si nota < 5:`). Se inserta la cabecera con una hija de relleno, como primera línea del cuerpo, y se abre **Editar frase** sobre la cabecera:

```alg
Poner n en 1.
Mientras n <= 3:
    Si nota < 5:
        Mostrar "texto".
    Mostrar n.
    Poner n en n + 1.
```

Escribe `Si n es impar:` y pulsa **Aceptar** (los dos puntos se conservan aunque no los teclees). Después selecciona `Mostrar "texto"` y cámbialo con **F2** por `Mostrar "impar"`:

```alg
Poner n en 1.
Mientras n <= 3:
    Si n es impar:
        Mostrar "impar".
    Mostrar n.
    Poner n en n + 1.
```

El mismo resultado se consigue con el clic derecho sobre la flecha **Sí** que sale del rombo, con **Insertar aquí**.

Y un último detalle: si insertas la plantilla `Repetir:` obtienes el bloque completo, con su condición de cierre ya escrita para que la edites:

```alg
Repetir:
    Mostrar "texto".
Hasta que x >= 10
```

### Lo que no se puede hacer con el diagrama

Para que no busques lo que no existe:

- **No se arrastran figuras** para reordenarlas (usa **Mover arriba / abajo**) y **no se pueden seleccionar varias** figuras a la vez.
- **No hay portapapeles de sentencias completas**: **Copiar frase** copia solo la frase.
- Las líneas de los **casos de un `Según`** no tienen figura propia: se editan insertando dentro del `Según` o desde el editor. Tampoco tiene figura la cabecera **`Definir función`**: se elimina o se mueve desde el texto.
- **Insertar** no cubre `Si no`, salvo después de un `Si` que aún no está cerrado.
- Un **comentario** escrito justo encima de una sentencia **no se mueve con ella**.

El motor de edición tolera finales de línea CRLF o LF, tabuladores (cuentan como 4 espacios), la marca BOM, una última línea sin salto final y sangrías de 2 o 4 espacios. Los cambios son mínimos: Alglen reemplaza solo el trozo de texto necesario, sin reescribir el resto del archivo.

## 10.9 Ahora tú

Dibuja en papel el diagrama de este algoritmo y luego compáralo con el que genera Alglen:

```alg
Pedir al usuario "Número:" y guardarlo en n.
Si n es par, mostrar "Par".
Si no, mostrar "Impar".
```

**Solución:** Inicio, un paralelogramo `Leer n`, un rombo `¿n mod 2 = 0?`, un paralelogramo `Mostrar "Par"` en la rama **Sí**, otro `Mostrar "Impar"` en la rama **No**, un conector donde se unen las dos ramas, y Fin.

Y ahora, con el ratón: en ese mismo algoritmo, cambia sin escribir en el editor el texto `"Par"` por `"Es par"` y añade al final una línea `Mostrar "Fin"`.

**Solución:** haz clic en el rombo `¿n mod 2 = 0?` (o en la figura `Mostrar "Par"`: las dos pertenecen a la misma línea) y pulsa **F2**. El cuadro muestra la frase de toda la línea, `Si n es par, mostrar "Par"`; cámbiala a `Si n es par, mostrar "Es par"` y pulsa **Aceptar**. Después, con la misma figura seleccionada, haz clic derecho y elige **Insertar después > Entrada y salida**, la entrada de `Mostrar`, y escribe `Mostrar "Fin"` en el cuadro. Como `Si` abre una cadena con `Si no`, la línea nueva se inserta tras toda la cadena, no entre las dos. Con **Ctrl+Z** dos veces vuelves al original.

---

# Capítulo 11. Ejecución paso a paso y depuración

## 11.1 Dos maneras de ejecutar

- **F5, Ejecutar:** corre el algoritmo de una vez hasta el final. Mientras corre, la línea que se está ejecutando se marca en el editor y en el diagrama (la marca se refresca unas diez veces por segundo, y si el programa se para a esperar un dato, queda sobre la línea que lo pide). Al terminar o detener, se quita.
- **F10, Paso a paso:** ejecuta **una sola instrucción** cada vez que lo pulsas. Es como ver una película fotograma a fotograma.

Los dos modos se pueden mezclar: en pleno paso a paso, **F5** continúa a toda velocidad hasta el final; y si pulsas **F10** mientras un F5 está corriendo, la ejecución **se pausa** y a partir de ahí avanzas de una en una.

La primera vez que pulsas F10, el programa **arranca y se queda parado en la primera instrucción, sin ejecutarla**. Esa instrucción queda marcada. Cada F10 siguiente ejecuta la instrucción marcada y marca la siguiente.

Con el paso a paso verás a la vez:

- **El editor:** la línea que se va a ejecutar **a continuación** (no la que acaba de ejecutarse), con fondo amarillo y una flecha naranja junto al número.
- **El diagrama:** la figura correspondiente a esa línea, iluminada (relleno amarillo y borde naranja).
- **La tabla de variables:** el valor de cada variable justo en ese instante, con lo que ha cambiado marcado en amarillo (ver 11.4).
- **La consola:** lo que se ha mostrado hasta ahora (y las preguntas pendientes).
- **La barra de estado:** el mensaje `Paso a paso: próxima instrucción en la línea 3 (F10 avanza, F5 continúa)`.

Otros controles: **Mayús+F5** (o el botón **■ Detener**) interrumpe la ejecución en cualquier momento, y **Ctrl+F5** (botón **Reiniciar**) vuelve al principio y se queda parado en la primera instrucción, listo para otra tanda de F10.

## 11.2 Qué cuenta como un paso

Un **paso** es lo que se ejecuta con una pulsación de F10. No siempre coincide con "una línea": depende de lo que haga la instrucción. Esta es la regla exacta que sigue el intérprete de Alglen:

| Instrucción | Cuántos pasos cuesta |
|---|---|
| `Poner`, `Calcular`, `Sumar`, `Restar`, `Incrementar`, `Mostrar`, `Pedir`, `Leer`, `Agregar`, `Quitar`, `Crear la lista`, `Terminar`... | **1 paso** cada una. (`Pedir` y `Leer` esperan a que escribas la respuesta en la consola.) |
| `Si condición:` | **1 paso**: se evalúa la condición y se entra en el bloque que toque (o se salta). `Si no:` no tiene paso propio. |
| `Si no, si condición:` | **1 paso más**, pero solo si hay que evaluarla (es decir, si las condiciones anteriores han sido falsas). |
| `Según valor:` | **1 paso**: se compara con los casos y se entra en el que coincide. |
| `Mientras condición:` | **1 paso por cada comprobación de la condición**, incluida la última, la que sale del bucle. Un bucle de N vueltas son **N + 1** pasos de la línea `Mientras`. |
| `Para i desde A hasta B:` | Igual: **1 paso por cada comprobación** (en ese mismo paso se le da su valor a `i`). N vueltas son **N + 1** pasos de la línea `Para`. |
| `Repetir N veces:` | Igual: N vueltas son **N + 1** pasos de la línea `Repetir`; el último decide que ya no hay más vueltas. |
| `Repetir:` ... `Hasta que condición` | **1 paso** para entrar y **1 paso por cada comprobación** de `Hasta que`. Esa comprobación aparece marcada en la línea de `Repetir:`. |
| `Definir función` | **0 pasos**: una definición no se ejecuta; solo se ejecuta cuando alguien la llama. |
| `Llamar a f ...` | **1 paso** para entrar en la función. Después, cada instrucción de dentro cuenta como cualquier otra. `Devolver` cuenta como 1 paso. Si el cuerpo de la función termina sin `Devolver`, se vuelve al sitio de la llamada **sin gastar ningún paso**. |
| Función dentro de una cuenta (`Calcular y como doble(x)`) | La línea se visita **dos veces**: la primera entra en la función; cuando la función devuelve su valor, se vuelve a la misma línea para terminar la cuenta y guardar el resultado. |
| Comentarios y líneas en blanco | **0 pasos**: no son instrucciones. |

Y dos detalles más:

- **Cada comprobación de una condición es un paso.** Por eso, en un bucle verás que la flecha del editor vuelve a la línea del `Mientras` o del `Para` antes de cada vuelta. Es normal: es el momento en que el programa decide si da otra vuelta.
- **Hay un tope de 1 000 000 de pasos.** Si un algoritmo lo supera, Alglen lo detiene diciendo que parece un bucle infinito (capítulo 14).

El diagrama de flujo (capítulo 10) es más detallado que esto: dibuja el avance del contador de un `Para` como una figura aparte. El intérprete, en cambio, lo hace dentro del paso del propio `Para`.

## 11.3 Un ejemplo para seguir

Abre este algoritmo y pulsa **F10** repetidas veces, mirando la tabla de variables:

```alg
Poner a_pagar en 100.
Poner descuento en 10.
Calcular a_pagar como a_pagar - a_pagar * descuento / 100.
Mostrar "Pagas", a_pagar.
```

| Pulsación | Línea ejecutada | `a_pagar` | `descuento` | Consola |
|---|---|---|---|---|
| 1 | (arranca y marca la línea 1) | | | |
| 2 | 1 | **100** | | |
| 3 | 2 | 100 | **10** | |
| 4 | 3 | **90** | 10 | |
| 5 | 4 | 90 | 10 | `Pagas 90` |

En negrita está lo que la tabla de variables marca en amarillo en cada pulsación. Tras la quinta pulsación el algoritmo ha terminado y la consola escribe `— El programa terminó —`.

## 11.4 La tabla de variables marca lo que cambia

En la tabla de variables (columnas **Nombre**, **Tipo** y **Valor**), cada vez que avanzas **se marca en amarillo** la fila de toda variable cuyo valor ha cambiado desde la pulsación anterior, y también la de las variables que acaban de nacer. Así no tienes que comparar números de memoria: tus ojos van directamente a lo que ha hecho la última instrucción.

Algunos detalles:

- Si una instrucción **no cambia** ninguna variable (un `Mostrar`, por ejemplo), no hay nada en amarillo.
- Si una variable recibe **el mismo valor que ya tenía**, no se marca, porque no ha cambiado.
- Los textos se ven entre comillas (`"Marta"`) y las listas entre corchetes (`[7, 5, 9]`); si un valor es larguísimo, se recorta con puntos suspensivos.
- La tabla muestra siempre las variables **de la función en la que estás**. Si el programa entra en una función, la tabla cambia a las variables de esa función (empezando por sus parámetros) y, al salir, vuelve a las de fuera. Lo vemos en 11.6.

## 11.5 Un bucle, paso a paso

Este algoritmo quiere sumar los números del 1 al 5, pero muestra 10 en vez de 15:

```alg
Poner suma en 0.
Para i desde 1 hasta 4:
    Sumar i a suma.
Mostrar suma.
```

```text
10
```

Pulsa F10 y sigue la tabla. Observa que la flecha del editor sube y baja entre la línea 2 (el `Para`) y la línea 3 (el cuerpo). Estos son los once pasos:

| Paso | Línea ejecutada | Qué ocurre | `i` | `suma` |
|---|---|---|---|---|
| 1 | 1 | `suma` nace con 0 | | 0 |
| 2 | 2 | 1.ª comprobación: `i` vale 1, entra | 1 | 0 |
| 3 | 3 | suma 1 | 1 | 1 |
| 4 | 2 | 2.ª comprobación: `i` vale 2, entra | 2 | 1 |
| 5 | 3 | suma 2 | 2 | 3 |
| 6 | 2 | 3.ª comprobación: `i` vale 3, entra | 3 | 3 |
| 7 | 3 | suma 3 | 3 | 6 |
| 8 | 2 | 4.ª comprobación: `i` vale 4, entra | 4 | 6 |
| 9 | 3 | suma 4 | 4 | 10 |
| 10 | 2 | 5.ª comprobación: el siguiente valor, 5, ya pasa de 4: el bucle termina | 4 | 10 |
| 11 | 4 | `Mostrar suma` escribe `10` | 4 | 10 |

Aquí se ve la regla de la sección 11.2: cuatro vueltas son **cinco** pasos del `Para`. Y se ve el fallo: la última comprobación saca al programa del bucle **sin haber sumado el 5**. El `hasta` debería ser 5. Es un fallo típico, **de uno de menos** (en inglés, *off-by-one*), uno de los más frecuentes en programación.

## 11.6 Las funciones, paso a paso

Cuando el programa entra en una función, la tabla de variables cambia:

```alg
Definir función doble que recibe n:
    Devolver n * 2.

Poner x en 5.
Calcular y como doble(x).
Mostrar y.
```

```text
10
```

| Paso | Línea ejecutada | Qué ocurre | La tabla muestra |
|---|---|---|---|
| 1 | 4 | `x` nace con 5 | `x` = 5 |
| 2 | 5 | Entra en `doble`: llama con el valor de `x` | `n` = 5 (las variables de la función) |
| 3 | 2 | `Devolver n * 2`: la función termina y entrega 10 | `x` = 5 |
| 4 | 5 | Vuelve a la línea del `Calcular` y termina la cuenta | `x` = 5, `y` = 10 |
| 5 | 6 | `Mostrar y` escribe `10` | `x` = 5, `y` = 10 |

Las líneas 1 a 3 (la definición de la función y la línea en blanco) no son pasos. Y fíjate en que la línea 5 se visita dos veces, como explica la tabla de la sección 11.2. Con una función recursiva, cada llamada tiene su propia tabla de variables, y verás cómo la ejecución "baja" llamada a llamada y luego "sube" devolviendo los resultados.

## 11.7 Qué es depurar

**Depurar** es encontrar y arreglar los errores de un algoritmo (en inglés *bugs*, "bichos"). La técnica más fiable tiene tres pasos:

1. **Predice.** Antes de pulsar F10, piensa qué valor deberían tener las variables después de la línea.
2. **Observa.** Pulsa F10 y mira la tabla de variables.
3. **Compara.** Si coinciden, sigue. Si no, **ahí está el error**: justo en la línea que acabas de ejecutar.

Es el método del detective: no mires todo el código a ver si algo salta a la vista; avanza hasta que lo observado deje de coincidir con lo esperado.

## 11.8 Trucos para depurar

- **Mostrar a mano.** Añade `Mostrar "aquí, i vale", i.` dentro del bucle para ver qué ocurre. Cuando lo arregles, bórralo.
- **Reducir el problema.** Prueba primero con datos pequeños (3 notas, no 300).
- **Un cambio a la vez.** Cambia una cosa, ejecuta y comprueba.
- **Cuando hay un error,** mira la línea que indica el mensaje y también **la anterior**: a veces el fallo nace antes.
- **Sigue el diagrama.** Si la figura iluminada no es la que esperabas, la condición de un rombo no dice lo que crees.
- **Fíjate en el amarillo.** Si tras una instrucción no se pone nada en amarillo y esperabas un cambio, esa instrucción no ha hecho lo que crees.
- **Usa F5 para llegar y F10 para mirar.** Pulsa F10 para pausar justo antes de la parte sospechosa, o pon un `Pedir` antes de ella para que el programa se detenga a esperar.

## 11.9 Ahora tú

Este algoritmo comprueba si un número es primo. Ejecútalo con **F10** y escribe 15. ¿Qué valor tiene `esprimo` al final y qué valor tenía `divisor` cuando cambió?

<!--entrada: 15-->
```alg
Pedir al usuario "Número a revisar:" y guardarlo en n.
Poner esprimo en verdadero.
Poner divisor en 2.
Mientras divisor * divisor <= n y esprimo:
    Si n es múltiplo de divisor, poner esprimo en falso.
    Incrementar divisor.
Si esprimo, mostrar n, "es primo".
Si no, mostrar n, "no es primo".
```

```text
15 no es primo
```

**Solución:** `esprimo` pasa a `falso` cuando `divisor` vale 3 (porque 15 es múltiplo de 3). A continuación `divisor` sube a 4, la condición del `Mientras` deja de cumplirse y el bucle termina; se muestra `15 no es primo`. (Con 2 no cambia nada: 15 no es múltiplo de 2.)

El ejemplo [12_numero_primo.alg](../ejemplos/12_numero_primo.alg) hace lo mismo tres veces seguidas con tres datos (29, 15 y 1).

---

# Capítulo 12. Exportar a C++ y Python

Cuando tu algoritmo funciona, puedes **traducirlo** a un lenguaje de programación profesional con el menú **Exportar**:

- **Exportar > Exportar a C++...** (o el botón **C++**) genera código C++17.
- **Exportar > Exportar a Python...** (o el botón **Python**) genera código Python 3.

Es como pasar tu receta a otro idioma: el plato es el mismo, y por eso es una buena forma de **empezar a leer código real**: compara tu texto en español con el resultado.

## 12.1 Cómo se exporta

1. Escribe tu algoritmo y comprueba que no tiene errores (nada subrayado en rojo). Los *avisos* no impiden exportar; los *errores* sí: si los hay, Alglen te dice `Corrige primero los errores del algoritmo (marcados en rojo en el editor).`
2. Elige **Exportar a C++...** o **Exportar a Python...**.
3. Se abre una ventana (`Código C++` o `Código Python`) con el programa completo. Tiene tres botones: **Copiar** (lo manda al portapapeles; el botón dice `¡Copiado!` un momento), **Guardar como...** (te propone el nombre de tu archivo con la extensión `.cpp` o `.py`, o `algoritmo` si aún no lo has guardado) y **Cerrar** (también vale la tecla Esc).

El código generado es **completo**: compila o se ejecuta tal cual. Y cada instrucción de tu algoritmo aparece como un **comentario** justo encima del código que la traduce, para que veas qué línea de Alglen corresponde a cuál.

## 12.2 Un ejemplo completo

Este es el algoritmo (el factorial recursivo del capítulo 9):

<!--sin-salida-->
```alg
Algoritmo: factorial recursivo
Definir función factorial que recibe n:
    Si n es menor o igual que 1 entonces:
        Devolver 1.
    Devolver n * factorial(n - 1).

Mostrar "5! =", factorial(5).
```

Al ejecutarlo muestra `5! = 120`. Esto es **exactamente** lo que genera Alglen en **C++**:

```cpp
// Programa generado por Alglen (C++17)
// Algoritmo: factorial recursivo
// Compilar:  g++ -std=c++17 -o programa programa.cpp
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

// Muestra un numero como Alglen: enteros sin decimales
inline std::string al_fmt(double x) {
    char buf[64];
    if (std::floor(x) == x && std::fabs(x) < 1e15)
        std::snprintf(buf, sizeof buf, "%.0f", x);
    else
        std::snprintf(buf, sizeof buf, "%.10g", x);
    return buf;
}
inline std::string al_fmt(bool b) { return b ? "verdadero" : "falso"; }
inline std::string al_fmt(const std::string& s) { return s; }
template <class X>
std::string al_fmt(const std::vector<X>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) s += ", ";
        s += al_fmt(static_cast<X>(v[i]));
    }
    return s + "]";
}

double factorial(double n);

// Definir función factorial que recibe n:
double factorial(double n) {
    // Si n es menor o igual que 1 entonces:
    if (n <= 1) {
        // Devolver 1
        return 1;
    }
    // Devolver n * factorial(n - 1)
    return n * factorial(n - 1);
}

int main() {
    // Mostrar "5! =", factorial(5)
    std::cout << "5! = " << al_fmt(factorial(5)) << "\n";
    return 0;
}
```

Y esto es lo que genera en **Python**:

```python
# Programa generado por Alglen (Python 3)
# Algoritmo: factorial recursivo

import math


def _t(x):
    """Convierte un valor a texto como lo hace Alglen."""
    if isinstance(x, bool):
        return "verdadero" if x else "falso"
    if isinstance(x, (int, float)):
        x = float(x)
        if math.isfinite(x) and x == math.floor(x) and abs(x) < 1e15:
            return "%.0f" % x
        return "%.10g" % x
    if isinstance(x, list):
        return "[" + ", ".join(_t(e) for e in x) + "]"
    if x is None:
        return ""
    return str(x)



# Definir función factorial que recibe n:
def factorial(n):
    # Si n es menor o igual que 1 entonces:
    if n <= 1:
        # Devolver 1
        return 1
    # Devolver n * factorial(n - 1)
    return n * factorial(n - 1)


def principal():
    # Mostrar "5! =", factorial(5)
    print("5! =", _t(factorial(5)))


if __name__ == "__main__":
    principal()
```

Cómo leerlo:

- **Arriba** hay unas líneas de ayuda (`al_fmt` en C++, `_t` en Python) que se encargan de **escribir los números como lo hace Alglen**: los enteros sin decimales (`120`, no `120.0`) y los lógicos como `verdadero` y `falso`. Solo se incluyen las ayudas que tu programa necesita: un algoritmo sencillo lleva muy pocas.
- Tu función `factorial` se convierte en una función normal de C++ (con su declaración previa) o en un `def` de Python. Fíjate en la sangría y en las llaves `{ }`: en C++ los bloques se delimitan con llaves; en Python, con `:` y la sangría, igual que en Alglen.
- El programa principal es `main` en C++ y `principal()` en Python.
- Mostrar `"5! =", factorial(5)` se convierte en `std::cout << ... << "\n"` o en `print(...)`; los elementos van separados por un espacio, como en Alglen.

## 12.3 Cómo se compila y se ejecuta

- **C++:** guarda el archivo como `factorial.cpp` y compila con `g++ -std=c++17 -o factorial factorial.cpp`; luego ejecuta `factorial`. (Necesitas un compilador, como MinGW-w64; la línea `Compilar:` del encabezado del archivo te recuerda el comando.)
- **Python:** guarda el archivo como `factorial.py` y ejecútalo con `python factorial.py` (necesitas tener Python 3 instalado).

Si el programa pide datos, los lees del teclado igual que en Alglen. Los dos programas generados se han comprobado con los ejemplos del curso: dan la misma salida que el intérprete de Alglen.

## 12.4 Cómo se traduce cada cosa

| En Alglen | En C++ | En Python |
|---|---|---|
| `Mostrar a, b` | `std::cout << ... << "\n"` | `print(..., ...)` |
| `Pedir ... y guardarlo en n` | `std::cout << "pregunta" << " "; n = al_numero(al_leer());` | `n = _leer("pregunta")` |
| `Si ... entonces:` / `Si no:` | `if (...) { } else { }` | `if ...:` / `else:` |
| `Mientras c:` | `while (c) { }` | `while c:` |
| `Repetir:` ... `Hasta que c` | `do { } while (!(c));` | `while True:` con `if c: break` al final |
| `Repetir 2 veces:` | `for (int al_rep1 = 0; al_rep1 < 2; ++al_rep1)` | `for _ in range(2):` |
| `Para i desde 1 hasta 5:` | un bloque con un `for` sobre un contador auxiliar (`al_k1`) que calcula `i` en cada vuelta | `for i in _rango(1, 5):` |
| `Para cada x en L:` | igual que un `Para` sobre una posición oculta (`v_posicion_x`) | `for v_posicion_x in _rango(1, len(L)):` y `x = L[...]` |
| `Según n:` y sus casos | `const double al_valor2 = n;` y `if ... else if ... else` | `_s1 = n` y `if ... elif ... else` |
| `Crear la lista L con 1, 2` | `std::vector<double> L; L = {1, 2};` | `L = [1, 2]` |
| `Definir función f que recibe a` | `double f(double a)` (con declaración previa) | `def f(a):` |
| `Terminar` | `return 0;` | `return` |

El `Para` es más largo que un `for` típico de C++ a propósito: así copia exactamente lo que hace Alglen (calcular `i` desde el principio en cada vuelta, sin acumular errores de decimales, y sin que cambiar `i` dentro del cuerpo altere el número de vueltas).

## 12.5 El criterio de tipos (C++)

Alglen no pide que declares los tipos de las variables; C++ sí. Por eso, antes de generar el código, el exportador **averigua el tipo de cada variable** mirando cómo la usas:

- Un **número** (entero o decimal) se guarda siempre como **`double`**: `double suma = 0;`. Así `7 / 2` da `3.5` igual que en Alglen.
- Un **texto** es `std::string`, un **lógico** es `bool`, y una lista es `std::vector<double>` (o de `std::string`, o de `bool`).
- Las variables que solo reciben un `Pedir` se tipan **por cómo se usan**: si entran en una cuenta o se comparan con números, son `double`; si solo se muestran o se pegan a otros textos, son texto.
- Todas las variables se declaran juntas al principio de `main`, en el apartado `// Variables`.

Solo si **una misma variable mezcla tipos** (por ejemplo, primero guarda un número y luego un texto), esa variable, y solo esa, pasa a ser de un tipo especial llamado **`Val`**, que puede guardar un número, un texto, un lógico o una lista. `Val` está definido dentro del propio archivo generado, así que el código sigue compilando sin nada extra. Un ejemplo real:

```alg
Poner x en 5.
Mostrar x.
Poner x en "cinco".
Mostrar x, longitud de x.
```

El exportador ve que `x` es número y texto a la vez, y genera:

```cpp
    Val x;
    // Poner x en 5
    x = 5;
    // Mostrar x
    std::cout << x.str() << "\n";
    // Poner x en "cinco"
    x = "cinco";
    // Mostrar x, longitud de x
    std::cout << x.str() << " " << al_fmt(x.longitud()) << "\n";
```

Es poco habitual (casi siempre es mejor que una variable guarde un solo tipo de dato), pero está ahí para que cualquier algoritmo que funcione en Alglen compile en C++. Python no necesita nada de esto: es dinámico igual que Alglen.

## 12.6 Las listas empiezan en 0

En Alglen el primer elemento de una lista es el **1**; en C++ y en Python es el **0**. El exportador lo ajusta por ti restando 1 a cada posición:

```alg
Crear la lista notas con 7, 5, 9.
Mostrar "Primero:", elemento 1 de notas.
Poner en el elemento 2 de notas el valor 8.
```

```cpp
        // Crear la lista notas con 7, 5, 9
        notas = {7, 5, 9};
        // Mostrar "Primero:", elemento 1 de notas
        std::cout << "Primero: " << al_fmt(notas.at(0)) << "\n";
        // Poner en el elemento 2 de notas el valor 8
        notas.at(1) = 8;
```

```python
    # Crear la lista notas con 7, 5, 9
    notas = [7, 5, 9]
    # Mostrar "Primero:", elemento 1 de notas
    print("Primero:", _t(notas[0]))
    # Poner en el elemento 2 de notas el valor 8
    notas[1] = 8
```

Cuando la posición es una variable (`elemento i de notas`), el código generado hace la resta por ti (`notas.at(static_cast<size_t>(i) - 1)` en C++). Y si te sales de la lista, los dos programas se detienen con un error. Si luego **retocas a mano** el código exportado, recuerda que ahí las listas ya cuentan desde 0.

## 12.7 Nombres con tildes y eñes

Los nombres de variables y funciones pueden llevar tildes y ñ en Alglen, pero en el código exportado se **convierten** a letras sin tilde, para que cualquier compilador los acepte:

| En Alglen | En el código exportado |
|---|---|
| `año` | `anyo` |
| `niño` | `ninyo` |
| `canción` | `cancion` |
| á é í ó ú ü | a e i o u u |
| ñ | ny |
| ç | c |

Además, si el nombre coincide con una palabra reservada del lenguaje de destino, se le añade un guion bajo al final: una variable llamada `class` pasa a ser `class_`, `int` a `int_` y, en Python, `print` a `print_`. Los textos que muestras (`"canción"`) **no** se tocan: salen con sus tildes.

## 12.8 Diferencias con el intérprete que siguen existiendo

El código exportado hace lo mismo que el intérprete de Alglen en los programas normales: la misma salida, los mismos números con el mismo formato y las listas con el mismo contenido. Pero no es idéntico en las **situaciones de error**, porque el intérprete de Alglen detecta los problemas y los explica en español, y C++ y Python no. Estas son las diferencias que conviene conocer:

| Situación | Intérprete de Alglen | C++ exportado | Python exportado |
|---|---|---|---|
| **Dividir entre cero** (`1 / n` con `n` = 0) | Se detiene: `No se puede dividir entre cero` | No falla: da `inf` (infinito) y sigue | Se detiene con `ZeroDivisionError: division by zero` |
| **Raíz de un número negativo** | Se detiene con un mensaje en español | Da `nan` ("no es un número") y sigue | Se detiene con `ValueError` |
| **Posición fuera de la lista** | Se detiene: `El elemento 4 no existe: la lista 'datos' tiene 3 elementos` | Se detiene con `Error: vector::_M_range_check ...` (en inglés) | Se detiene con `IndexError: list index out of range` |
| **El usuario escribe un texto donde se espera un número** (`abc`) | Se detiene: `Se esperaba un número pero se encontró el texto "abc"` | Lo toma como **0** y sigue | Lo guarda como texto: `"abc" * 2` daría `abcabc` y `"abc" + 1` daría un error |
| **Se acaban los datos** (no hay más que leer) | Se detiene: `No hay más datos para leer` | Lee un texto vacío (o un 0) y sigue | Lee un texto vacío y sigue |
| **Sumar un texto y un número con `+`** (`"n=" + 3`) | Pega los dos como texto: `n=3` | Pega los dos como texto | Se detiene con `TypeError` (usa `unido con`, que sí funciona en los tres) |
| **Bucle infinito** | A 1 000 000 de pasos se detiene y avisa | No hay tope: sigue hasta que lo pares tú | No hay tope: sigue hasta que lo pares tú |
| **Recursión sin caso base** | A 1000 llamadas se detiene y avisa | El programa se cierra de golpe (desbordamiento de pila) | `RecursionError` hacia las 1000 llamadas |
| **Un error cualquiera** | `Error en la línea N: ...` en la consola | Escribe `Error: ...` y termina con código 1 | Muestra el error de Python (*traceback*) y termina con código 1 |

La moraleja: **depura en Alglen** (donde los errores salen claros, con su línea) y exporta cuando el algoritmo ya funciona. Si en el programa exportado necesitas protegerte, usa una decisión (`Si n es distinto de 0 ...`) como en el capítulo 14: así el algoritmo es correcto en los tres sitios.

Otras diferencias menores: `aleatorio` da números distintos en cada ejecución, claro; y el programa exportado no tiene el tope de 1 000 000 de pasos ni muestra la tabla de variables.

Cosas que **antes** eran diferencias y ya no lo son: la longitud de un texto con tildes cuenta caracteres (no bytes) en los tres; cambiar el contador de un `Para` dentro del cuerpo no altera las vueltas en ninguno; y el resto (`resto de a entre b`) y el redondeo (`redondear`) dan lo mismo.

## 12.9 Ahora tú

Exporta `10_factorial.alg` a Python y localiza en el archivo generado el bucle `for`. ¿Con qué número empieza y en cuál termina el contador?

**Solución:** el bucle es `for i in _rango(2, n):`. Empieza en 2 y termina en `n`, **incluido** (`_rango` es una pequeña función del propio archivo que, a diferencia de `range`, incluye el último valor, igual que `hasta` en Alglen).

---

# Capítulo 13. Catálogo de frases

Esta es la lista completa de frases que entiende Alglen, por categorías. Las reglas para leerla:

- Lo que va entre `[corchetes]` es **opcional**.
- `(a|b|c)` son **sinónimos**: puedes usar cualquiera.
- `{valor}` es una expresión (un número, una variable, una cuenta...), `{variable}` es un nombre y `{texto}` es un texto entre comillas.
- `{bloque}` indica que debajo va un bloque de instrucciones con sangría.
- El punto final de cada frase es opcional.

La tabla de abajo tiene las **153 frases** (plantillas) que Alglen trae de serie, agrupadas en 8 categorías. No está escrita a mano: se genera a partir del propio programa con el script `manual/generar_catalogo.ps1`, así que siempre coincide con lo que de verdad entiende. Las mismas frases, con un buscador, están en el menú **Ayuda > Frases disponibles**. Después de la tabla verás otras formas de escribir lo mismo (13.1) y lo que no existe (13.2).

<!--CATALOGO-->

### Entrada y salida

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `leer {variable}` | Pide un dato al usuario y lo guarda en una variable. | `Leer edad` |
| `pedir {variable}` | Pide un dato al usuario y lo guarda en una variable. | `Pedir nombre` |
| `preguntar {variable}` | Pregunta un dato al usuario y lo guarda en una variable. | `Preguntar color` |
| `(ingresar\|solicitar\|capturar) {variable}` | Pide que se ingrese un dato y lo guarda. | `Ingresar cantidad` |
| `leer {variable}, {variable} y {variable}` | Lee varios datos seguidos, uno por variable. | `Leer a, b y c` |
| `pedir al usuario {texto} y guardarlo en {variable}` | Muestra una pregunta, espera la respuesta y la guarda. | `Pedir al usuario "¿Cuántas notas?" y guardarlo en cantidad` |
| `preguntar {texto} y guardarlo en {variable}` | Hace una pregunta y guarda la respuesta. | `Preguntar "¿Cómo te llamas?" y guardarlo en nombre` |
| `leer {texto} y guardar en {variable}` | Muestra un mensaje, lee la respuesta y la guarda. | `Leer "Escribe un número:" y guardar en n` |
| `pedir al usuario [la] {palabras} y guardarla en {variable}` | Si en vez de comillas pones palabras, esas palabras son la pregunta. | `Pedir al usuario la edad y guardarla en edad` |
| `solicitar al usuario {texto} y guardarlo en {variable}` | Solicita un dato con un mensaje y lo guarda. | `Solicitar al usuario "Tu nombre:" y guardarlo en nombre` |
| `pedir {texto} y guardar el resultado en {variable}` | Pide un valor mostrando una pregunta y guarda el resultado. | `Pedir "Dame un número" y guardar el resultado en x` |
| `mostrar {valor}` | Muestra un valor o un texto en pantalla. | `Mostrar "Hola mundo"` |
| `mostrar {valor}, {valor}[ y {valor}]` | Muestra varios valores en una línea, separados por un espacio. | `Mostrar "El promedio es", promedio` |
| `mostrar {valor}, {valor} y {valor}` | El último elemento puede ir precedido de «y». | `Mostrar "Total:", a y b` |
| `escribir {valor}` | Igual que Mostrar: escribe un valor en pantalla. | `Escribir "Hola"` |
| `imprimir {valor}` | Igual que Mostrar: imprime un valor. | `Imprimir resultado` |
| `decir {valor}` | Igual que Mostrar: dice un mensaje. | `Decir "Bienvenido"` |
| `visualizar {valor}` | Igual que Mostrar: visualiza un valor. | `Visualizar total` |
| `mostrar en pantalla {valor}` | Muestra algo «en pantalla». | `Mostrar en pantalla "Listo"` |
| `mostrar {expresion}` | Puedes mostrar directamente el resultado de una cuenta. | `Mostrar 2 + 3 * 4` |

### Variables

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `poner {variable} en {valor}` | Guarda un valor en una variable (se crea si no existe). | `Poner suma en 0` |
| `guardar {valor} en {variable}` | Guarda un valor en una variable. | `Guardar 10 en limite` |
| `asignar {valor} a {variable}` | Asigna un valor a una variable. | `Asignar 5 a x` |
| `asignar a {variable} el valor {valor}` | Otra forma de asignar un valor. | `Asignar a x el valor 5` |
| `{variable} vale {valor}` | La variable pasa a valer el valor indicado. | `x vale 5` |
| `{variable} = {valor}` | Asignación con el símbolo igual. | `x = 5` |
| `{variable} toma el valor {valor}` | La variable toma el valor indicado. | `contador toma el valor 1` |
| `establecer {variable} en {valor}` | Establece el valor de una variable. | `Establecer total en 100` |
| `definir {variable} como {valor}` | Define una variable con un valor inicial. | `Definir limite como 10` |
| `inicializar {variable} en {valor}` | Da un valor inicial a una variable. | `Inicializar suma en 0` |
| `calcular {variable} como {expresion}` | Calcula una expresión y guarda el resultado. | `Calcular area como base * altura` |
| `calcular {variable} como {valor} entre {valor}` | Calcula una división con palabras. | `Calcular promedio como suma entre cantidad` |
| `calcular {variable} igual a {expresion}` | Otra forma de escribir un cálculo. | `Calcular doble igual a x * 2` |

### Operaciones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `sumar {valor} a {variable}` | Suma un valor a una variable. | `Sumar 5 a total` |
| `acumular {valor} en {variable}` | Acumula un valor en una variable (la suma). | `Acumular nota en suma` |
| `restar {valor} de {variable}` | Resta un valor a una variable. | `Restar 2 de vidas` |
| `multiplicar {variable} por {valor}` | Multiplica una variable por un valor. | `Multiplicar factorial por i` |
| `dividir {variable} entre {valor}` | Divide una variable entre un valor. | `Dividir total entre 2` |
| `dividir {variable} por {valor}` | Igual que dividir entre. | `Dividir total por 2` |
| `incrementar {variable}` | Suma 1 a la variable. | `Incrementar contador` |
| `incrementar {variable} en {valor}` | Suma un valor a la variable. | `Incrementar contador en 5` |
| `aumentar {variable}[ en {valor}]` | Igual que Incrementar. | `Aumentar edad en 1` |
| `disminuir {variable}` | Resta 1 a la variable. | `Disminuir vidas` |
| `disminuir {variable} en {valor}` | Resta un valor a la variable. | `Disminuir vidas en 2` |
| `decrementar {variable}[ en {valor}]` | Igual que Disminuir. | `Decrementar n` |
| `reducir {variable} en {valor}` | Resta un valor a la variable. | `Reducir stock en 3` |
| `duplicar {variable}` | Multiplica la variable por 2. | `Duplicar x` |
| `triplicar {variable}` | Multiplica la variable por 3. | `Triplicar x` |
| `elevar {variable} a {valor}` | Eleva la variable a una potencia. | `Elevar x a 2` |
| `resto de {valor} entre {valor}` | Resto de una división entera. | `Calcular r como resto de 17 entre 5` |
| `{valor} elevado a {valor}` | Potencia. | `Calcular p como 2 elevado a 10` |
| `{valor} elevado al cuadrado` | Cuadrado de un valor. | `Calcular c como x elevado al cuadrado` |
| `raíz de {valor}` | Raíz cuadrada. | `Calcular r como raíz de 144` |
| `valor absoluto de {valor}` | Valor absoluto (sin signo). | `Calcular d como valor absoluto de a - b` |
| `redondear({valor})` | Redondea al entero más cercano. | `Calcular r como redondear(3.7)` |
| `parte entera de {valor}` | Parte entera de un número. | `Calcular e como parte entera de 7.9` |
| `aleatorio entre {valor} y {valor}` | Número entero al azar en un rango. | `Calcular dado como aleatorio entre 1 y 6` |
| `texto({valor})` | Convierte un valor en texto. | `Calcular t como texto(5)` |
| `número({valor})` | Convierte un texto en número. | `Calcular n como número("42")` |
| `{valor} unido con {valor}` | Une dos textos. | `Calcular saludo como "Hola, " unido con nombre` |
| `longitud de {valor}` | Cantidad de caracteres de un texto o de elementos de una lista. | `Mostrar longitud de nombre` |
| `mayúsculas de {texto}` | Convierte un texto a mayúsculas. | `Calcular m como mayúsculas de nombre` |
| `minúsculas de {texto}` | Convierte un texto a minúsculas. | `Calcular m como minúsculas de nombre` |

### Decisiones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `si {condicion}, {frase}` | Si se cumple la condición, hace la frase. | `Si edad es mayor o igual que 18, mostrar "Adulto"` |
| `si {condicion} entonces {frase}` | Igual que la anterior, con «entonces». | `Si x > 3 entonces mostrar "grande"` |
| `si {condicion} entonces:{bloque}` | Si se cumple la condición, ejecuta el bloque de abajo. | `Si x > 3 entonces:` |
| `si {condicion}:{bloque}` | Si se cumple la condición, ejecuta el bloque (sin «entonces»). | `Si nota < 5:` |
| `si no, {frase}` | Si no se cumplió el Si anterior, hace la frase. | `Si no, mostrar "Reprobado"` |
| `si no:{bloque}` | Si no se cumplió el Si anterior, ejecuta el bloque. | `Si no:` |
| `si no, si {condicion} entonces:{bloque}` | Otra condición si la anterior no se cumplió. | `Si no, si x == 0 entonces:` |
| `sino:{bloque}` | Igual que «Si no:». | `Sino:` |
| `de lo contrario:{bloque}` | Igual que «Si no:». | `De lo contrario:` |
| `en caso contrario, {frase}` | Igual que «Si no,». | `En caso contrario, mostrar "otro"` |
| `según {valor}:{bloque}` | Compara un valor con varios casos. | `Según opcion:` |
| `dependiendo de {valor}:{bloque}` | Igual que «Según». | `Dependiendo de opcion:` |
| `si es {valor}:{bloque}` | Un caso dentro de un «Según». | `Si es 1:` |
| `cuando es {valor}:{bloque}` | Un caso dentro de un «Según». | `Cuando es "a":` |
| `caso {valor}:{bloque}` | Un caso dentro de un «Según». | `Caso 3:` |
| `en otro caso:{bloque}` | El caso por defecto de un «Según». | `En otro caso:` |
| `por defecto:{bloque}` | El caso por defecto de un «Según». | `Por defecto:` |
| `{valor} es igual a {valor}` | Comparación: son iguales. | `Si clave es igual a "abc", mostrar "ok"` |
| `{valor} es distinto de {valor}` | Comparación: son diferentes. | `Si x es distinto de 0, mostrar x` |
| `{valor} es mayor que {valor}` | Comparación: mayor. | `Si x es mayor que 10, mostrar x` |
| `{valor} es menor que {valor}` | Comparación: menor. | `Si x es menor que 10, mostrar x` |
| `{valor} es mayor o igual que {valor}` | Comparación: mayor o igual. | `Si x es mayor o igual que 5, mostrar x` |
| `{valor} es menor o igual que {valor}` | Comparación: menor o igual. | `Si x es menor o igual que 5, mostrar x` |
| `{valor} es múltiplo de {valor}` | Comparación: es divisible entre el otro. | `Si n es múltiplo de 3, mostrar "tres"` |
| `{valor} es par` | Comparación: es un número par. | `Si n es par, mostrar "par"` |
| `{valor} es impar` | Comparación: es un número impar. | `Si n es impar, mostrar "impar"` |
| `{valor} está entre {valor} y {valor}` | Comparación: está dentro de un rango (incluye los extremos). | `Si n está entre 1 y 10, mostrar "ok"` |
| `{valor} (==\|!=\|<\|<=\|>\|>=) {valor}` | Comparación con símbolos. | `Si a != b, mostrar "distintos"` |
| `{valor} no es {comparacion}` | Niega una comparación. | `Si n no es par, mostrar "impar"` |
| `{condicion} y {condicion}` | Se cumplen las dos condiciones. | `Si x > 1 y x < 10, mostrar "rango"` |
| `{condicion} o {condicion}` | Se cumple al menos una condición. | `Si x < 1 o x > 10, mostrar "fuera"` |
| `{valor} es mayor que {valor} y menor que {valor}` | El sujeto se puede omitir en la segunda parte. | `Si x es mayor que 1 y menor que 10, mostrar "dentro"` |
| `{valor} es positivo\|negativo` | Comparación con cero. | `Si x es positivo, mostrar "mayor que cero"` |

### Bucles

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `repetir {valor} veces:{bloque}` | Repite el bloque una cantidad de veces. | `Repetir 3 veces:` |
| `repetir {valor} veces, {frase}` | Repite una frase una cantidad de veces. | `Repetir 3 veces, mostrar "hola"` |
| `hacer {valor} veces:{bloque}` | Igual que «Repetir N veces». | `Hacer 3 veces:` |
| `para {variable} desde {valor} hasta {valor}:{bloque}` | Cuenta de uno en uno desde un valor hasta otro. | `Para i desde 1 hasta 10:` |
| `para {variable} desde {valor} hasta {valor} de {paso} en {paso}:{bloque}` | Cuenta con un paso distinto de 1 (puede ser negativo). | `Para i desde 10 hasta 0 de -2 en -2:` |
| `para {variable} desde {valor} hasta {valor} con paso {valor}:{bloque}` | Otra forma de indicar el paso. | `Para i desde 1 hasta 10 con paso 2:` |
| `para {variable} desde {valor} hasta {valor} bajando:{bloque}` | Cuenta hacia atrás de uno en uno. | `Para i desde 5 hasta 1 bajando:` |
| `para cada {variable} en {lista}:{bloque}` | Recorre todos los elementos de una lista. | `Para cada nota en notas:` |
| `mientras {condicion}:{bloque}` | Repite el bloque mientras se cumpla la condición. | `Mientras x < 10:` |
| `mientras que {condicion} hacer:{bloque}` | Igual que Mientras. | `Mientras que x < 10 hacer:` |
| `repetir:{bloque} + hasta que {condicion}` | Repite el bloque al menos una vez, hasta que se cumpla la condición (la línea «Hasta que» va debajo, con la misma sangría que «Repetir:»). | `Repetir:` |
| `hasta que {condicion}` | Cierra un bloque «Repetir:». | `Hasta que x >= 10` |
| `repetir hasta que {condicion}:{bloque}` | Repite el bloque hasta que se cumpla la condición. | `Repetir hasta que x > 5:` |
| `terminar` | Detiene el programa. | `Terminar` |
| `detener [el programa]` | Detiene el programa. | `Detener el programa` |
| `parar` | Detiene el programa. | `Parar` |
| `finalizar [el programa]` | Detiene el programa. | `Finalizar el programa` |
| `salir del programa` | Detiene el programa. | `Salir del programa` |

### Listas

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `crear la lista {variable}` | Crea una lista vacía. | `Crear la lista notas` |
| `crear la lista {variable} con {valor}, {valor}, ...` | Crea una lista con elementos iniciales. | `Crear la lista notas con 5, 7, 9` |
| `crear una lista vacía llamada {variable}` | Otra forma de crear una lista vacía. | `Crear una lista vacía llamada pila` |
| `declarar la lista {variable}` | Igual que Crear la lista. | `Declarar la lista datos` |
| `agregar {valor} a {variable}` | Agrega un valor al final de la lista. | `Agregar 5 a notas` |
| `añadir {valor} a {variable}` | Igual que Agregar. | `Añadir 5 a notas` |
| `agregar {valor} al final de la lista {variable}` | Agrega un valor al final de la lista. | `Agregar x al final de la lista notas` |
| `insertar {valor} en {variable}` | Igual que Agregar. | `Insertar 3 en notas` |
| `quitar el elemento {indice} de {variable}` | Quita un elemento de la lista (1 = primero). | `Quitar el elemento 2 de notas` |
| `eliminar el elemento {indice} de {variable}` | Igual que Quitar. | `Eliminar el elemento i de notas` |
| `borrar el elemento {indice} de {variable}` | Igual que Quitar. | `Borrar el elemento 1 de notas` |
| `quitar el último elemento de {variable}` | Quita el último elemento de la lista. | `Quitar el último elemento de notas` |
| `quitar el primer elemento de {variable}` | Quita el primer elemento de la lista. | `Quitar el primer elemento de notas` |
| `invertir la lista {variable}` | Invierte el orden de los elementos de la lista (el último pasa a ser el primero). | `Invertir la lista notas` |
| `invertir el orden de la lista {variable}` | Igual que Invertir la lista. | `Invertir el orden de la lista notas` |
| `poner en el elemento {indice} de {variable} el valor {valor}` | Cambia el valor de un elemento de la lista. | `Poner en el elemento 2 de notas el valor 8` |
| `cambiar el elemento {indice} de {variable} por {valor}` | Igual que la anterior. | `Cambiar el elemento 1 de notas por 9` |
| `asignar al elemento {indice} de {variable} el valor {valor}` | Igual que la anterior. | `Asignar al elemento 1 de notas el valor 4` |
| `{variable}[{indice}] = {valor}` | Cambia un elemento usando corchetes. | `notas[1] = 5` |
| `elemento {indice} de {lista}` | Obtiene un elemento de la lista (1 = primero). | `Mostrar elemento 1 de notas` |
| `primer elemento de {lista}` | Obtiene el primer elemento. | `Mostrar primer elemento de notas` |
| `último elemento de {lista}` | Obtiene el último elemento. | `Mostrar último elemento de notas` |
| `cantidad de elementos de {lista}` | Cantidad de elementos de la lista. | `Mostrar cantidad de elementos de notas` |

### Funciones

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `definir función {nombre}:{bloque}` | Define una función sin parámetros. | `Definir función saludar:` |
| `definir función {nombre} que recibe {variable}, {variable}:{bloque}` | Define una función con parámetros. | `Definir función sumar que recibe a, b:` |
| `definir función {nombre}({variable}, ...):{bloque}` | Define una función con paréntesis. | `Definir función doble(x):` |
| `crear función {nombre} que recibe {variable} y {variable}:{bloque}` | Igual que Definir función. | `Crear función area que recibe base y altura:` |
| `función {nombre}({variable}):{bloque}` | Forma corta de definir una función. | `Función cubo(x):` |
| `devolver {valor}` | Termina la función y entrega un valor. | `Devolver x * 2` |
| `retornar {valor}` | Igual que Devolver. | `Retornar resultado` |
| `devolver` | Termina la función sin entregar valor. | `Devolver` |
| `llamar a {nombre}` | Ejecuta una función. | `Llamar a saludar` |
| `llamar a {nombre} con {valor}, {valor}` | Ejecuta una función con argumentos. | `Llamar a sumar con 3, 4` |
| `llamar a {nombre} con {valor}, {valor} y guardar el resultado en {variable}` | Ejecuta una función y guarda lo que devuelve. | `Llamar a sumar con 3, 4 y guardar el resultado en r` |
| `llamar a {nombre} con {valor} guardando el resultado en {variable}` | Igual que la anterior. | `Llamar a doble con 5 guardando el resultado en d` |
| `invocar a {nombre}` | Igual que Llamar. | `Invocar a saludar` |
| `ejecutar {nombre}` | Igual que Llamar. | `Ejecutar saludar` |
| `resultado de {nombre} con {valor}, {valor}` | Usa lo que devuelve una función dentro de una expresión. | `Poner r en resultado de doble con 5` |
| `{nombre}({valor}, {valor})` | Llamada a una función dentro de una expresión. | `Poner r en doble(5)` |

### Otros

| Frase | Qué hace | Ejemplo |
|---|---|---|
| `algoritmo: {título}` | Título opcional del programa (primera línea). | `Algoritmo: promedio de notas` |
| `{frase} // {comentario}` | Todo lo que va después de // se ignora. | `Mostrar "hola" // saludo` |

<!--/CATALOGO-->

Reglas generales que se aplican a todo el catálogo: una instrucción por línea, el punto final es opcional, y las mayúsculas y las tildes no importan.

## 13.1 Más formas de decir lo mismo

La tabla de arriba recoge **una forma** de cada frase, la que se usa en los ejemplos. Pero Alglen entiende varias variantes más, para que escribas como te salga con naturalidad. Todas las que siguen están comprobadas con el programa real.

| Puedes escribir | Equivale a |
|---|---|
| `Para cada nota en notas:` | Recorrer la lista `notas` poniendo cada elemento en `nota` |
| `Si x es mayor que 1 y menor que 10, mostrar "dentro".` | Una condición con **sujeto omitido**: el segundo `menor que 10` se entiende como `x es menor que 10` |
| `resto(17, 5)` y `17 mod 5` | El resto de dividir 17 entre 5 (da `2`) |
| `potencia(2, 10)` y `2 elevado a 10` | 2 elevado a 10 (da `1024`) |
| `len("hola")` y `largo(...)` | La longitud de un texto o de una lista (en el ejemplo, `4`) |
| `primer elemento de notas`, `último elemento de notas` | Los extremos de una lista |
| `cantidad de elementos de notas` | La longitud de la lista |
| `elevado al cuadrado`, `parte entera de` | Operaciones habituales con nombre propio |
| `Repetir 2 veces, mostrar "hola".` | Una instrucción corta en una sola línea |
| `Para i desde 1 hasta 10 con paso 4:` | Un `Para` que avanza de 4 en 4 (1, 5, 9) |
| `Para i desde 10 hasta 1 bajando:` | Un `Para` que cuenta hacia atrás |
| `notas[1] = 10.` | Cambiar el elemento 1 de la lista |
| `Aumentar x en 2.` y `Duplicar x.` | Sumar 2 a `x` y multiplicar `x` por 2 |
| `7 entre 2`, `7 más 2`, `7 menos 2`, `7 por 2` | Las cuatro operaciones con palabras |
| `Mientras que x > 100 hacer:` | Un `Mientras` con palabras de relleno |
| `x es positivo`, `x no es igual a 3`, `x está entre 1 y 5` | Condiciones con palabras |

Dos detalles más sobre cómo se escribe:

- **Comillas tipográficas.** Las comillas curvas de los procesadores de texto (“así”) valen igual que las rectas (`"así"`), de modo que pegar un texto desde un documento no estropea nada.
- **Mayúsculas y tildes.** Dan igual: `MOSTRAR "a"` y `mostrar "a"` son la misma frase, y `Según` se puede escribir `segun`. Los nombres de variables tampoco distinguen mayúsculas (`año` y `AÑO` son la misma variable).

<!--entrada: -->
```alg
Crear la lista notas con 7, 9, 3.
Para cada nota en notas:
    Mostrar nota.
Mostrar resto(17, 5), potencia(2, 10), largo("hola").
```

```text
7
9
3
2 1024 4
```

## 13.2 Lo que no existe

Alglen no tiene instrucciones para saltarse el flujo desde dentro de un bucle. En particular, **`Salir del bucle` no existe**. Si lo escribes, el programa no lo ejecuta: lo marca como error con este mensaje:

```text
«Salir del bucle» todavía no existe en Alglen. Usa una condición en «Mientras» o «Repetir … Hasta que».
```

Para terminar un bucle, haz que su condición deje de cumplirse. Para acabar el programa entero, usa `Terminar.` (el capítulo 14 lo explica con un ejemplo).

---

# Capítulo 14. Errores comunes

Equivocarse es parte de programar; todo el mundo lo hace. Alglen intenta que cada error te diga **en qué línea ocurre, qué ha pasado y cómo arreglarlo**. Los mensajes que verás en este capítulo están **copiados tal cual** de lo que escribe el programa.

Los ejemplos con errores llevan en su primera línea el comentario `// INCORRECTO`. Si los copias en el editor, verás exactamente el mensaje que se muestra debajo. Los números de línea del mensaje cuentan ese comentario como línea 1.

## 14.1 Los tres tipos de aviso

1. **Errores al escribir.** Alglen analiza el texto antes de ejecutarlo. Si una línea no se entiende, no ejecuta nada: subraya la línea en rojo, pone un punto rojo junto a su número y escribe en la consola, en rojo, `Línea N:` seguido del motivo. Si encuentra en el catálogo una frase parecida, añade debajo `¿Quisiste decir: «…»?`. Al final dice `No se puede ejecutar: corrige los errores marcados en el editor.`
2. **Avisos.** Son problemas menos graves (un bloque vacío, una función que no existe...). Salen en la consola en color ámbar, también como `Línea N:`, pero **no impiden ejecutar**.
3. **Errores al ejecutar.** El algoritmo se entiende, pero a mitad de camino pasa algo imposible (dividir entre cero, usar una variable que no existe...). La ejecución se detiene, la consola escribe en rojo `Error en la línea N:` y el motivo, la línea queda marcada en el editor y la barra de estado dice `Error durante la ejecución`.

La **sugerencia** (`¿Quisiste decir...?`) es la frase del catálogo que más se parece a la tuya. Es un *ejemplo* de cómo se escribe algo parecido, no tu línea corregida: sirve de pista, no hay que copiarla tal cual.

## 14.2 Errores al escribir (antes de ejecutar)

### Frase no entendida

```alg
// INCORRECTO: "Mostar" tiene una errata
Mostar "hola".
```

```text
Línea 2: No entiendo la frase: «Mostar "hola"»
    ¿Quisiste decir: «Mostrar "Hola mundo"»?
No se puede ejecutar: corrige los errores marcados en el editor.
```

Alglen no ha encontrado ninguna frase con ese aspecto y te lo dice, con la sugerencia más parecida. **Cómo arreglarlo:** casi siempre es una errata. Mira la sugerencia o busca la frase en el catálogo (capítulo 13, o el menú **Ayuda > Frases disponibles**). Si lo que querías hacer no tiene frase, descomponlo en pasos más simples.

### Bloque sin cerrar o con mala sangría

```alg
// INCORRECTO: falta el ":" y las líneas del bloque no tienen sangría
Si edad es mayor que 17 entonces
Mostrar "Adulto".
```

```text
Línea 2: Esta frase abre un bloque, pero falta «:» al final de la línea.
    ¿Quisiste decir: «Si x es mayor que 10, mostrar x»?
No se puede ejecutar: corrige los errores marcados en el editor.
```

**Cómo arreglarlo:** el `Si ... entonces` necesita **dos puntos** al final y las líneas de su bloque deben ir **con sangría** (4 espacios o Tab):

```alg
Poner edad en 20.
Si edad es mayor que 17 entonces:
    Mostrar "Adulto".
```

Un detalle: Alglen es tolerante con los dos puntos si la línea siguiente sí tiene sangría (entiende que abres un bloque), pero conviene escribirlos siempre. El error aparece cuando faltan los dos puntos **y** no hay sangría. Y si pones los dos puntos pero te olvidas de la sangría, no hay error, sino un **aviso** (el bloque queda vacío y la línea de abajo se ejecuta siempre):

```alg
// INCORRECTO: los dos puntos están, pero falta la sangría
Poner edad en 10.
Si edad es mayor que 17 entonces:
Mostrar "Adulto".
```

```text
Línea 3: El bloque «Si» está vacío: escribe debajo, con sangría, lo que se debe hacer.
```

Otro aviso de sangría es `Esta línea tiene más sangría de la necesaria: no hay ningún bloque arriba que la use.`, que sale cuando sangras una línea sin que haya ningún bloque encima.

### Comillas sin cerrar

```alg
// INCORRECTO: falta cerrar las comillas
Mostrar "Hola.
```

```text
Línea 2: Falta cerrar las comillas del texto.
    ¿Quisiste decir: «Mostrar "Hola mundo"»?
No se puede ejecutar: corrige los errores marcados en el editor.
```

**Cómo arreglarlo:** todo texto abre y cierra con comillas dobles: `Mostrar "Hola".`

### Un `Si no` huérfano

```alg
// INCORRECTO: este "Si no" no tiene un "Si" justo encima
Poner a en 1.
Mostrar a.
Si no, mostrar "x".
```

```text
Línea 4: Hay un «Si no» sin un «Si» justo antes. Debe ir debajo de un «Si …» y con la misma sangría.
    ¿Quisiste decir: «Si no, mostrar "Reprobado"»?
No se puede ejecutar: corrige los errores marcados en el editor.
```

Un `Si no` debe ir justo después de un `Si` (o `Si no, si`) **al mismo nivel de sangría**. Si queda separado por otras instrucciones, no sabe a qué decisión pertenece.

### Una frase a medias

Cuando empiezas una frase conocida pero te falta una pieza, el mensaje te dice cuál. Estos son algunos de los más habituales:

| Lo que escribes | Mensaje |
|---|---|
| `Para i en 1 hasta 5:` | `En «Para» falta «desde». Ejemplo: Para i desde 1 hasta 10:` |
| `Repetir 3:` | `En «Repetir» falta la palabra «veces». Ejemplo: Repetir 3 veces:` |
| `Repetir:` sin `Hasta que` | `Falta «Hasta que …» para cerrar este «Repetir:». Va después del bloque, con la misma sangría que «Repetir:».` |
| `Hasta que x > 3.` suelto | `«Hasta que» solo se usa al final de un bloque «Repetir:», con la misma sangría que «Repetir:».` |
| `Mostrar.` | `Falta lo que se quiere mostrar.` |
| `Mostrar (2 + 3.` | `Falta cerrar el paréntesis.` |
| `Poner x en.` | `Falta un valor o una expresión.` |
| `Poner nota 1 en 5.` | `En «Poner» falta «en» y el valor. Ejemplo: Poner suma en 0` |
| `Quitar el elemento 1 notas.` | `Falta «de» y el nombre de la lista. Ejemplo: Quitar el elemento 2 de notas` |
| `Llamar a.` | `Falta el nombre de la función. Ejemplo: Llamar a saludar` |
| `Mostrar 5 $ 3.` | `Carácter no reconocido: $.` |
| `Definir función f que recibe a, a:` | `El parámetro «a» está repetido.` |

### Salir del bucle no existe

```alg
// INCORRECTO: no existe "Salir del bucle"
Mientras verdadero:
    Salir del bucle.
```

```text
Línea 3: «Salir del bucle» todavía no existe en Alglen. Usa una condición en «Mientras» o «Repetir … Hasta que».
    ¿Quisiste decir: «Salir del programa»?
Línea 2: El bloque «Mientras» está vacío: escribe debajo, con sangría, lo que se debe hacer.
No se puede ejecutar: corrige los errores marcados en el editor.
```

(El aviso del bloque vacío aparece porque la única línea del cuerpo es la que da error.)

**Cómo arreglarlo:** haz que la condición del bucle deje de cumplirse (`Mientras n es mayor que 0:`), usa `Repetir ... Hasta que`, o, si quieres acabar el programa entero, `Terminar.`

### La expresión es demasiado larga

Una sola línea admite como máximo **300 operadores** (sumas, restas, comparaciones, `y`, `o`...). Si una sola línea llega a 301 operadores, Alglen lo dice así:

```text
Línea 2: La expresión es demasiado larga. Divídela en varios pasos con variables intermedias.
```

**Cómo arreglarlo:** reparte la cuenta en varias líneas con variables intermedias:

```alg
Poner a en 1.
Poner b en 2.
Poner c en 3.
Calcular parcial1 como a + b + c.
Calcular parcial2 como a * b * c.
Calcular total como parcial1 + parcial2.
Mostrar total.
```

```text
12
```

Es muy raro llegar a ese límite escribiendo a mano; sale sobre todo con textos generados por otros programas.

### Demasiados «Si no, si»

Se admiten **300** `Si no, si` encadenados. El 301 da este error:

```text
Línea 604: Hay demasiados «Si no, si» encadenados. Usa «Según» para elegir entre muchos casos.
```

**Cómo arreglarlo:** cuando comparas **una misma variable** con muchos valores, usa `Según` (capítulo 6). Es más corto y más claro.

### Avisos que no impiden ejecutar

| Aviso | Qué significa |
|---|---|
| `El bloque «Si» está vacío: escribe debajo, con sangría, lo que se debe hacer.` | Pusiste `Si ...:` (o `Mientras`, `Para`...) pero no hay nada con sangría debajo. |
| `La función «suma» no está definida en este programa.` | Llamas a una función que no has definido (o con otro nombre). Al ejecutar, fallará (ver más abajo). |
| `El nombre 'len' coincide con una función predefinida; elige otro` | Ver la sección siguiente. |
| `Esta línea tiene más sangría de la necesaria: no hay ningún bloque arriba que la use.` | Una línea sangrada sin bloque. |
| `El «Según» no tiene casos: escribe debajo «Si es VALOR:» con sangría.` | Un `Según` sin ningún caso debajo. |

### Una función con el nombre de una predefinida

```alg
// INCORRECTO: "potencia" y "largo" ya existen como funciones predefinidas
Definir función potencia que recibe base, exponente:
    Devolver 99.

Mostrar potencia(2, 3).
```

```text
Línea 2: El nombre 'potencia' coincide con una función predefinida; elige otro
```

Es un **aviso**: el algoritmo se ejecuta, pero **no hace lo que crees**. Los nombres `len`, `largo`, `tamaño`, `resto` y `potencia` se reconocen siempre como las operaciones incorporadas (longitud, resto y potencia), así que `potencia(2, 3)` calcula 2 elevado a 3 y muestra `8`, no `99`: tu función **nunca se ejecuta**. Algo parecido pasa con `raíz`, `abs`, `redondear`, `entero`, `aleatorio`, `texto`, `número` y `mayúsculas`: se reconocen como predefinidas y el aviso te pide que cambies el nombre para evitar confusiones.

**Cómo arreglarlo:** elige otro nombre, por ejemplo `potencia_entera` o `mi_potencia`.

## 14.3 Errores al ejecutar

En el IDE, estos errores salen en la consola con el formato `Error en la línea N: mensaje`. La línea queda marcada en el editor y en el diagrama.

### La variable no tiene valor

```alg
// INCORRECTO: "total" nunca recibió un valor
Poner suma en 0.
Para i desde 1 hasta 3:
    Sumar i a total.
```

```text
Error en la línea 4: La variable 'total' no tiene valor todavía
```

**Cómo arreglarlo:** la variable `total` no existe porque no se le dio valor antes. Casi siempre es un nombre mal escrito (`total` en vez de `suma`) o falta una línea como `Poner total en 0.` **antes** del bucle.

### División entre cero

```alg
// INCORRECTO: el divisor vale 0
Poner n en 0.
Calcular inverso como 1 / n.
```

```text
Error en la línea 3: No se puede dividir entre cero
```

El resto también tiene su propio mensaje: `No se puede calcular el resto de una división entre cero`.

**Cómo arreglarlo:** comprueba antes que el divisor no sea cero:

```alg
Poner n en 0.
Si n es distinto de 0 entonces:
    Calcular inverso como 1 / n.
    Mostrar inverso.
Si no:
    Mostrar "No se puede dividir entre cero".
```

```text
No se puede dividir entre cero
```

### Raíz de un número negativo

```alg
// INCORRECTO: no hay raíz cuadrada de un número negativo
Calcular r como raíz de -4.
```

```text
Error en la línea 2: No se puede calcular la raíz de un número negativo (-4)
```

**Cómo arreglarlo:** comprueba que el número no es negativo, o usa el valor absoluto si es lo que querías: `raíz de valor absoluto de n`.

### Posición fuera de la lista

```alg
// INCORRECTO: la lista tiene 3 elementos y se pide el 4
Crear la lista datos con 5, 6, 7.
Mostrar elemento 4 de datos.
```

```text
Error en la línea 3: El elemento 4 no existe: la lista 'datos' tiene 3 elementos
```

Otros mensajes de la misma familia, según el caso: `El elemento 1 no existe: la lista 'datos' está vacía`, `Los elementos se cuentan desde 1; el índice 0 no es válido en la lista 'datos'` y `El índice debe ser un número entero, no 1.5`.

**Cómo arreglarlo:** las posiciones van de 1 a `longitud de` la lista. Revisa los límites del `Para` (lo más habitual es pasarse por uno: `hasta longitud de datos + 1`) y recuerda que en Alglen se empieza en 1, no en 0.

### Bucle infinito

```alg
// INCORRECTO: n nunca cambia, así que la condición siempre es verdadera
Poner n en 10.
Mientras n es mayor que 0:
    Mostrar n.
```

Aquí `n` nunca cambia y el bucle no acaba. Alglen cuenta los pasos y, al pasar de **un millón**, se detiene:

```text
Error en la línea 4: Parece un bucle infinito (más de 1000000 pasos)
```

La línea que indica es la que estaba ejecutando cuando se acabó la paciencia (aquí, el `Mostrar` del cuerpo), no necesariamente la del fallo: **el fallo está en lo que *no* cambia** (aquí, falta modificar `n`). Mientras llegaba al millón, la consola se habrá llenado de `10`.

**Cómo arreglarlo:** asegúrate de que algo dentro del bucle cambia la condición. Aquí falta `Disminuir n.`:

```alg
Poner n en 3.
Mientras n es mayor que 0:
    Mostrar n.
    Disminuir n.
```

```text
3
2
1
```

También puedes pulsar **Detener** (Mayús+F5) si ves que no acaba. Con **F10** descubrirás enseguida qué variable no cambia.

### Recursión demasiado profunda

```alg
// INCORRECTO: la función se llama a sí misma sin caso base
Definir función contar que recibe n:
    Devolver contar(n + 1).

Mostrar contar(1).
```

La función se llama a sí misma sin parar. Cada llamada queda "en espera", y al llegar a **1000** llamadas anidadas se detiene:

```text
Error en la línea 3: Recursión demasiado profunda (más de 1000 llamadas anidadas a 'contar')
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

```text
3
2
1
```

### Mezclar texto y números

```alg
// INCORRECTO: un texto no se puede multiplicar
Poner a en "hola".
Calcular b como a * 2.
```

```text
Error en la línea 3: Se esperaba un número pero se encontró el texto "hola"
```

El caso más traicionero es el de un texto que **parece** un número, porque va entre comillas:

```alg
// INCORRECTO: "5" entre comillas es un texto, no un número
Poner a en "5".
Calcular b como a * 2.
```

```text
Error en la línea 3: Se esperaba un número pero se encontró el texto "5" (usa numero(...) para convertirlo)
```

También ocurre cuando el usuario responde algo que no es un número a un `Pedir` y luego se hacen cuentas con ello. Los datos que el usuario escribe y que parecen números (`12`, `3.5`) se guardan ya como números; el resto, como texto.

**Cómo arreglarlo:** convierte el texto con `número(...)`, que da un número si el texto lo contiene:

```alg
Poner a en "5".
Calcular b como número(a) * 2.
Mostrar b.
```

```text
10
```

Si el texto no contiene un número (`número("abc")`), Alglen dice `No puedo convertir el texto "abc" en un número`. Y al contrario, `texto(5)` convierte un número en texto. Ojo: el operador `+` sí admite mezclar: `"n=" + 3` da el texto `n=3` (el texto "se lo come" todo). Para pegar textos es más claro usar `unido con`.

### Se acabaron los datos

```alg
// INCORRECTO: pide dos datos
Pedir al usuario "Edad:" y guardarla en edad.
Pedir al usuario "Nombre:" y guardarlo en nombre.
Mostrar nombre, edad.
```

Si el programa se ejecuta con datos preparados de antemano y se queda sin ellos (por ejemplo, con un solo dato `15`), se detiene al pedir el segundo:

```text
Error en la línea 3: No hay más datos para leer
```

En el IDE normal esto casi no ocurre, porque la consola se queda esperando a que escribas cada respuesta. Si lo ves, cuenta cuántos `Pedir` se ejecutan realmente y cuántos datos hay.

### La función no existe o recibe otros datos

| Mensaje | Causa |
|---|---|
| `La función 'suma' no existe` | Llamas a una función que no definiste (el aviso `La función «suma» no está definida en este programa.` ya te lo decía antes de ejecutar). |
| `La función 'f' espera 2 valores pero recibió 1` | Llamas a la función con un número de datos distinto al de sus parámetros. |
| `La función 'g' no devolvió ningún valor, pero se esperaba un resultado` | Usas el resultado de una función (`Poner r en g(1)`) que nunca ejecuta un `Devolver`. |

### Otros errores de uso

| Mensaje | Causa |
|---|---|
| `No se pueden comparar el texto "a" y el número 1: deben ser dos números o dos textos` | Comparas con `>` o `<` un texto con un número. (`es igual a` sí admite cualquier mezcla: simplemente da falso.) |
| `Se esperaba un valor verdadero o falso pero se encontró el número 5` | Una condición (`Si 5`, `Mientras n`) que no es una pregunta de sí o no. |
| `'n' no es una lista, es el número 5` | `Agregar 1 a n` cuando `n` no es una lista. |
| `No se puede elevar cero a una potencia negativa` | `0 elevado a -1`. |
| `No se puede elevar un número negativo a una potencia con decimales` | `(-8) elevado a 0.5`. |
| `El resultado es demasiado grande o no es un número válido` | `10 elevado a 400`: se sale del rango de los números. |
| `El paso del bucle 'Para' no puede ser cero (nunca terminaría)` | `Para i desde 1 hasta 5 de 0 en 0`. |
| `En aleatorio el primer límite no puede ser mayor que el segundo` | `aleatorio(5, 1)`. |

### Se llenó la memoria: textos y listas demasiado grandes

Alglen pone **topes** para que un algoritmo descontrolado no bloquee tu ordenador. Si un texto o una lista crece demasiado, se detiene con uno de estos mensajes:

```alg
// INCORRECTO: el texto se duplica en cada vuelta
Poner t en "x".
Repetir 25 veces:
    Poner t en t unido con t.
```

```text
Error en la línea 4: El texto resultante es demasiado largo (más de 10 000 000 caracteres)
```

```alg
// INCORRECTO: la lista se duplica en cada vuelta
Crear la lista l con 1.
Repetir 30 veces:
    Poner l en l + l.
```

```text
Error en la línea 4: La lista es demasiado grande (más de 1 000 000 elementos)
```

```alg
// INCORRECTO: listas dentro de listas dentro de listas...
Crear la lista l.
Repetir 200 veces:
    Crear la lista m con l.
    Poner l en m.
```

```text
Error en la línea 4: Las listas están anidadas a demasiada profundidad (máximo 100 niveles)
```

Los topes son: **10 000 000 de caracteres** por texto, **1 000 000 de elementos** por lista, **100 niveles** de listas dentro de listas, y **5 000 000 de valores** en total dentro de una lista (con sus listas interiores), que da el mensaje `Las listas contienen demasiados valores en total (más de 5 000 000)`.

Si aun así el ordenador se queda sin memoria, Alglen lo detecta y escribe `Memoria insuficiente: el algoritmo usa demasiados datos (textos o listas demasiado grandes)`. (Este último mensaje no se ha podido provocar en las pruebas sin saturar el ordenador, pero es el que escribe el programa.)

**Cómo arreglarlo:** casi siempre es un bucle que hace crecer algo sin control (como una variable que se pega a sí misma). Revisa qué crece dentro del bucle y cuántas vueltas da.

Y un último tope de la ventana: si un algoritmo escribe más de 200 000 líneas, la consola se detiene con `(salida truncada: demasiadas lineas)` para no colgarse.

## 14.4 El error que no avisa: el resultado incorrecto

Lo más difícil no son los errores que Alglen detecta, sino los algoritmos que **funcionan pero dan un resultado equivocado**. Ejemplos:

- Un bucle que se queda **uno corto** (`hasta 4` en vez de `hasta 5`).
- Olvidar poner un acumulador a 0 al principio **cuando se reutiliza**.
- Escribir `es mayor que` donde iba `es mayor o igual que`.

La cura es el **paso a paso** (capítulo 11) y probar siempre con **datos pequeños de los que ya conoces el resultado**.

## 14.5 Lista rápida de comprobación

1. ¿Terminan los bloques con `:` y tienen sangría?
2. ¿Todas las variables tienen valor antes de usarse?
3. ¿Cambia algo dentro del bucle para que algún día termine?
4. ¿Hay un caso base en la función recursiva?
5. ¿Empiezan las listas en 1, no en 0?
6. ¿Están todos los textos entre comillas?
7. ¿Los números que vienen de un texto se han convertido con `número(...)`?
8. ¿Ninguna de tus funciones se llama `len`, `largo`, `resto`, `potencia`, `raíz`...?

## 14.6 Ahora tú

Este algoritmo debería mostrar los números del 1 al 3, pero se queda colgado. ¿Por qué? Arréglalo.

```alg
// INCORRECTO: el algoritmo se queda colgado
Poner i en 1.
Mientras i es menor o igual que 3:
    Mostrar i.
```

```text
Error en la línea 4: Parece un bucle infinito (más de 1000000 pasos)
```

**Solución:** falta `Incrementar i.` dentro del bucle, así que `i` vale siempre 1 y Alglen acaba con `Parece un bucle infinito (más de 1000000 pasos)`.

```alg
Poner i en 1.
Mientras i es menor o igual que 3:
    Mostrar i.
    Incrementar i.
```

```text
1
2
3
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

# Apéndice A. Novedades de la versión 0.1

Esta es la primera versión pública de Alglen. Esto es lo que incluye, para que sepas con qué cuentas:

**El lenguaje**

- Frases en español natural: **153 plantillas** de frases repartidas en 8 categorías (entrada y salida, variables, operaciones, decisiones, bucles, listas, funciones y otros), con muchas variantes de escritura (capítulo 13).
- Tipos: números, textos, lógicos (verdadero y falso) y listas, incluso listas dentro de listas.
- Decisiones `Si`, `Si no, si`, `Si no` y `Según`; bucles `Mientras`, `Para`, `Para cada`, `Repetir N veces` y `Repetir ... Hasta que`; funciones propias con recursión.
- Mensajes de error en español, con la línea, la causa y, cuando es posible, la sugerencia `¿Quisiste decir...?`.
- Topes de seguridad: 1 000 000 de pasos, 1000 llamadas anidadas, 10 000 000 de caracteres por texto y 1 000 000 de elementos por lista.

**El programa**

- Un solo archivo, `alglen.exe`, que no se instala y no necesita nada más (capítulo 1). Se puede asociar a los archivos `.alg` para abrirlos con doble clic.
- Editor con números de línea, errores subrayados en rojo, sangría automática y autocompletado con **Ctrl+Espacio**.
- Diagrama de flujo que se dibuja solo mientras escribes, con zoom y arrastre, y que se puede guardar como PNG o SVG (capítulo 10).
- Ejecución normal (F5) y **paso a paso** (F10) con tabla de variables que marca lo que cambia (capítulo 11).
- Se puede abrir un archivo `.alg` arrastrándolo y soltándolo sobre la ventana de Alglen (capítulo 1).
- Exportación a **C++ y Python** (capítulo 12).
- Ventana de **Frases disponibles** con buscador, tema oscuro y manual integrado con **F1**.

**Lo que todavía no tiene**

Estas cosas no están en la versión 0.1 (capítulo 2, "Limitaciones conocidas"): buscar y reemplazar, varios archivos abiertos en pestañas, resaltado de la línea actual al ejecutar con F5 (solo con F10), un diagrama que se pueda editar con el ratón, y exportar a SVG todos los diagramas de las funciones.

---

# Apéndice B. Novedades de la versión 0.2

**Versión 0.2.** Esta versión resuelve tres de las limitaciones de la 0.1 (las del apartado "Lo que todavía no tiene" del apéndice anterior):

- **Buscar y reemplazar** en el editor (capítulo 2, apartado "Buscar y reemplazar"): **Ctrl+F** para buscar, **F3** y **Mayús+F3** para ir a la coincidencia siguiente y anterior, **Ctrl+H** para reemplazar. Un cuadro flotante con las casillas "Coincidir mayúsculas" y "Palabra completa", los botones Anterior, Siguiente, Reemplazar y Reemplazar todo, y una etiqueta con el número de coincidencias. La búsqueda sin distinguir mayúsculas entiende las tildes y la eñe (`ñ` = `Ñ`, `á` = `Á`), y **Reemplazar todo se deshace con un solo Ctrl+Z**. El menú **Editar** tiene las cuatro entradas nuevas con sus atajos.
- **Línea actual también con F5** (capítulos 2, 10 y 11): mientras el algoritmo corre con F5, la línea que se ejecuta se marca en el editor y su figura en el diagrama, sin congelar la ventana ni ralentizar el programa; al terminar o detener, la marca se quita. Si el programa espera un dato, la marca queda en la línea que lo pide.
- **Exportar SVG con todos los diagramas** (capítulo 10, apartado "Exportar SVG con funciones"): si el algoritmo tiene funciones, **Diagrama > Exportar como SVG...** ofrece guardar también el diagrama de cada una, en archivos aparte con el nombre `principal_funcion.svg`.

**Lo que sigue sin tener.** Varios archivos abiertos en pestañas, un diagrama que se pueda editar o seleccionar con el ratón, y recordar la disposición de los paneles al cerrar (capítulo 2, "Limitaciones conocidas").

---

# Apéndice C. Novedades de la versión 0.3

**Versión 0.3.** Esta versión resuelve la limitación más pedida de la 0.2: **varios archivos abiertos a la vez, en pestañas** (capítulo 2, apartado 2.9).

- **Una pestaña por algoritmo**, en una fila encima del editor. Cada una conserva su propio texto, selección, posición y **historial de deshacer**. El título es el nombre del archivo (`Sin título`, `Sin título 2`... si es nuevo) y lleva un punto si hay cambios sin guardar; al dejar el ratón encima se ve la ruta completa.
- **Atajos nuevos:** **Ctrl+N** nueva pestaña, **Ctrl+O** abre en pestaña nueva, **Ctrl+W** cierra la pestaña activa, **Ctrl+Tab** y **Ctrl+Mayús+Tab** pasan a la siguiente y a la anterior (con vuelta) y **Ctrl+1** a **Ctrl+9** van a la pestaña elegida. El menú **Archivo** gana **Cerrar pestaña** y **Cerrar todas las pestañas**, y el menú **Ver**, **Pestaña siguiente** y **Pestaña anterior**.
- **Abrir sin duplicar:** si el archivo ya está abierto, solo se cambia a su pestaña; si la pestaña actual es un `Sin título` vacío y sin modificar, se reutiliza.
- **Cerrar sin perder nada:** al cerrar una pestaña, todas las pestañas o la ventana, Alglen pregunta Guardar / No guardar / Cancelar por **cada** pestaña con cambios; Cancelar lo detiene todo. Cerrar la última pestaña deja un `Sin título` vacío.
- **Cierre cómodo:** botón **x** en cada pestaña, clic con el **botón central**, y menú con el botón derecho (Cerrar, Cerrar las demás, Cerrar todas, Copiar ruta). Las pestañas se pueden **reordenar arrastrándolas** y, si no caben, la fila se desplaza con flechas o con la rueda del ratón.
- **Todo actúa sobre la pestaña activa:** analizar, diagrama, consola, variables, ejecutar y paso a paso, buscar y reemplazar, exportar a C++, Python, PNG y SVG. **Al cambiar de pestaña se detiene cualquier ejecución en curso** (la barra de estado lo avisa), se limpian la consola y la tabla de variables y se vuelve a dibujar el diagrama del nuevo documento.
- **Arrastrar varios archivos:** cada uno se abre en su pestaña (antes solo se abría el primero). Lo mismo si se indican varios archivos al lanzar `alglen.exe` desde la línea de comandos.

**Lo que sigue sin tener.** Un diagrama que se pueda editar o seleccionar con el ratón, recordar la disposición de los paneles al cerrar y recordar qué pestañas estaban abiertas la última vez (capítulo 2, "Limitaciones conocidas").

---

# Apéndice D. Novedades de la versión 0.4

**Versión 0.4: editar el texto desde el diagrama.** Esta versión resuelve la limitación que arrastraban las anteriores: un diagrama que solo se podía mirar. Ahora puedes **seleccionar figuras y modificar el algoritmo desde el diagrama** (capítulo 10, apartado 10.8). El principio no cambia: **el texto sigue siendo la única fuente de verdad**; cada acción en el diagrama es un cambio en el texto del editor de la pestaña activa, y el diagrama se vuelve a dibujar a partir de él.

- **Seleccionar figuras.** Un clic izquierdo en una figura la rodea con un **contorno azul grueso** (en todas las figuras de su línea) y selecciona esa línea en el editor, llevándola a la vista. Clic en un espacio vacío, en una flecha, en `Inicio`, `Fin` o en un conector, o **Esc**, quitan la selección. Arrastrar sigue desplazando el diagrama. El cursor del editor marca además, con un contorno tenue, la figura de su línea.
- **Editar la frase** con **F2**, **Intro**, doble clic o el menú contextual. Un cuadro con tu frase original; al aceptar se **valida con el analizador** y, si hay error, muestra el mensaje y la sugerencia `¿Quisiste decir...?` y ofrece **Aplicar de todos modos**.
- **Menú contextual** (clic derecho): **Editar frase...**, **Insertar antes / después / dentro**, **Mover arriba**, **Mover abajo**, **Eliminar** y **Copiar frase**. Los submenús de insertar listan las plantillas del catálogo por categoría, con su descripción y su ejemplo; la sentencia nueva se inserta con la sangría correcta, queda seleccionada y se abre **Editar frase** para completarla. Las plantillas que abren bloque se insertan con una línea hija de relleno.
- **Insertar desde una flecha:** clic derecho en una flecha ofrece **Insertar aquí** en los sitios donde tiene sentido (después de una sentencia simple, antes de la primera figura de una sentencia, dentro o después de un bucle...).
- **Eliminar con Supr**, con el bloque entero si la figura es una cabecera (y confirmación si borra más de una línea); **mover** sentencias con su bloque como una unidad, y **copiar la frase** al portapapeles.
- **Un solo paso de deshacer.** Cada acción se aplica como una única operación: **Ctrl+Z** la revierte entera y **Ctrl+Y** la rehace; el documento queda marcado como modificado.
- **Atajos nuevos:** **F2** (editar), **Supr** (eliminar la sentencia seleccionada), **Intro** (editar) y **Esc** (deseleccionar), además del doble clic y el clic derecho en el diagrama.
- **Funciona** con zoom, con el diagrama desplazado, con el tema claro y el oscuro, y en cualquier pestaña (al cambiar de pestaña se limpia la selección).
- **Por dentro.** La edición del texto la hace un módulo propio del motor, probado de forma independiente (68 pruebas del motor, que incluyen 43 ejemplos movidos, insertados y eliminados), y la autoprueba de la interfaz gana la sección 21, con unas 90 comprobaciones (275 en total). Tolera finales de línea CRLF y LF, tabuladores, BOM, última línea sin salto final y sangrías de 2 o 4 espacios.

Un ejemplo rápido de lo que se puede hacer sin escribir una sola tecla en el editor: con este algoritmo,

```alg
Poner n en 1.
Mientras n <= 3:
    Mostrar n.
    Poner n en n + 1.
```

clic derecho sobre el rombo del `Mientras` > **Insertar dentro > Decisiones** abre un `Si ...:` con su línea hija como primera sentencia del bucle, y **Editar frase** te deja completarlo.

**Una sola ventana al abrir archivos.** Un cambio pequeño de comodidad que llegó después: cuando Alglen ya está abierto y haces doble clic en un `.alg` en el Explorador (o ejecutas `alglen.exe archivo.alg`), el archivo se abre como pestaña en la ventana existente en lugar de lanzar otra. Sin archivos, o con un cuadro de diálogo abierto, se abre una ventana nueva como antes.

**Lo que sigue sin tener.** Arrastrar figuras para reordenarlas, seleccionar varias figuras a la vez, un portapapeles de sentencias completas (solo se copia la frase), figura propia para los casos de un `Según` y para `Definir función` (se editan desde el texto), insertar `Si no` salvo después de un `Si` abierto, y que un comentario escrito justo encima de una sentencia viaje con ella al moverla. Siguen pendientes también recordar la disposición de los paneles y las pestañas abiertas al cerrar (capítulo 2, "Limitaciones conocidas").

---

# Apéndice E. Novedades de la versión 0.5

**Versión 0.5: Alglen recuerda tus pestañas.** Hasta la 0.4, cerrar el programa significaba perder la lista de lo que tenías abierto. Ahora todo vuelve a su sitio al arrancar (capítulo 2, apartado 2.10).

- **Recordar las pestañas.** Se guardan en el orden de la barra, con la pestaña activa, la posición del cursor y el desplazamiento de cada una. También se recuerdan la **disposición de los paneles**, el **tamaño y la posición de la ventana** (y si estaba maximizada) y el **tema oscuro**.
- **Sin perder texto.** Los `Sin título` con texto sin guardar se guardan en un borrador y vuelven como pestañas **modificadas**; al cerrar la ventana ya no se pregunta por ellos. Un archivo de sesión estropeado, vacío o de una versión futura se ignora sin error, y los borradores se recuperan igualmente.
- **Silencioso y a prueba de cierres bruscos.** El estado se escribe al cerrar la ventana, poco después de abrir, cerrar o reordenar pestañas y cada 30 segundos si algo cambió. La escritura es *atómica* (primero a un archivo temporal y luego se renombra), así que un apagón nunca deja el archivo a medias.
- **Archivos que faltan.** Los que ya no existen se omiten sin cuadros de error y la barra de estado cuenta cuántos faltan (`No se encontraron N archivos de la sesión anterior`). Una unidad de red caída no retrasa el arranque.
- **Con archivos en la línea de comandos.** Se restauran las pestañas anteriores y los archivos indicados se añaden y quedan activos. Con varias ventanas, solo la primera restaura y guarda.
- **Reabrir pestaña cerrada** (**Archivo > Reabrir pestaña cerrada**, **Ctrl+Mayús+T**): hasta 10 pestañas con archivo, con el cursor donde estaban.
- **Recordar pestañas al salir** (menú **Ver**): casilla activada por defecto. Desactivada, se borra la sesión y todo vuelve a funcionar como en la 0.4.
- **Dónde:** `%APPDATA%\Alglen\sesion.txt`, `ajustes.txt` y la carpeta `borradores\`; nunca en el registro.
- **Archivos grandes.** Los textos de más de unos 48 000 caracteres ya no se colorean por sintaxis (el coloreado de un archivo de 1 MB tardaba más de un minuto); siguen funcionando el editor, el diagrama y los errores subrayados.
- **Por dentro.** La interfaz gana el módulo `sesion` (formato y archivos) y la autoprueba de la interfaz gana la sección 22, con unas 70 comprobaciones (unas 350 en total), todas con una carpeta temporal para no tocar jamás la sesión real del usuario.

**Lo que sigue sin tener.** Arrastrar figuras para reordenarlas, seleccionar varias figuras a la vez, un portapapeles de sentencias completas, figura propia para los casos de un `Según` y para `Definir función`, insertar `Si no` salvo después de un `Si` abierto, recordar los cambios sin guardar de las pestañas **con archivo** tras un cierre brusco (solo se recuerdan los `Sin título`), y elegir varios archivos a la vez en el cuadro Abrir (se pueden arrastrar a la ventana). (El tema oscuro cubre toda la ventana desde la 0.6: ver el Apéndice F.)

---

# Apéndice F. Novedades de la versión 0.6

**Versión 0.6: tema oscuro completo.** Hasta la 0.5 el tema oscuro solo cambiaba el editor, la consola, las variables y el diagrama; el menú, la barra de botones, la barra de estado y la barra de título seguían claros y la mezcla se veía mal. Ahora todo cambia a la vez (capítulo 2, apartado 2.8).

- **Barra de título, menús y barras oscuros.** La barra de título de Windows, la barra de menús, los desplegables y los menús contextuales, la barra de botones (con resalte al pasar el ratón, al pulsar y desactivados) y la barra de estado usan una paleta coherente con texto legible (contraste mínimo 4,5 : 1).
- **Todo lo demás.** Tabla de variables con cabecera oscura, barras de desplazamiento oscuras, lista de autocompletado, globos de ayuda de las pestañas, bordes y separadores.
- **Diálogos con el tema.** Buscar y reemplazar, Editar frase, Acerca de, Frases disponibles, la ventana de código exportado y las preguntas de guardar y de aviso se ven oscuros y se actualizan si cambias de tema con ellos abiertos.
- **Cambio inmediato y sin parpadeos.** **Ver > Tema oscuro** reaplica todo sin reiniciar; al arrancar con el tema oscuro guardado no aparece nada claro. El teclado de los menús (Alt+letra, flechas, letras subrayadas) sigue igual.
- **Seguir el tema de Windows.** La primera vez, si no elegiste nunca un tema, Alglen usa el de Windows (solo lo lee). Después manda tu elección.
- **Diagrama.** La figura en ejecución se resalta en ámbar y la exportación a PNG/SVG sigue saliendo con la paleta clara.
- **Por dentro.** Módulos nuevos `tema_win`, `tema_menu` y `tema_cuadro` en la interfaz; la autoprueba comprueba colores de píxeles clave, el contraste del texto, el cambio claro-oscuro-claro y los cuadros propios (unas 480 comprobaciones en total) y guarda capturas de todo.

**Lo que sigue sin tener.** Los cuadros Abrir y Guardar como del sistema siguen claros (Windows no permite pintarlos), y el menú contextual nativo del editor depende de la versión de Windows. Con el tema claro, los avisos siguen siendo los cuadros del sistema.

---

# Apéndice G. Novedades de la versión 0.7

**Versión 0.7: invertir listas, flechas de entrada y salida y un Ctrl+Espacio más útil.**

- **Invertir una lista.** Nueva frase en el capítulo de listas: `Invertir la lista notas` (también `Invertir el orden de la lista notas` o simplemente `Invertir notas`). El último elemento pasa a ser el primero, y así sucesivamente. Una lista de un solo elemento o vacía se queda igual. En el diagrama sale como un rectángulo `Invertir la lista notas`, y al exportar a C++ y a Python se convierte en `std::reverse` y `.reverse()`.
- **Flechas de entrada y salida de datos.** Las figuras de entrada y salida (paralelogramos) llevan una **flecha azul en la esquina superior derecha**: apuntando **hacia dentro** en `Leer` (entra un dato que se guarda en una variable) y apuntando **hacia fuera** en `Mostrar` (el dato se muestra). También aparecen en PNG y SVG.
- **Ctrl+Espacio.** Si lo que has escrito no coincide con el principio de ninguna frase, la ayuda busca por **palabras sueltas** (por ejemplo `lista invertir`). Si tampoco hay coincidencias, muestra **todas** las frases en lugar de solo pitar.

---

# Apéndice H. Novedades de la versión 0.8

**Versión 0.8: no perder ediciones.** Hasta la 0.7, si Alglen se cerraba de golpe (corte de luz, cierre forzado, cierre de sesión de Windows), solo se salvaban los `Sin título`; lo que habías cambiado en un archivo con nombre, sin guardar, se perdía. Ahora no (capítulo 2, apartado 2.10).

- **Cambios sin guardar de archivos, a salvo.** El texto de las pestañas con archivo y cambios se guarda en un borrador a los 1,5 segundos de cada cambio y cada 30 segundos. Tu archivo real **no se toca** hasta que tú lo guardas. Al reabrir Alglen, la pestaña vuelve con **tu texto, marcada como modificada (`•`) y con su archivo original**, así que **Ctrl+S** lo guarda donde estaba.
- **Si el archivo cambió en el disco**, se restaura igualmente tu texto y la barra de estado lo avisa. **Si el archivo desapareció**, la pestaña conserva su nombre y tu texto pero sin ruta: **Guardar** pide **Guardar como**. Nunca se pierde nada.
- **Los borradores no se acumulan.** Se borran al guardar la pestaña, al cerrarla a propósito (incluido **No guardar**) o cuando deja de tener cambios, y los huérfanos se limpian al arrancar.
- **Al cerrar la ventana** con *Recordar pestañas* activado todo sigue como antes (no pregunta por los `Sin título` con texto; sí por las pestañas con archivo y cambios); con la casilla desactivada se conserva la pregunta de guardar, y no se guarda ningún borrador.
- **Abrir varios archivos a la vez.** **Archivo > Abrir** (Ctrl+O) deja seleccionar **varios archivos** con Ctrl+clic o Mayús+clic: cada uno se abre en su pestaña y queda activo el último. Con un solo archivo funciona como siempre.
- **Por dentro.** La sesión gana la clave `modificada=` y los borradores `archivo_<código>.alg` (el código es una huella de la ruta del archivo); la autoprueba de la interfaz añade unas 55 comprobaciones nuevas (sección 22), siempre con una carpeta temporal para no tocar jamás la sesión real.

**Lo que sigue sin tener.** Una ventana secundaria (no la primera) no guarda borradores; Alglen no compara versiones ni mezcla tu texto con el del disco: al guardar, la tuya reemplaza a la del disco.

---

# Apéndice I. Novedades de la versión 0.9

**Versión 0.9: operaciones en palabras y una lista de sugerencias nueva.**

- **Aritmética básica en palabras** (apartado 5.1). `suma de A y B`, `resta de A y B`, `producto de A y B` y `cociente de A entre B` valen como cualquier expresión (`Mostrar la suma de 3 y 4`, `Calcular c como cociente de 20 entre 4`). `+ - * /`, `más`, `menos`, `por`, `entre` y los verbos `Sumar`, `Restar`, `Multiplicar` y `Dividir` siguen igual. Se exportan a C++ y Python como la operación normal.
- **Lista de sugerencias rediseñada** (**Ctrl+Espacio**). Cada fila muestra la frase con los colores del editor y su categoría; la explicación de la elegida aparece al pie, con las teclas. Funciona en tema claro y oscuro.
- **Dos arreglos del editor.** Al recolorear, el texto ya no se desplaza hacia un lado escondiendo lo que acabas de escribir; y si pulsas Ctrl+Espacio al final de una línea que ya se entiende, lo que elijas se escribe **debajo** en vez de sustituirla.

---

# Glosario

**Acumulador.** Variable que va guardando un total vuelta tras vuelta en un bucle (una suma, un producto...).

**Algoritmo.** Lista ordenada y precisa de pasos para resolver un problema.

**Argumento.** El dato concreto que se entrega a una función al llamarla (`potencia_de con 2, 10`: los argumentos son 2 y 10).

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

**Menú contextual.** Menú que aparece al hacer clic con el botón derecho sobre algo; en el diagrama ofrece editar, insertar, mover, eliminar y copiar la frase de una figura (apartado 10.8).

**Parámetro.** Variable de una función que recibe un dato cuando la llaman.

**Recursión.** Técnica en la que una función se llama a sí misma con un problema más pequeño.

**Resto.** Lo que sobra al dividir (el resto de 17 entre 5 es 2).

**Salida.** Lo que el algoritmo muestra al usuario.

**Sangría.** Espacios (o Tab) al principio de una línea que indican a qué bloque pertenece.

**Selección (de una figura).** Clic en una figura del diagrama para marcarla con un contorno azul grueso; permite editar, mover o eliminar la sentencia correspondiente (apartado 10.8).

**Subproceso.** Figura del diagrama que representa la llamada a una función.

**Tipo.** Clase de dato que guarda una variable: número, texto, lógico o lista.

**Variable.** Cajita con nombre donde se guarda un dato que puede cambiar.
