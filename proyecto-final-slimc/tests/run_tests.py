"""Pruebas de caja negra; solo se necesita Python 3 y el ejecutable SlimC."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--exe", default=str(ROOT / ("slimc.exe" if os.name == "nt" else "slimc")))
options = parser.parse_args()
EXE = str(Path(options.exe).resolve())
passed = 0

if not Path(EXE).is_file():
    parser.exit(2,
        f"No se encontro el ejecutable SlimC:\n{EXE}\n\n"
        "Si abriste este script desde el ZIP, primero usa 'Extraer todo' y abre\n"
        "la carpeta proyecto-final-slimc extraida en VS Code. El archivo slimc.exe\n"
        "debe quedar junto a correcto.c y README.md, fuera de la carpeta tests.\n"
        "Si descargaste solo los fuentes, compila con build.ps1 (Windows) o make.\n"
        "Tambien puedes indicar la ruta del ejecutable con --exe.\n")

for filename in ("correcto.c", "errores_semanticos.c", "errores.c", "extendido.c"):
    if not (ROOT / filename).is_file():
        parser.exit(2,
            f"No se encontro el archivo de prueba: {ROOT / filename}\n"
            "Extrae TODO el ZIP y ejecuta tests/run_tests.py desde la carpeta extraida.\n")


def run(path):
    result = subprocess.run([EXE, str(path)], capture_output=True, text=True,
                            encoding="utf-8", errors="replace", timeout=5)
    assert result.returncode in (0, 1), (result.returncode, result.stderr)
    output = result.stdout
    counts = tuple(int(re.search(r"Errores " + category + r": (\d+)", output).group(1))
                   for category in ("lexicos", "sintacticos", "semanticos"))
    assert "TABLA DE SIMBOLOS" in output
    assert f"TOTAL: {sum(counts)}" in output
    assert output.rstrip().endswith("ACCEPT" if sum(counts) == 0 else "REJECT")
    assert result.returncode == int(sum(counts) != 0)
    return counts, output


def check(name, expected, source=None, file=None, contains=()):
    global passed
    if file:
        counts, output = run(ROOT / file)
    else:
        with tempfile.TemporaryDirectory(prefix="slimc-test-", dir=ROOT / "tests") as folder:
            path = Path(folder) / "entrada.c"
            path.write_bytes(source.encode("utf-8"))
            counts, output = run(path)
    assert counts == expected, f"{name}: esperado {expected}, obtenido {counts}\n{output}"
    for text in contains:
        assert text in output, f"{name}: falta {text!r}\n{output}"
    passed += 1
    print(f"OK {passed:02d} {name}: {counts}")
    return output


def main(source):
    return "int main() {\n" + source + "\nreturn 0;\n}\n"


correct = check("programa obligatorio valido", (0, 0, 0), file="correcto.c")
semantic = check("siete errores del PDF", (0, 0, 7), file="errores_semanticos.c", contains=(
    "linea 3: macro 'LIMITE'", "linea 22:", "linea 23:", "linea 24:",
    "linea 25:", "linea 27:", "linea 31:"))
mixed = check("recuperacion y tres fases", (1, 2, 8), file="errores.c",
              contains=("linea 35:", "linea 36:", "linea 37:", "linea 38: variable 'noExiste'"))
extended = check("operadores y directivas intercaladas", (0, 0, 0), file="extendido.c")
check("asignacion a macro", (0, 0, 1), source="#define X 1\n" + main("X = 2;"), contains=("constante 'X'",))
check("asignacion a const local", (0, 0, 1), source=main("const int a = 2; a = 3;"))
check("redeclaracion local", (0, 0, 1), source=main("int a; int a;"))
check("parametro y bloque externo comparten ambito", (0, 0, 1),
      source="int f(int a) { int a; return 0; }\n" + main(""))
check("parametros duplicados", (0, 0, 1), source="int f(int a, int a) { return a; }\n" + main(""))
check("bloque deja de ser visible", (0, 0, 1), source=main("{ int x=1; } int y=x;"))
check("variables de otra funcion invisibles", (0, 0, 1),
      source="int f() { int privado=1; return privado; }\n" + main("int a=privado;"))
check("sombreado y restauracion de ambitos", (0, 0, 0),
      source=main("int a=1; { double a=2.0; } a=2;"))
check("int a double permitido", (0, 0, 0), source="double f(double x) { return 1; }\n" + main("double a=1; a=f(1);"))
check("double a int en inicializacion", (0, 0, 1), source=main("int a=1.5;"))
check("double a int en asignacion", (0, 0, 1), source=main("int a=1; a=2.5;"))
check("tipo de retorno", (0, 0, 1), source="int f() { return 1.5; }\n" + main(""), contains=("retorno incompatible",))
check("tipo de argumento", (0, 0, 1), source="int f(int a) { return a; }\n" + main("f(2.5);"))
check("demasiados argumentos", (0, 0, 1), source="int f(int a) { return a; }\n" + main("f(1,2);"))
check("funcion inexistente y argumento invisible", (0, 0, 2), source=main("f(x);"))
check("variable llamada como funcion", (0, 0, 1), source=main("int a=1; a();"))
check("funcion usada como variable", (0, 0, 1), source="int f(){return 1;}\n" + main("int a=f;"))
check("recursion y referencia adelantada", (0, 0, 0),
      source="int f(int a){if(a>0){return f(a-1);}return g();}\nint g(){return 0;}\n" + main("f(2);"))
check("condiciones numericas", (0, 0, 0), source=main("double x=2.0; if(x){x=1;} while(x){x=0;}"))
check("cadenas en condiciones rechazadas", (0, 0, 2), source=main('if("x"){} while("y"){}'))
check("identificadores invisibles en condiciones", (0, 0, 2), source=main("if(x>0){} while(y<1){}"),
      contains=("condicion 'if'", "condicion 'while'"))
check("operadores numericos rechazan cadenas", (0, 0, 2), source=main('int x="x"+1; int y=!"y";'))
check("relaciones y logica producen int", (0, 0, 0),
      source=main("int x=(1.0<2.0)+(1.0>=2.0)+(1.0==2.0)+(1.0!=2.0)+(1.0<=2.0)+(2.0>1.0); int y=!2.0 || 1.0 && 2.0;"))
check("division conserva tipo double", (0, 0, 1), source=main("int x=3/2.0;"))
check("comentarios y conteo CRLF", (0, 0, 1),
      source="// linea 1\r\n/* linea 2\r\nlinea 3 */\r\nint main(){\r\nint x=noExiste;\r\nreturn 0;\r\n}\r\n",
      contains=("linea 5:",))
check("comentario sin cierre", (1, 0, 0), source=main("")+"/* sin cerrar", contains=("comentario multilinea sin cerrar",))
check("cadena sin cierre y recuperacion", (1, 1, 1), source=main('int x="sin cerrar\n; int y=noExiste;'))
check("literal numerico mal formado", (1, 1, 0), source=main("int x=123abc;"))
check("varios errores sintacticos recuperables", (0, 3, 1), source=main("int a=; int b=; x=; int c=fantasma;"))
check("recuperacion en llave de cierre", (0, 1, 1),
      source=main("if(1){ int a = } int b=noExiste;"))
check("main obligatorio", (0, 0, 1), source="int f(){return 0;}\n")
check("firma de main", (0, 0, 1), source="double main(int a){return a;}\n")
check("main duplicado", (0, 0, 1), source=main("")+main(""))
check("printf exige stdio", (0, 0, 1), source=main('printf("x");'))
check("printf requiere formato", (0, 0, 2), source="#include <stdio.h>\n"+main("printf(); printf(1);"))
check("constantes globales expresiones", (0, 0, 0), source="#define X 2\nconst int Y=X+3;\n"+main("int a=Y;"))
check("error en directiva recupera la siguiente", (0, 1, 1), source="#define F\n#define X 1\n"+main("X=2;"))
check("caracteres especiales en cadenas", (0, 0, 0), source='#include <stdio.h>\n'+main(r'printf("/* texto */ // comilla: \" barra: \\ \n");'))

# Evidencia reproducible de los casos principales, con los conteos completos.
evidence = ROOT / "evidencias"
evidence.mkdir(exist_ok=True)
for filename, output in (("correcto.txt", correct), ("errores_semanticos.txt", semantic),
                         ("errores.txt", mixed), ("extendido.txt", extended)):
    (evidence / filename).write_text(output, encoding="utf-8")
print(f"\nRESULTADO: {passed}/{passed} pruebas correctas.")
