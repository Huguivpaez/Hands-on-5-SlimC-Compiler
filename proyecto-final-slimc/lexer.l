%option noyywrap yylineno nounput noinput never-interactive
%s PP
%x COMMENT
%{
#include <stdlib.h>
#include "parser.tab.h"
static int comment_line, previous_state;
/* Flex actualiza yylineno antes de la accion: recuperar el inicio del token. */
static void locate(const char *s, int size) {
    int i, lines=0;
    for(i=0;i<size;++i) if(s[i]=='\n') ++lines;
    yylloc.first_line=yylineno-lines;
    yylloc.last_line=yylineno;
    yylloc.first_column=yylloc.last_column=1;
}
#define YY_USER_ACTION locate(yytext,yyleng);
#define TEXT_TOKEN(token) do { yylval.text=copy_text(yytext); return token; } while(0)
%}
DIGIT [0-9]
IDENT [a-zA-Z_][a-zA-Z_0-9]*
EXP [eE][+-]?{DIGIT}+
FLOAT (({DIGIT}+\.{DIGIT}*|\.{DIGIT}+){EXP}?|{DIGIT}+{EXP})
%%
<INITIAL>^[ \t]*#[ \t]*include/[ \t<] { BEGIN(PP); return INCLUDE; }
<INITIAL>^[ \t]*#[ \t]*define/[ \t]  { BEGIN(PP); return DEFINE; }
<INITIAL>^[ \t]*#[ \t]*{IDENT} { lexical_error(yylloc.first_line,"directiva no reconocida '%s'",yytext); BEGIN(PP); }
<PP>\n { BEGIN(INITIAL); return EOL; }
<PP>\<[^<>\r\n]+\> { TEXT_TOKEN(HEADER); }
[ \t\r\f\v]+ { /* Separadores. */ }
<INITIAL>\n { /* yylineno se actualiza automaticamente. */ }
"//"[^\r\n]* { /* Comentario de una linea. */ }
"/*" { comment_line=yylloc.first_line; previous_state=YY_START; BEGIN(COMMENT); }
<COMMENT>"*/" { BEGIN(previous_state); }
<COMMENT>\n { /* Conservar conteo de lineas. */ }
<COMMENT>. { /* Ignorar contenido. */ }
<COMMENT><<EOF>> { lexical_error(comment_line,"comentario multilinea sin cerrar"); BEGIN(INITIAL); return 0; }
"int" { return INT; }
"double" { return DOUBLE; }
"const" { return CONST; }
"main" { return MAIN; }
"return" { return RETURN; }
"if" { return IF; }
"else" { return ELSE; }
"while" { return WHILE; }
"==" { return EQ; }
"!=" { return NE; }
"<=" { return LE; }
">=" { return GE; }
"&&" { return AND; }
"||" { return OR; }
{FLOAT} { TEXT_TOKEN(REAL); }
{DIGIT}+ { TEXT_TOKEN(INTEGER); }
{DIGIT}+{IDENT} { lexical_error(yylloc.first_line,"literal numerico no valido '%s'",yytext); }
\"([^\"\\\r\n]|\\[^\r\n])*\" { TEXT_TOKEN(STRING); }
\"([^\"\\\r\n]|\\[^\r\n])* { lexical_error(yylloc.first_line,"cadena sin cerrar"); }
{IDENT} { TEXT_TOKEN(ID); }
[+*/=(){};,<>!\-] { return (unsigned char)yytext[0]; }
. { lexical_error(yylloc.first_line,"caracter no reconocido '%s'",yytext); }
<PP><<EOF>> { BEGIN(INITIAL); return EOL; }
<INITIAL><<EOF>> { yylloc.first_line=yylineno; return 0; }
%%
