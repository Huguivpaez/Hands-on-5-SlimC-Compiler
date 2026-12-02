# SlimC Analyzer

Proyecto final de un analizador para un subconjunto de C, construido con Flex,
Bison y C11. Implementa analisis lexico, sintactico y semantico; imprime la tabla
de simbolos y el resumen de errores. El resultado es `ACCEPT` o `REJECT`.

La guia `guia-explicacion-slimc.pdf` contiene la verificacion por requisito,
la explicacion de las tres fases, los comandos, resultados y un guion para
exponer el proyecto. La evidencia de la ultima revision esta en
`evidencias/verificacion-2026-12-02.txt`.

## Inicio rapido en Windows

Primero haz clic derecho en el ZIP y selecciona **Extraer todo**. En VS Code,
usa **Archivo > Abrir carpeta** para abrir `proyecto-final-slimc` dentro de la
carpeta extraida. No ejecutes `run_tests.py` directamente desde el ZIP: Windows
puede extraer solo ese archivo a una carpeta temporal y dejar fuera `slimc.exe`.

El paquete incluye `slimc.exe`, compilado y probado en Windows. Desde PowerShell,
abre esta carpeta y ejecuta:

```powershell
.\slimc.exe correcto.c
.\slimc.exe errores_semanticos.c
.\slimc.exe errores.c
.\slimc.exe extendido.c
```

Tambien acepta entrada estandar: `Get-Content correcto.c | .\slimc.exe`.
El analizador examina el codigo C; las llamadas como `printf` se validan, pero el
programa de entrada no se ejecuta. No genera codigo objeto.

Codigos de salida: `0` = aceptado, `1` = rechazado por errores,
`2` = problema de uso, lectura del archivo o memoria.

## Archivos de entrega

| Archivo | Funcion |
| --- | --- |
| `lexer.l` | Tokens, directivas, comentarios, literales y errores lexicos con linea. |
| `parser.y` | Gramatica, precedencia, AST y recuperacion `error` / `yyerrok`. |
| `tabla_simbolos.h` | Tipos de datos, nodos y API compartida. |
| `tabla_simbolos.c` | Ambitos, firmas, tipos, constantes, diagnosticos y tabla final. |
| `correcto.c` | Caso valido solicitado. |
| `errores.c` | Caso ampliado con errores lexicos, sintacticos y semanticos. |
| `errores_semanticos.c` | Ejemplo del PDF, con los siete errores y sus lineas originales. |
| `extendido.c` | Caso valido adicional que cubre todos los operadores y bloques. |
| `parser.tab.c`, `parser.tab.h`, `lex.yy.c` | Fuentes generadas para compilar sin instalar los generadores. |
| `Makefile`, `build.ps1` | Compilacion y regeneracion. |
| `tests/run_tests.py` | 42 pruebas automatizadas de caja negra. |
| `evidencias/` | Salidas reales de los cuatro casos principales y resumen de validacion. |

El PDF muestra un archivo de errores exclusivamente semanticos, aunque en los
entregables pide errores de las tres fases. Por ello, `errores_semanticos.c`
conserva ese ejemplo y `errores.c` agrega al final un caracter desconocido, dos
errores de sintaxis y otra variable no declarada. Los errores originales
mantienen sus numeros de linea.

## Compilar o modificar

Se necesita GCC compatible con C11. Flex/Bison solo son necesarios al cambiar
`lexer.l` o `parser.y`. Los archivos generados estan incluidos.

### Windows / PowerShell

Compilar los fuentes generados:

```powershell
.\build.ps1
```

Regenerar con WinFlexBison y compilar:

```powershell
.\build.ps1 -Regenerate
```

Si los generadores no estan en `PATH`, indicar sus rutas reales:

```powershell
.\build.ps1 -Regenerate -Bison 'C:\herramientas\win_bison.exe' -Flex 'C:\herramientas\win_flex.exe'
```

Tambien se puede compilar directamente:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 parser.tab.c lex.yy.c tabla_simbolos.c -o slimc.exe
```

### Linux / macOS

```sh
make
./slimc correcto.c
```

Al editar las especificaciones, regenerar explicitamente antes de compilar:

```sh
make regenerate
make
```

Comandos equivalentes sin Make:

```sh
bison -Wall -Wcounterexamples -d -o parser.tab.c parser.y
flex -o lex.yy.c lexer.l
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 parser.tab.c lex.yy.c tabla_simbolos.c -o slimc
```

La compilacion y ejecucion se verificaron en Windows; los comandos de Unix
se incluyen para reproducir el proyecto con las herramientas correspondientes.

## Ejecutar las pruebas

Python 3, sin dependencias adicionales:

```powershell
python tests/run_tests.py
```

En Unix:

```sh
python3 tests/run_tests.py --exe ./slimc
```

El ejecutor comprueba los codigos de salida, los tres contadores, el resultado
final y diagnosticos relevantes. Cada proceso tiene un limite de cinco segundos
para detectar bloqueos en la recuperacion. Al terminar actualiza las cuatro
evidencias de consola en `evidencias/`.

Resultados comprobados:

| Caso | Lexicos | Sintacticos | Semanticos | Resultado |
| --- | ---: | ---: | ---: | --- |
| `correcto.c` | 0 | 0 | 0 | ACCEPT |
| `errores_semanticos.c` | 0 | 0 | 7 | REJECT |
| `errores.c` | 1 | 2 | 8 | REJECT |
| `extendido.c` | 0 | 0 | 0 | ACCEPT |

En `errores_semanticos.c` se reportan:

| Linea | Diagnostico |
| ---: | --- |
| 3 | Redefinicion de la macro `LIMITE`. |
| 22 | Asignacion a la constante `BASE`. |
| 23 | `calcular` recibe un argumento y requiere dos. |
| 24 | `a` pertenece a otra funcion y no es visible. |
| 25 | El argumento 1 es `double` y se requiere `int`. |
| 27 | `noDeclarada` no existe en la condicion `if`. |
| 31 | `contador` no existe en la condicion `while`. |

En `errores.c`, los diagnosticos adicionales aparecen en las lineas 35 a 38.
El error semantico de la linea 38 confirma que se continuo despues de los dos
errores sintacticos anteriores.

## Diseno y reglas del lenguaje

1. Flex reconoce tokens y mantiene `yylineno`. Las directivas usan un estado
   que conserva el fin de linea. Los comentarios multilines usan otro estado y
   reportan su linea inicial si no se cierran.
2. Bison construye un arbol de sintaxis abstracta (AST) con ubicaciones. La
   precedencia es: `||`, `&&`, igualdad, relaciones, suma/resta, producto/division,
   unarios. Las condiciones de `if` y `while` requieren bloques `{ }`.
3. La fase semantica registra las firmas y recorre los cuerpos. Cada bloque
   crea un ambito enlazado a su padre. Los parametros y el bloque externo de su
   funcion comparten ambito. Al salir de un bloque sus variables dejan de ser
   visibles, aunque se conservan para imprimirlas en la tabla.
4. Cada simbolo registra nombre, categoria, tipo, ambito, aridad y bandera de
   constante. Se rechaza la redeclaracion en el mismo ambito y se permite
   sombreado en bloques internos.
5. `int` puede promoverse a `double`. Una conversion implicita de `double` a
   `int` se rechaza en inicializaciones, asignaciones, argumentos y retornos.
   Las operaciones aritmeticas conservan `double` si alguno de sus operandos
   es `double`; las comparaciones y operadores logicos producen `int`.
6. Las condiciones aceptan `int` o `double`. Las cadenas son un tipo auxiliar
   para macros y argumentos de `printf`; no son condiciones numericas.
7. Tanto `const` como `#define` son inmutables. Las constantes globales tienen
   inicializador y requieren expresiones constantes. Las macros admiten un
   literal entero, real o cadena; se registran como simbolos y no se expanden
   textualmente como en un preprocesador completo.
8. Las directivas `#include <archivo.h>`, `#define` y constantes globales pueden
   intercalarse antes de las funciones. `stdio.h` habilita `printf`, cuya firma
   es variadica y cuyo primer argumento debe ser cadena. Se aceptan otras
   inclusiones, pero no se importan sus funciones.
9. Se requiere exactamente una funcion `int main()` sin parametros. Las
   funciones permiten recursion y referencias adelantadas entre sus cuerpos.
10. La recuperacion sincroniza en `;`, `}` o fin de directiva. Los fragmentos
    sintacticamente invalidos se descartan; las sentencias conservadas siguen
    pasando por la fase semantica. Una estructura truncada al final del archivo
    puede impedir recuperar el resto de esa estructura.

El alcance es el subconjunto solicitado: no incluye punteros, arreglos,
estructuras, prototipos, `for`, `++`, `%`, asignaciones como expresion ni un
preprocesador completo. La estructura iterativa implementada es `while`.
Tampoco se evalua el flujo completo para exigir retorno en todas las rutas,
se detecta uso sin inicializar o se validan los especificadores internos del
formato de `printf`.

## Correspondencia con la actividad

| Apartado | Implementacion y evidencia |
| --- | --- |
| 5.1 Operadores relacionales y logicos | `lexer.l`, precedencia en `parser.y`, `extendido.c`. |
| 5.2 Comentarios de C | Estados del lexer; pruebas de CRLF y comentario sin cierre. |
| 5.3 Directivas y constantes | Tokens y estado `PP`; reglas de preambulo. |
| 6.1 Seccion inicial combinada | `preamble` y `global_item`; `extendido.c`. |
| 6.2 Selectivas | `condition_if`, `if` simple e `if-else` con bloques. |
| 6.3 Iterativas | `condition_while` y recorrido semantico de su bloque. |
| 6.4 Recuperacion | Producciones `error`, `yyerrok`; dos errores en `errores.c`. |
| 7.1 Proteccion de constantes | Bandera `constant` y validacion de asignaciones. |
| 7.2 Condiciones | Busqueda en ambitos y validacion de tipos numericos. |
| 7.3 Retornos | Compatibilidad con el tipo de la funcion actual. |
| 7.4 Tabla y resumen | `print_symbols()` y resumen final de las tres fases. |
| 8 Caso correcto | `correcto.c`, cero errores y `ACCEPT`. |
| 9 Caso con errores | Ejemplo original y version ampliada, con evidencias. |
| 10 Entregables | Carpeta `proyecto-final-slimc` con los fuentes requeridos. |

## Referencias de herramientas

- [WinFlexBison: repositorio y versiones oficiales](https://github.com/lexxmark/winflexbison/releases).
- [GNU Bison](https://www.gnu.org/software/bison/).
- [Flex](https://github.com/westes/flex).

Generado y validado con Bison 3.8.2, Flex 2.6.4 y GCC 6.3.0 en Windows.
Los archivos generados conservan los avisos de licencia de sus herramientas.
No se redistribuyen los ejecutables de Flex, Bison o GCC dentro del paquete.

## Subir al repositorio

Copiar esta carpeta completa dentro del repositorio del equipo, conservando el
nombre `proyecto-final-slimc`. El `.gitignore` excluye el ejecutable y temporales;
los fuentes, especificaciones, casos, pruebas y evidencias quedan listos para
versionarse. La subida a GitHub se realiza desde el repositorio del equipo.
