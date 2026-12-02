#ifndef TABLA_SIMBOLOS_H
#define TABLA_SIMBOLOS_H

#include <stdio.h>

typedef enum { T_ERROR, T_INT, T_DOUBLE, T_STRING } Type;
typedef enum {
    N_INCLUDE, N_MACRO, N_DECL, N_FUNCTION, N_PARAM, N_BLOCK,
    N_ASSIGN, N_CALL, N_RETURN, N_IF, N_WHILE, N_BINARY, N_UNARY,
    N_ID, N_LITERAL, N_EMPTY
} Kind;

/* El AST conserva las lineas del archivo y permite separar las tres fases. */
typedef struct Node {
    Kind kind;
    Type type;
    char *text;
    int line, constant;
    struct Node *a, *b, *c, *next;
} Node;

extern int lexical_errors, syntax_errors, semantic_errors;
extern Node *program_root;

char *copy_text(const char *text);
Node *node(Kind kind, int line, const char *text, Node *a, Node *b, Node *c);
Node *append(Node *list, Node *item);
void free_tree(Node *root);
void lexical_error(int line, const char *format, ...);
void analyze_program(Node *root);
void print_symbols(void);
void free_symbols(void);

#endif
