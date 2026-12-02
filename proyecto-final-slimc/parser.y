%{
#include <stdio.h>
#include <stdlib.h>
#include "tabla_simbolos.h"
extern FILE *yyin;
extern int yylineno;
int yylex(void);
int yylex_destroy(void);
void yyerror(const char *message);
Node *program_root = NULL;
%}

%code requires {
#include "tabla_simbolos.h"
}
%define parse.error detailed
%locations
%expect 0
%union { char *text; Type type; Node *node; }
%token INCLUDE DEFINE EOL INT DOUBLE CONST MAIN RETURN IF ELSE WHILE
%token EQ NE LE GE AND OR
%token <text> ID INTEGER REAL STRING HEADER
%type <text> function_name
%type <type> type
%type <node> program preamble global_item functions function params_opt params param
%type <node> block statements statement declaration initializer expr args_opt args literal
%type <node> condition_if condition_while
%destructor { free($$); } <text>
%destructor { free_tree($$); } <node>
%left OR
%left AND
%left EQ NE
%left '<' '>' LE GE
%left '+' '-'
%left '*' '/'
%precedence UNARY
%start program
%%
program: preamble functions { program_root = append($1, $2); $$ = NULL; };
preamble:
    %empty { $$ = NULL; }
  | preamble global_item { $$ = append($1, $2); }
  ;
global_item:
    INCLUDE HEADER EOL { $$ = node(N_INCLUDE, @1.first_line, $2, NULL,NULL,NULL); free($2); }
  | DEFINE ID literal EOL { $$ = node(N_MACRO,@2.first_line,$2,$3,NULL,NULL); free($2); }
  | CONST type ID '=' expr ';' {
        $$ = node(N_DECL,@3.first_line,$3,$5,NULL,NULL);
        $$->type=$2; $$->constant=1; free($3);
    }
  | error EOL { $$=NULL; yyerrok; }
  | error ';' { $$=NULL; yyerrok; }
  ;
functions:
    %empty { $$=NULL; }
  | functions function { $$=append($1,$2); }
  ;
function:
    type function_name '(' params_opt ')' block {
        $$=node(N_FUNCTION,@2.first_line,$2,$4,$6,NULL); $$->type=$1; free($2);
    }
  | type function_name '(' error ')' block { free($2); free_tree($6); $$=NULL; yyerrok; }
  ;
function_name: ID { $$=$1; } | MAIN { $$=copy_text("main"); };
type: INT { $$=T_INT; } | DOUBLE { $$=T_DOUBLE; };
params_opt: %empty { $$=NULL; } | params { $$=$1; };
params: param { $$=$1; } | params ',' param { $$=append($1,$3); };
param: type ID { $$=node(N_PARAM,@2.first_line,$2,NULL,NULL,NULL); $$->type=$1; free($2); };
block:
    '{' statements '}' { $$=node(N_BLOCK,@1.first_line,NULL,$2,NULL,NULL); }
  | '{' statements error '}' { $$=node(N_BLOCK,@1.first_line,NULL,$2,NULL,NULL); yyerrok; }
  ;
statements: %empty { $$=NULL; } | statements statement { $$=append($1,$2); };
statement:
    declaration ';' { $$=$1; }
  | ID '=' expr ';' { $$=node(N_ASSIGN,@1.first_line,$1,$3,NULL,NULL); free($1); }
  | expr ';' { $$=$1; }
  | RETURN expr ';' { $$=node(N_RETURN,@1.first_line,NULL,$2,NULL,NULL); }
  | condition_if block { $$=$1; $$->b=$2; }
  | condition_if block ELSE block { $$=$1; $$->b=$2; $$->c=$4; }
  | condition_while block { $$=$1; $$->b=$2; }
  | block { $$=$1; }
  | ';' { $$=node(N_EMPTY,@1.first_line,NULL,NULL,NULL,NULL); }
  | error ';' { $$=NULL; yyerrok; }
  ;
condition_if: IF '(' expr ')' { $$=node(N_IF,@1.first_line,NULL,$3,NULL,NULL); };
condition_while: WHILE '(' expr ')' { $$=node(N_WHILE,@1.first_line,NULL,$3,NULL,NULL); };
declaration:
    type ID initializer { $$=node(N_DECL,@2.first_line,$2,$3,NULL,NULL); $$->type=$1; free($2); }
  | CONST type ID '=' expr { $$=node(N_DECL,@3.first_line,$3,$5,NULL,NULL); $$->type=$2; $$->constant=1; free($3); }
  ;
initializer: %empty { $$=NULL; } | '=' expr { $$=$2; };
literal:
    INTEGER { $$=node(N_LITERAL,@1.first_line,$1,NULL,NULL,NULL); $$->type=T_INT; free($1); }
  | REAL { $$=node(N_LITERAL,@1.first_line,$1,NULL,NULL,NULL); $$->type=T_DOUBLE; free($1); }
  | STRING { $$=node(N_LITERAL,@1.first_line,$1,NULL,NULL,NULL); $$->type=T_STRING; free($1); }
  ;
expr:
    literal { $$=$1; }
  | ID { $$=node(N_ID,@1.first_line,$1,NULL,NULL,NULL); free($1); }
  | ID '(' args_opt ')' { $$=node(N_CALL,@1.first_line,$1,$3,NULL,NULL); free($1); }
  | MAIN '(' args_opt ')' { $$=node(N_CALL,@1.first_line,"main",$3,NULL,NULL); }
  | '(' expr ')' { $$=$2; }
  | expr '+' expr { $$=node(N_BINARY,@2.first_line,"+",$1,$3,NULL); }
  | expr '-' expr { $$=node(N_BINARY,@2.first_line,"-",$1,$3,NULL); }
  | expr '*' expr { $$=node(N_BINARY,@2.first_line,"*",$1,$3,NULL); }
  | expr '/' expr { $$=node(N_BINARY,@2.first_line,"/",$1,$3,NULL); }
  | expr EQ expr { $$=node(N_BINARY,@2.first_line,"==",$1,$3,NULL); }
  | expr NE expr { $$=node(N_BINARY,@2.first_line,"!=",$1,$3,NULL); }
  | expr '<' expr { $$=node(N_BINARY,@2.first_line,"<",$1,$3,NULL); }
  | expr '>' expr { $$=node(N_BINARY,@2.first_line,">",$1,$3,NULL); }
  | expr LE expr { $$=node(N_BINARY,@2.first_line,"<=",$1,$3,NULL); }
  | expr GE expr { $$=node(N_BINARY,@2.first_line,">=",$1,$3,NULL); }
  | expr AND expr { $$=node(N_BINARY,@2.first_line,"&&",$1,$3,NULL); }
  | expr OR expr { $$=node(N_BINARY,@2.first_line,"||",$1,$3,NULL); }
  | '!' expr %prec UNARY { $$=node(N_UNARY,@1.first_line,"!",$2,NULL,NULL); }
  | '-' expr %prec UNARY { $$=node(N_UNARY,@1.first_line,"-",$2,NULL,NULL); }
  | '+' expr %prec UNARY { $$=node(N_UNARY,@1.first_line,"+",$2,NULL,NULL); }
  ;
args_opt: %empty { $$=NULL; } | args { $$=$1; };
args: expr { $$=$1; } | args ',' expr { $$=append($1,$3); };
%%
void yyerror(const char *message) {
    ++syntax_errors;
    printf("Error sintactico en linea %d: estructura no valida (%s).\n", yylloc.first_line, message);
}

int main(int argc, char **argv) {
    int status;
    if (argc > 2) { fprintf(stderr,"Uso: %s [archivo.c]\n",argv[0]); return 2; }
    if (argc == 2) {
        yyin=fopen(argv[1],"r");
        if (!yyin) { perror(argv[1]); return 2; }
    }
    status=yyparse();
    if (status==2) { fprintf(stderr,"Memoria insuficiente.\n"); return 2; }
    analyze_program(program_root);
    print_symbols();
    printf("\nErrores lexicos: %d\nErrores sintacticos: %d\nErrores semanticos: %d\n",
           lexical_errors,syntax_errors,semantic_errors);
    printf("TOTAL: %d\n%s\n", lexical_errors+syntax_errors+semantic_errors,
           (!status && !lexical_errors && !syntax_errors && !semantic_errors) ? "ACCEPT" : "REJECT");
    if (argc==2) fclose(yyin);
    yylex_destroy(); free_symbols(); free_tree(program_root);
    return (status || lexical_errors || syntax_errors || semantic_errors) ? 1 : 0;
}
