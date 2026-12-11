# Diseño: IDE de algoritmos en lenguaje natural + diagramas de flujo (C++)

Fecha: 2026-12-11 · Estado: aprobado (nombre: Alglen)

## 1. Intención y por qué
Herramienta personal de estudio (uso inicial: solo el autor; crecerá después). Permite escribir algoritmos en **español natural controlado**, ejecutarlos paso a paso, ver su **diagrama de flujo** generado automáticamente y leer un **manual** que enseña a usarlo con ejemplos. Inspirada en PSeInt, pero con frases normales en vez de palabras clave rígidas.

## 2. Objetivos / no-objetivos / anti-objetivos
**Objetivos**
- Editor con resaltado, autocompletado de frases, numeración de líneas y errores subrayados.
- Intérprete con ejecución normal y paso a paso, tabla de variables en vivo, consola de entrada/salida.
- Diagrama de flujo generado desde el texto, resaltando el paso en ejecución; exportable a PNG y SVG.
- Exportar el algoritmo a C++ y Python.
- Manual completo en español (Markdown + HTML) con ejemplos y catálogo de frases; ayuda F1 dentro del IDE.
- Carpeta de ejemplos (≥ 25 algoritmos graduados: básico → arreglos, funciones, búsqueda, ordenamiento, recursión).

**No-objetivos (por ahora)**: multiplataforma, edición del diagrama arrastrando figuras (diagrama → texto), comprensión de texto libre arbitrario, depurador con puntos de ruptura avanzados, instalador MSI.

**Anti-objetivos**: que acepte frases ambiguas y ejecute algo distinto de lo que el usuario quiso; errores crípticos; un diagrama que no corresponda al código.

## 3. Restricciones
- C++17, Windows 11. No hay compilador instalado: se instalará MinGW-w64 (winget/MSYS2) **previa confirmación del usuario**.
- Sin dependencias externas: interfaz con Win32 + GDI+ (única librería: las del sistema). Un solo `.exe`.
- Idioma de UI, mensajes y manual: español. UTF-8 internamente (tildes y ñ).

## 4. Enfoques considerados
| Opción | Pros | Contras |
|---|---|---|
| **A. Win32 + GDI+ (elegida)** | Cero dependencias, compila y se prueba aquí, un `.exe` | Más código de UI manual, solo Windows |
| B. Qt 6 | IDE muy completo, multiplataforma | Instalación de GB, enlace complejo |
| C. Dear ImGui + OpenGL | Ligera, diagramas interactivos | Editor pobre, tildes/fuentes difíciles |

Elegida A por el usuario (aceptada la recomendación). El motor queda separado de la UI para poder migrar a Qt después.

## 5. Arquitectura
```
motor/  (C++17 portable, sin Windows.h)
  lexer      → tokens por línea, sangría
  parser     → frases → AST (tabla de plantillas + sinónimos)
  semantica  → tipos, variables declaradas, avisos
  interprete → ejecución, pasos, entrada/salida por interfaz abstracta
  diagrama   → AST → grafo de figuras → diseño (layout)
  exportar   → C++, Python, SVG
ui/  (Win32 + GDI+)
  editor, panel diagrama, consola, variables, ayuda
pruebas/   ejecutable de pruebas del motor (sin ventana)
ejemplos/  *.alg
manual/    manual.md, manual.html (+ imágenes de diagramas)
```

## 6. Lenguaje (lenguaje natural controlado)
- Una frase por línea; terminan en punto (opcional). Sangría (4 espacios o tab) define bloques.
- Comentarios: `// ...` o frases entre paréntesis.
- Tipos: número (entero/decimal), texto, lógico (verdadero/falso), listas.
- Frases (cada una con sinónimos): entrada (Pedir/Leer/Preguntar…), salida (Mostrar/Escribir/Imprimir…), asignación (Poner X en V / Guardar / Calcular X como …), aritmética (Sumar, Restar, Multiplicar, Dividir, resto, potencia, raíz…), condicional (Si … entonces / Si no / Si no, si), bucles (Repetir N veces / desde-hasta / Mientras / Repetir hasta que), selección (Según), listas (Crear lista, Agregar, Quitar, longitud, elemento i), funciones (Definir función … recibe … devuelve; Llamar / Usar), recursión.
- Comparaciones naturales: "es mayor que", "es igual a", "no es menor o igual que", "está entre", "es múltiplo de"…
- Texto no reconocido → error con número de línea, la frase y la **sugerencia más parecida** (distancia de edición) + enlace al catálogo.
- El catálogo completo de plantillas vive en una sola tabla de datos que alimenta parser, autocompletado, manual y exportadores (fuente única).

## 7. Diagrama de flujo
Símbolos estándar: inicio/fin (óvalo), proceso (rectángulo), entrada/salida (paralelogramo), decisión (rombo), conector, subproceso (función). Layout vertical por bloques estructurados (Si/bucles) con flechas ortogonales; zoom y desplazamiento; resalta la figura en ejecución; exporta PNG (GDI+) y SVG (texto).

## 8. Interfaz
Barra de menús y herramientas (Nuevo, Abrir, Guardar, Ejecutar, Paso, Detener, Exportar), editor a la izquierda, diagrama a la derecha, abajo consola + variables, barra de estado. Atajos: F5 ejecutar, F10 paso, F1 ayuda. Tema claro/oscuro.

## 9. Pruebas y criterio de "hecho"
- Ejecutable de pruebas del motor: parseo de cada plantilla, ejecución de todos los ejemplos con salida esperada, errores y sugerencias, exportadores.
- Compila sin warnings con `-Wall -Wextra`; el IDE abre, ejecuta un ejemplo y muestra su diagrama (verificado con capturas).
- Manual cubre cada frase del catálogo con ≥ 1 ejemplo ejecutable y verificado por las pruebas.

## 10. Manual
Capítulos: 1 Instalación y primer algoritmo · 2 Recorrido del IDE · 3 Variables y tipos · 4 Entrada/salida · 5 Operaciones · 6 Decisiones · 7 Bucles · 8 Listas · 9 Funciones y recursión · 10 Diagramas de flujo · 11 Ejecución paso a paso y depuración · 12 Exportar a C++/Python · 13 Catálogo de frases · 14 Errores comunes · 15 Ejercicios resueltos · Glosario. Tono natural, cada tema con ejemplo.

## 11. Plan de trabajo con agentes (según CLAUDE.md)
Tras aprobar: plan de implementación; luego agentes en paralelo con archivos disjuntos: (1) motor lexer/parser/intérprete, (2) diagrama + exportadores, (3) manual y ejemplos, (4) UI Win32 — integrando y revisando al final.

## 12. Decisiones mías (a revisar)
Nombre provisional "Alglen"; extensión `.alg`; 4 espacios de sangría; lista de sinónimos inicial amplia pero ampliable; sin base de datos ni red.
