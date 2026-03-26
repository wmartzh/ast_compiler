#ifndef INTERPRETER_H
#define INTERPRETER_H

#include "ast.h"
#include "scope.h"

/* Runtime value */
typedef struct {
    DataType type;
    union {
        int i_value;
        double d_value;
        char c_value;
        char *s_value;
        int b_value;
    } value;
} RuntimeValue;

/* Return value with flag indicating early return */
typedef struct {
    RuntimeValue value;
    int is_return;  /* Non-zero if return statement was executed */
} EvalResult;

/* Function definition stored during interpretation */
typedef struct {
    char *name;
    ASTNode *body;
    char **param_names;
    DataType *param_types;
    int param_count;
    DataType return_type;
} FunctionDef;

/* Interpreter context */
typedef struct {
    ScopeManager *scope_manager;
    ASTNode *program;
    FunctionDef *functions;
    int func_count;
    int func_capacity;
} Interpreter;

/* Initialization & Execution */
Interpreter *interpreter_create(ASTNode *program);
void interpreter_destroy(Interpreter *interpreter);
int interpreter_execute(Interpreter *interpreter);

/* Evaluation */
EvalResult interpreter_eval_node(Interpreter *interpreter, ASTNode *node);

#endif // INTERPRETER_H
