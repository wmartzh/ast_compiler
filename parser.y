%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "src/headers/symbols.h"
#include "src/headers/ast.h"
#include "src/headers/interpreter.h"

int yylex();
void yyerror(const char *s);
extern FILE *yyin;

/* Global AST root - accessible to main */
ASTNode *program_root = NULL;

/* Helper to accumulate statements */
ASTNode **statements = NULL;
int statement_count = 0;
int statement_capacity = 10;

void add_statement(ASTNode *stmt) {
    if (!statements) {
        statements = (ASTNode **)malloc(sizeof(ASTNode *) * statement_capacity);
    }
    if (statement_count >= statement_capacity) {
        statement_capacity *= 2;
        statements = (ASTNode **)realloc(statements, sizeof(ASTNode *) * statement_capacity);
    }
    statements[statement_count++] = stmt;
}

/* Parameter tracking for functions */
typedef struct {
    char **names;
    DataType *types;
    int count;
} ParameterList;

ParameterList *create_param_list() {
    ParameterList *list = (ParameterList *)malloc(sizeof(ParameterList));
    list->names = NULL;
    list->types = NULL;
    list->count = 0;
    return list;
}

void add_parameter(ParameterList *list, const char *name, DataType type) {
    list->names = (char **)realloc(list->names, sizeof(char *) * (list->count + 1));
    list->types = (DataType *)realloc(list->types, sizeof(DataType) * (list->count + 1));
    list->names[list->count] = strdup(name);
    list->types[list->count] = type;
    list->count++;
}

/* Argument tracking for function calls */
typedef struct {
    ASTNode **nodes;
    int count;
} ArgumentList;

ArgumentList *create_arg_list() {
    ArgumentList *list = (ArgumentList *)malloc(sizeof(ArgumentList));
    list->nodes = NULL;
    list->count = 0;
    return list;
}

void add_argument(ArgumentList *list, ASTNode *node) {
    list->nodes = (ASTNode **)realloc(list->nodes, sizeof(ASTNode *) * (list->count + 1));
    list->nodes[list->count] = node;
    list->count++;
}

%}

/*Define the yylval structure*/
%union {
    int i_val;
    double n_val;
    int b_val;
    double d_val;
    char c_val;
    char* s_val;
    int type_enum;
    void* ptr_val;
    struct SymbolEntry *entry;
    struct ASTNode *node;
}

%token VAR PRINT FUNC RETURN
%token INT_TYPE CHAR_TYPE DOUBLE_TYPE BOOL_TYPE STRING_TYPE
%token COLON SEMICOLON LBRACKET RBRACKET ASSIGN LPARENT RPARENT LBRACE RBRACE COMMA ARROW
%token PLUS SUB MUL DIV
/*Type definitions for TOKEN*/
%token <entry> IDENTIFIER
%token <i_val> INT_LITERAL
%token <n_val> NUMBER
%token <d_val> DOUBLE_LITERAL
%token <c_val> CHAR_LITERAL
%token <b_val> BOOL_LITERAL
%token <s_val> STRING_LITERAL

%left PLUS SUB
%left MUL DIV

/*Defining types into the parser*/
%type <type_enum> data_type
%type <node> expression
%type <node> variable_definition
%type <node> print_expression
%type <node> statement
%type <node> func_definition
%type <node> return_statement
%type <node> func_body
%type <ptr_val> func_call_args
%type <ptr_val> func_params

%%
program:
        program statement {
            if ($2) add_statement($2);
        }
        | /* empty */
        ;

statement:
        variable_definition SEMICOLON { $$ = $1; }
        | print_expression SEMICOLON { $$ = $1; }
        | func_definition { $$ = $1; }
        | return_statement SEMICOLON { $$ = $1; }
        ;

data_type:
        INT_TYPE  { $$=TYPE_INT; }
        | DOUBLE_TYPE { $$=TYPE_DOUBLE; }
        | CHAR_TYPE { $$=TYPE_CHAR; }
        | STRING_TYPE { $$=TYPE_STRING; }
        | BOOL_TYPE { $$=TYPE_BOOL; }
        ;

expression:
         NUMBER {
             $$ = ast_create_literal(TYPE_DOUBLE, $1);
         }
         | INT_LITERAL {
             $$ = ast_create_literal(TYPE_INT, $1);
         }
         | DOUBLE_LITERAL {
             $$ = ast_create_literal(TYPE_DOUBLE, $1);
         }
         | CHAR_LITERAL {
             $$ = ast_create_literal(TYPE_CHAR, $1);
         }
         | IDENTIFIER {
             $$ = ast_create_identifier($1);
         }
         | IDENTIFIER LPARENT RPARENT {
             $$ = ast_create_func_call($1->identifier, NULL, 0);
         }
         | IDENTIFIER LPARENT func_call_args RPARENT {
             ArgumentList *arg_list = (ArgumentList *)$3;
             $$ = ast_create_func_call($1->identifier, arg_list->nodes, arg_list->count);
             free(arg_list);
         }
         | expression PLUS expression {
             $$ = ast_create_binary_op(OP_ADD, $1, $3);
         }
         | expression SUB expression {
             $$ = ast_create_binary_op(OP_SUB, $1, $3);
         }
         | expression MUL expression {
             $$ = ast_create_binary_op(OP_MUL, $1, $3);
         }
         | expression DIV expression {
             $$ = ast_create_binary_op(OP_DIV, $1, $3);
         }
         | LPARENT expression RPARENT {
             $$ = $2;
         }
         ;

func_call_args:
         expression {
             ArgumentList *list = create_arg_list();
             add_argument(list, $1);
             $$ = (void *)list;
         }
         | func_call_args COMMA expression {
             ArgumentList *list = (ArgumentList *)$1;
             add_argument(list, $3);
             $$ = (void *)list;
         }
         ;

func_params:
         LBRACKET data_type RBRACKET IDENTIFIER {
             ParameterList *list = create_param_list();
             add_parameter(list, $4->identifier, (DataType)$2);
             $$ = (void *)list;
         }
         | func_params COMMA LBRACKET data_type RBRACKET IDENTIFIER {
             ParameterList *list = (ParameterList *)$1;
             add_parameter(list, $6->identifier, (DataType)$4);
             $$ = (void *)list;
         }
         ;

variable_definition:
        VAR COLON LBRACKET data_type RBRACKET IDENTIFIER ASSIGN expression {
            $6->data_type = (DataType) $4;
            $$ = ast_create_var_decl($6, (DataType) $4, $8);
        }
        | VAR COLON LBRACKET data_type RBRACKET IDENTIFIER ASSIGN STRING_LITERAL {
            $6->data_type = (DataType) $4;
            ASTNode *str_literal = ast_create_literal(TYPE_STRING, $8);
            $$ = ast_create_var_decl($6, (DataType) $4, str_literal);
        }
        ;

print_expression:
        PRINT IDENTIFIER {
            $$ = ast_create_print($2);
        }
        ;

func_definition:
         FUNC IDENTIFIER LPARENT RPARENT ARROW LBRACKET data_type RBRACKET LBRACE func_body RBRACE {
             /* Function with no parameters */
             ASTNode *body = $10;
             $$ = ast_create_func_decl($2->identifier, (DataType)$7, NULL, NULL, 0, body);
         }
         | FUNC IDENTIFIER LPARENT func_params RPARENT ARROW LBRACKET data_type RBRACKET LBRACE func_body RBRACE {
             /* Function with parameters */
             ParameterList *param_list = (ParameterList *)$4;
             ASTNode *body = $11;
             $$ = ast_create_func_decl($2->identifier, (DataType)$8,
                                       param_list->names, param_list->types, param_list->count, body);
             free(param_list->names);
             free(param_list->types);
             free(param_list);
         }
         ;

func_body:
         program {
             /* Body is the accumulated statements */
             ASTNode *block = ast_create_block(statements, statement_count);
             statement_count = 0;  /* Reset for next block */
             statements = NULL;
             $$ = block;
         }
         ;

return_statement:
        RETURN expression {
            $$ = ast_create_return($2);
        }
        | RETURN {
            $$ = ast_create_return(NULL);
        }
        ;

%%

/* Error handler */
void yyerror(const char *s) {
    fprintf(stderr, "Error: %s\n", s);
}

/* Forward declaration of execution function from main.c */
int execute_program(ASTNode *program);

/* Main function - entry point of compiler */
int main(int argc, char **argv) {
    /* Try to open input file if provided */
    if (argc > 1) {
        FILE *file = fopen(argv[1], "r");
        if (!file) {
            fprintf(stderr, "Could not open %s\n", argv[1]);
            return 1;
        }
        extern FILE *yyin;
        yyin = file;
    }

    /* Parse input */
    int parse_result = yyparse();

    if (parse_result == 0) {
        /* Build AST from parsed statements */
        program_root = ast_create_program(statements, statement_count);

        /* Execute the program */
        int exec_result = execute_program(program_root);

        printf("Parse Successful!\n");
        return exec_result;
    }

    return parse_result;
}
