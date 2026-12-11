# Alglen

IDE para Windows, hecho en C++17, para escribir **algoritmos en español natural**, ejecutarlos paso a paso y ver su **diagrama de flujo**. Pensado para estudiar.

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

## Qué incluye
- Editor con resaltado, autocompletado de frases, numeración de líneas, errores marcados y buscar/reemplazar.
- Ejecución normal y paso a paso, con tabla de variables.
- Diagrama de flujo generado en vivo (zoom, exportar a PNG y SVG).
- Exportación del algoritmo a C++ y Python.
- Manual completo en español con ejemplos (`manual/manual.md`) y 43 ejemplos (`ejemplos/`).
- Un solo `.exe`, sin dependencias: solo Win32 y GDI+.

## Compilar
Necesitas MinGW-w64 (por ejemplo MSYS2 con `mingw-w64-ucrt-x86_64-gcc` y `make`).

```bash
export PATH="/c/msys64/ucrt64/bin:/c/msys64/usr/bin:$PATH"
mingw32-make pruebas   # pruebas del motor y de los ejemplos
mingw32-make alglen    # genera build/alglen.exe
```

## Estructura
- `motor/` — analizador, intérprete, diagramas y exportadores (C++ portable, sin Windows).
- `ui/` — interfaz Win32 + GDI+.
- `manual/`, `ejemplos/` — manual y ejemplos (`.alg` con su salida `.esperado`).
- `docs/` — diseño, plan y gramática del lenguaje (`docs/lenguaje.md`).
- `tools/` — generador del icono.

Versión actual: 0.4.

## Licencia
MIT (ver [LICENSE](LICENSE)).
