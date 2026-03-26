#include "headers/ast.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

/* Helper: Create generic AST node */
static ASTNode *ast_create_node(ASTNodeType type) {
    ASTNode *node = (ASTNode *)malloc(sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        exit(1);
    }
    node->type = type;
    return node;
}

/* Create program node (root) */
ASTNode *ast_create_program(ASTNode **statements, int count) {
    ASTNode *node = ast_create_node(AST_PROGRAM);
    node->data.block.statements = statements;
    node->data.block.statement_count = count;
    return node;
}

/* Create variable declaration node */
ASTNode *ast_create_var_decl(SymbolEntry *entry, DataType type, ASTNode *value) {
    ASTNode *node = ast_create_node(AST_VAR_DECL);
    node->data.var_decl.entry = entry;
    node->data.var_decl.type = type;
    node->data.var_decl.value = value;
    return node;
}

/* Create print statement node */
ASTNode *ast_create_print(SymbolEntry *entry) {
    ASTNode *node = ast_create_node(AST_PRINT);
    node->data.print_stmt.entry = entry;
    return node;
}

/* Create binary operation node */
ASTNode *ast_create_binary_op(OperatorType op, ASTNode *left, ASTNode *right) {
    ASTNode *node = ast_create_node(AST_BINARY_OP);
    node->data.binary_op.op = op;
    node->data.binary_op.left = left;
    node->data.binary_op.right = right;
    return node;
}

/* Create literal node with type-safe initialization */
ASTNode *ast_create_literal(DataType type, ...) {
    va_list args;
    va_start(args, type);
    
    ASTNode *node = ast_create_node(AST_LITERAL);
    node->data.literal.type = type;
    
    switch (type) {
        case TYPE_INT:
            node->data.literal.value.i_value = va_arg(args, int);
            break;
        case TYPE_DOUBLE:
            node->data.literal.value.d_value = va_arg(args, double);
            break;
        case TYPE_CHAR:
            node->data.literal.value.c_value = va_arg(args, int);
            break;
        case TYPE_STRING:
            node->data.literal.value.s_value = va_arg(args, char *);
            break;
        case TYPE_BOOL:
            node->data.literal.value.b_value = va_arg(args, int);
            break;
    }
    
    va_end(args);
    return node;
}

/* Create identifier node */
ASTNode *ast_create_identifier(SymbolEntry *entry) {
    ASTNode *node = ast_create_node(AST_IDENTIFIER);
    node->data.identifier = entry;
    return node;
}

/* Create function declaration node with parameters */
ASTNode *ast_create_func_decl(char *name, DataType return_type,
                              char **param_names, DataType *param_types,
                              int param_count, ASTNode *body) {
    ASTNode *node = ast_create_node(AST_FUNC_DECL);
    node->data.func_decl.name = strdup(name);
    node->data.func_decl.return_type = return_type;
    node->data.func_decl.body = body;
    node->data.func_decl.entry = NULL;
    
    /* Copy parameter information */
    node->data.func_decl.param_count = param_count;
    if (param_count > 0) {
        node->data.func_decl.param_names = (char **)malloc(sizeof(char *) * param_count);
        node->data.func_decl.param_types = (DataType *)malloc(sizeof(DataType) * param_count);
        for (int i = 0; i < param_count; i++) {
            node->data.func_decl.param_names[i] = strdup(param_names[i]);
            node->data.func_decl.param_types[i] = param_types[i];
        }
    }
    
    return node;
}

/* Create function call node */
ASTNode *ast_create_func_call(char *name, ASTNode **args, int arg_count) {
    ASTNode *node = ast_create_node(AST_FUNC_CALL);
    node->data.func_call.name = strdup(name);
    node->data.func_call.args = args;
    node->data.func_call.arg_count = arg_count;
    return node;
}

/* Create block node */
ASTNode *ast_create_block(ASTNode **statements, int count) {
    ASTNode *node = ast_create_node(AST_BLOCK);
    node->data.block.statements = statements;
    node->data.block.statement_count = count;
    return node;
}

/* Create return statement node */
ASTNode *ast_create_return(ASTNode *value) {
    ASTNode *node = ast_create_node(AST_RETURN);
    node->data.return_stmt.value = value;
    return node;
}

/* Free AST recursively */
void ast_free(ASTNode *node) {
    if (!node) return;
    
    switch (node->type) {
        case AST_PROGRAM:
        case AST_BLOCK: {
            for (int i = 0; i < node->data.block.statement_count; i++) {
                ast_free(node->data.block.statements[i]);
            }
            free(node->data.block.statements);
            break;
        }
        case AST_VAR_DECL:
            ast_free(node->data.var_decl.value);
            break;
        case AST_BINARY_OP:
            ast_free(node->data.binary_op.left);
            ast_free(node->data.binary_op.right);
            break;
        case AST_FUNC_DECL:
            free(node->data.func_decl.name);
            for (int i = 0; i < node->data.func_decl.param_count; i++) {
                free(node->data.func_decl.param_names[i]);
            }
            free(node->data.func_decl.param_names);
            free(node->data.func_decl.param_types);
            ast_free(node->data.func_decl.body);
            break;
        case AST_FUNC_CALL:
            free(node->data.func_call.name);
            for (int i = 0; i < node->data.func_call.arg_count; i++) {
                ast_free(node->data.func_call.args[i]);
            }
            free(node->data.func_call.args);
            break;
        case AST_PRINT:
        case AST_LITERAL:
        case AST_IDENTIFIER:
            /* No deep cleanup needed */
            break;
        case AST_RETURN:
            ast_free(node->data.return_stmt.value);
            break;
    }
    
    free(node);
}
