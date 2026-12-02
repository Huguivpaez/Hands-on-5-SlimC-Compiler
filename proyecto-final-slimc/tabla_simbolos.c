#include "tabla_simbolos.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

int lexical_errors=0, syntax_errors=0, semantic_errors=0;

typedef struct Scope {
    int id;
    char *label;
    struct Scope *parent, *next;
} Scope;
typedef struct Symbol {
    char *name;
    const char *category;
    Type type;
    int constant, arity;
    Scope *scope;
    Node *definition;
    struct Symbol *next;
} Symbol;
static Scope *scopes=NULL, *current=NULL;
static Symbol *symbols=NULL, *last_symbol=NULL;
static int scope_count=0, has_stdio=0;
static Type return_type;
static const char *function_name;

static void *allocate(size_t size) {
    void *p=calloc(1,size);
    if(!p) { fprintf(stderr,"Memoria insuficiente.\n"); exit(2); }
    return p;
}
char *copy_text(const char *text) {
    char *s=allocate(strlen(text)+1);
    strcpy(s,text); return s;
}
Node *node(Kind kind,int line,const char *text,Node *a,Node *b,Node *c) {
    Node *n=allocate(sizeof(*n));
    n->kind=kind; n->line=line; n->text=text?copy_text(text):NULL;
    n->a=a; n->b=b; n->c=c; return n;
}
Node *append(Node *list,Node *item) {
    Node *p=list;
    if(!p) return item;
    while(p->next) p=p->next;
    p->next=item; return list;
}
void free_tree(Node *root) {
    while(root) {
        Node *next=root->next;
        free_tree(root->a); free_tree(root->b); free_tree(root->c);
        free(root->text); free(root); root=next;
    }
}
static void report(const char *category,int line,const char *format,va_list args) {
    printf("Error %s en linea %d: ",category,line);
    vprintf(format,args); printf(".\n");
}
void lexical_error(int line,const char *format,...) {
    va_list args; ++lexical_errors; va_start(args,format);
    report("lexico",line,format,args); va_end(args);
}
static void semantic_error(int line,const char *format,...) {
    va_list args; ++semantic_errors; va_start(args,format);
    report("semantico",line,format,args); va_end(args);
}
static const char *type_name(Type type) {
    switch(type) {
    case T_INT:return "int"; case T_DOUBLE:return "double";
    case T_STRING:return "cadena"; default:return "error";
    }
}
static int numeric(Type type) { return type==T_INT || type==T_DOUBLE; }
static int compatible(Type destination,Type source) {
    return source==T_ERROR || destination==T_ERROR ||
           destination==source || (destination==T_DOUBLE && source==T_INT);
}
static Scope *enter_scope(const char *label) {
    Scope *s=allocate(sizeof(*s));
    s->id=scope_count++; s->label=copy_text(label); s->parent=current;
    s->next=scopes; scopes=s; current=s; return s;
}
static Symbol *find_here(const char *name,Scope *scope) {
    Symbol *s;
    for(s=symbols;s;s=s->next)
        if(s->scope==scope && !strcmp(name,s->name)) return s;
    return NULL;
}
static Symbol *lookup(const char *name) {
    Scope *scope;
    for(scope=current;scope;scope=scope->parent) {
        Symbol *s=find_here(name,scope);
        if(s) return s;
    }
    return NULL;
}
static Symbol *declare(Node *n,const char *category,int arity) {
    Symbol *s=find_here(n->text,current);
    if(s) {
        if(n->kind==N_MACRO)
            semantic_error(n->line,"macro '%s' ya definida",n->text);
        else semantic_error(n->line,"simbolo '%s' redeclarado en el mismo ambito",n->text);
        return NULL;
    }
    s=allocate(sizeof(*s)); s->name=copy_text(n->text); s->category=category;
    s->type=n->type; s->constant=n->constant; s->arity=arity;
    s->scope=current; s->definition=n;
    if(last_symbol) last_symbol->next=s; else symbols=s;
    last_symbol=s; return s;
}
static int length(Node *n) { int count=0; for(;n;n=n->next) ++count; return count; }
static Type expression(Node *n,const char *condition);

static Type call(Node *n,const char *condition) {
    Symbol *s=lookup(n->text);
    Node *arg,*param=NULL;
    int index=1, count=length(n->a), is_function=s && !strcmp(s->category,"funcion");
    int builtin=s && !strcmp(s->category,"biblioteca");
    if(!s) semantic_error(n->line,"funcion '%s' no declarada",n->text);
    else if(!is_function && !builtin) semantic_error(n->line,"'%s' no es una funcion",n->text);
    else if(is_function) {
        param=s->definition->a;
        if(count!=s->arity) semantic_error(n->line,
            "la funcion '%s' espera %d argumento(s), pero recibio %d",n->text,s->arity,count);
    } else if(count<1) semantic_error(n->line,"printf requiere al menos una cadena de formato");
    for(arg=n->a;arg;arg=arg->next,++index) {
        Type actual=expression(arg,condition);
        if(param) {
            if(!compatible(param->type,actual)) semantic_error(arg->line,
                "tipo incompatible en argumento %d de '%s' (se esperaba '%s', se recibio '%s')",
                index,n->text,type_name(param->type),type_name(actual));
            param=param->next;
        } else if(builtin && index==1 && actual!=T_STRING && actual!=T_ERROR)
            semantic_error(arg->line,"el primer argumento de printf debe ser una cadena");
    }
    return (is_function || builtin) ? s->type : T_ERROR;
}
static Type expression(Node *n,const char *condition) {
    Type left,right;
    Symbol *s;
    if(!n) return T_ERROR;
    switch(n->kind) {
    case N_LITERAL: return n->type;
    case N_ID:
        s=lookup(n->text);
        if(!s) {
            if(condition) semantic_error(n->line,"variable '%s' no declarada en condicion '%s'",n->text,condition);
            else semantic_error(n->line,"variable '%s' no declarada en el ambito actual",n->text);
            return T_ERROR;
        }
        if(!strcmp(s->category,"funcion") || !strcmp(s->category,"biblioteca")) {
            semantic_error(n->line,"funcion '%s' usada sin llamada",n->text); return T_ERROR;
        }
        return s->type;
    case N_CALL: return call(n,condition);
    case N_UNARY:
        left=expression(n->a,condition);
        if(left==T_ERROR) return T_ERROR;
        if(!numeric(left)) { semantic_error(n->line,"operador '%s' requiere operando numerico",n->text); return T_ERROR; }
        return !strcmp(n->text,"!") ? T_INT : left;
    case N_BINARY:
        left=expression(n->a,condition); right=expression(n->b,condition);
        if(left==T_ERROR || right==T_ERROR) return T_ERROR;
        if(!numeric(left) || !numeric(right)) {
            semantic_error(n->line,"operador '%s' requiere operandos numericos",n->text); return T_ERROR;
        }
        if(!strcmp(n->text,"+") || !strcmp(n->text,"-") ||
           !strcmp(n->text,"*") || !strcmp(n->text,"/"))
            return (left==T_DOUBLE || right==T_DOUBLE) ? T_DOUBLE : T_INT;
        return T_INT;
    default: return T_ERROR;
    }
}
static int constant_expression(Node *n) {
    Symbol *s;
    if(!n) return 0;
    switch(n->kind) {
    case N_LITERAL: return 1;
    case N_ID: s=lookup(n->text); return s && s->constant;
    case N_UNARY: return constant_expression(n->a);
    case N_BINARY: return constant_expression(n->a) && constant_expression(n->b);
    default: return 0;
    }
}
static void declaration(Node *n,int global) {
    /* El simbolo entra en ambito al declararse, tambien en su inicializador. */
    Type value;
    declare(n,n->constant?"constante":"variable",0);
    if(!n->a) return;
    value=expression(n->a,NULL);
    if(!compatible(n->type,value)) semantic_error(n->line,
        "inicializacion incompatible de '%s' (se esperaba '%s', se recibio '%s')",
        n->text,type_name(n->type),type_name(value));
    if(global && value!=T_ERROR && !constant_expression(n->a))
        semantic_error(n->line,"constante global '%s' requiere expresion constante",n->text);
}
static void statements(Node *list);
static void nested_block(Node *block) {
    if(!block) return;
    enter_scope(function_name); statements(block->a); current=current->parent;
}
static void statements(Node *list) {
    Node *n;
    for(n=list;n;n=n->next) {
        Type actual;
        Symbol *s;
        switch(n->kind) {
        case N_DECL: declaration(n,0); break;
        case N_ASSIGN:
            s=lookup(n->text); actual=expression(n->a,NULL);
            if(!s) semantic_error(n->line,"variable '%s' no declarada en el ambito actual",n->text);
            else if(s->constant) semantic_error(n->line,"no se puede asignar un valor a la constante '%s'",n->text);
            else if(!strcmp(s->category,"funcion") || !strcmp(s->category,"biblioteca"))
                semantic_error(n->line,"no se puede asignar a la funcion '%s'",n->text);
            else if(!compatible(s->type,actual)) semantic_error(n->line,
                "asignacion incompatible a '%s' (se esperaba '%s', se recibio '%s')",
                n->text,type_name(s->type),type_name(actual));
            break;
        case N_RETURN:
            actual=expression(n->a,NULL);
            if(!compatible(return_type,actual)) semantic_error(n->line,
                "retorno incompatible en '%s' (se esperaba '%s', se recibio '%s')",
                function_name,type_name(return_type),type_name(actual));
            break;
        case N_IF: case N_WHILE:
            actual=expression(n->a,n->kind==N_IF?"if":"while");
            if(actual!=T_ERROR && !numeric(actual)) semantic_error(n->line,
                "condicion '%s' debe ser de tipo numerico (int o double)",n->kind==N_IF?"if":"while");
            nested_block(n->b); nested_block(n->c); break;
        case N_BLOCK: nested_block(n); break;
        case N_EMPTY: break;
        default: expression(n,NULL); break;
        }
    }
}
void analyze_program(Node *root) {
    Node *n,*p;
    Symbol *main_symbol;
    enter_scope("global");
    for(n=root;n;n=n->next) {
        if(n->kind==N_INCLUDE && !strcmp(n->text,"<stdio.h>")) has_stdio=1;
    }
    if(has_stdio) {
        Node builtin={0}; builtin.kind=N_FUNCTION; builtin.text="printf"; builtin.type=T_INT;
        declare(&builtin,"biblioteca",-1)->definition=NULL;
    }
    /* Firmas disponibles para recursion y llamadas a funciones posteriores. */
    for(n=root;n;n=n->next) {
        if(n->kind==N_MACRO) {
            n->type=n->a->type; n->constant=1; declare(n,"macro",0);
        } else if(n->kind==N_DECL) declaration(n,1);
        else if(n->kind==N_FUNCTION) declare(n,"funcion",length(n->a));
    }
    main_symbol=find_here("main",current);
    if(!main_symbol || strcmp(main_symbol->category,"funcion"))
        semantic_error(1,"se requiere una funcion int main() ");
    else if(main_symbol->type!=T_INT || main_symbol->arity!=0)
        semantic_error(main_symbol->definition->line,"main debe tener firma int main()");
    for(n=root;n;n=n->next) if(n->kind==N_FUNCTION) {
        function_name=n->text; return_type=n->type;
        enter_scope(n->text);
        for(p=n->a;p;p=p->next) declare(p,"parametro",0);
        /* Parametros y declaraciones del bloque externo comparten ambito. */
        statements(n->b->a); current=current->parent;
    }
}
void print_symbols(void) {
    Symbol *s;
    printf("\nTABLA DE SIMBOLOS\n");
    printf("%-18s %-12s %-8s %-18s %-7s %-9s\n","Nombre","Categoria","Tipo","Ambito","Aridad","Constante");
    for(s=symbols;s;s=s->next) {
        char scope[160],arity[32];
        if(s->scope->id==0) snprintf(scope,sizeof(scope),"global");
        else snprintf(scope,sizeof(scope),"%s#%d",s->scope->label,s->scope->id);
        if(s->arity<0) strcpy(arity,"var"); else snprintf(arity,sizeof(arity),"%d",s->arity);
        printf("%-18s %-12s %-8s %-18s %-7s %-9s\n",s->name,s->category,type_name(s->type),scope,arity,s->constant?"si":"no");
    }
}
void free_symbols(void) {
    while(symbols) { Symbol *next=symbols->next; free(symbols->name); free(symbols); symbols=next; }
    while(scopes) { Scope *next=scopes->next; free(scopes->label); free(scopes); scopes=next; }
    last_symbol=NULL; current=NULL;
}
