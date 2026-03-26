#ifndef AST_H
#define AST_H

#include "symbols.h"

/* AST Node Types */
typedef enum {
    AST_PROGRAM,
    AST_VAR_DECL,
    AST_PRINT,
    AST_BINARY_OP,
    AST_LITERAL,
    AST_IDENTIFIER,
    AST_FUNC_DECL,
    AST_FUNC_CALL,
    AST_BLOCK,
    AST_RETURN
} ASTNodeType;

/* Operator Types */
typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV
} OperatorType;

/* Forward declaration */
typedef struct ASTNode ASTNode;

/* Literal value */
typedef struct {
    DataType type;
    union {
        int i_value;
        double d_value;
        char c_value;
        char *s_value;
        int b_value;
    } value;
} Literal;

/* Binary operation: left OPERATOR right */
typedef struct {
    OperatorType op;
    ASTNode *left;
    ASTNode *right;
} BinaryOp;

/* Variable declaration: var : [type] name = value */
typedef struct {
    SymbolEntry *entry;
    DataType type;
    ASTNode *value;
} VarDecl;

/* Print statement: print identifier */
typedef struct {
    SymbolEntry *entry;
} PrintStmt;

/* Function declaration with parameters */
typedef struct {
    char *name;
    SymbolEntry *entry;
    ASTNode *body;
    /* Parameter information */
    char **param_names;
    DataType *param_types;
    int param_count;
    DataType return_type;
} FuncDecl;

/* Function call */
typedef struct {
    char *name;
    ASTNode **args;
    int arg_count;
} FuncCall;

/* Return statement */
typedef struct {
    ASTNode *value;  /* Expression to return, or NULL for void return */
} ReturnStmt;

/* Block of statements */
typedef struct {
    ASTNode **statements;
    int statement_count;
} Block;

/* Main AST Node */
struct ASTNode {
    ASTNodeType type;
    union {
        Literal literal;
        BinaryOp binary_op;
        VarDecl var_decl;
        PrintStmt print_stmt;
        FuncDecl func_decl;
        FuncCall func_call;
        Block block;
        ReturnStmt return_stmt;
        SymbolEntry *identifier;
    } data;
};

/* AST Creation Functions */
ASTNode *ast_create_program(ASTNode **statements, int count);
ASTNode *ast_create_var_decl(SymbolEntry *entry, DataType type, ASTNode *value);
ASTNode *ast_create_print(SymbolEntry *entry);
ASTNode *ast_create_binary_op(OperatorType op, ASTNode *left, ASTNode *right);
ASTNode *ast_create_literal(DataType type, ...);
ASTNode *ast_create_identifier(SymbolEntry *entry);
ASTNode *ast_create_func_decl(char *name, DataType return_type,
                              char **param_names, DataType *param_types,
                              int param_count, ASTNode *body);
ASTNode *ast_create_func_call(char *name, ASTNode **args, int arg_count);
ASTNode *ast_create_block(ASTNode **statements, int count);
ASTNode *ast_create_return(ASTNode *value);

/* AST Memory Management */
void ast_free(ASTNode *node);

#endif // AST_H
