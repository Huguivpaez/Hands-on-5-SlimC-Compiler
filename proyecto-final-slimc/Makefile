CC = gcc
FLEX = flex
BISON = bison
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2

.PHONY: all regenerate test clean
all: slimc

slimc: parser.tab.c parser.tab.h lex.yy.c tabla_simbolos.c tabla_simbolos.h
	$(CC) $(CFLAGS) parser.tab.c lex.yy.c tabla_simbolos.c -o $@

# Los generados se incluyen: compilar no exige Flex/Bison instalados.
# Ejecutar este objetivo siempre despues de editar lexer.l o parser.y.
regenerate:
	$(BISON) -Wall -Wcounterexamples -d -o parser.tab.c parser.y
	$(FLEX) -o lex.yy.c lexer.l

test: slimc
	python3 tests/run_tests.py --exe ./slimc

clean:
	rm -f slimc slimc.exe
