#include "headers/interpreter.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Helper: Create runtime value */
static RuntimeValue value_create(DataType type) {
    RuntimeValue val;
    val.type = type;
    return val;
}

/* Helper: Create eval result without return */
static EvalResult eval_result_create(RuntimeValue value) {
    EvalResult result;
    result.value = value;
    result.is_return = 0;
    return result;
}

/* Helper: Create eval result with return flag */
static EvalResult eval_result_return(RuntimeValue value) {
    EvalResult result;
    result.value = value;
    result.is_return = 1;
    return result;
}

/* Helper: Perform type coercion for operations */
static RuntimeValue coerce_to_numeric(RuntimeValue val) {
    RuntimeValue result = value_create(TYPE_DOUBLE);
    
    switch (val.type) {
        case TYPE_INT:
            result.value.d_value = (double)val.value.i_value;
            break;
        case TYPE_DOUBLE:
            result.value.d_value = val.value.d_value;
            break;
        default:
            fprintf(stderr, "Error: Cannot coerce type to numeric\n");
            result.value.d_value = 0.0;
    }
    
    return result;
}

/* Find function definition by name */
static FunctionDef *interpreter_find_function(Interpreter *interpreter, const char *name) {
    for (int i = 0; i < interpreter->func_count; i++) {
        if (strcmp(interpreter->functions[i].name, name) == 0) {
            return &interpreter->functions[i];
        }
    }
    return NULL;
}

/* Forward declaration for eval_block_internal */
static EvalResult eval_block_internal(Interpreter *interpreter, ASTNode *node);

/* Register a function definition */
static void interpreter_register_function(Interpreter *interpreter, const char *name,
                                         ASTNode *body, char **param_names,
                                         DataType *param_types, int param_count,
                                         DataType return_type) {
    if (interpreter->func_count >= interpreter->func_capacity) {
        interpreter->func_capacity *= 2;
        interpreter->functions = (FunctionDef *)realloc(interpreter->functions,
                                                        sizeof(FunctionDef) * interpreter->func_capacity);
    }
    
    FunctionDef *func = &interpreter->functions[interpreter->func_count++];
    func->name = strdup(name);
    func->body = body;
    func->return_type = return_type;
    func->param_count = param_count;
    
    if (param_count > 0) {
        func->param_names = (char **)malloc(sizeof(char *) * param_count);
        func->param_types = (DataType *)malloc(sizeof(DataType) * param_count);
        for (int i = 0; i < param_count; i++) {
            func->param_names[i] = strdup(param_names[i]);
            func->param_types[i] = param_types[i];
        }
    } else {
        func->param_names = NULL;
        func->param_types = NULL;
    }
}

/* Evaluate binary operations */
static RuntimeValue eval_binary_op(Interpreter *interpreter, ASTNode *node) {
    EvalResult left_res = interpreter_eval_node(interpreter, node->data.binary_op.left);
    EvalResult right_res = interpreter_eval_node(interpreter, node->data.binary_op.right);
    
    RuntimeValue left = left_res.value;
    RuntimeValue right = right_res.value;
    
    left = coerce_to_numeric(left);
    right = coerce_to_numeric(right);
    
    RuntimeValue result = value_create(TYPE_DOUBLE);
    
    switch (node->data.binary_op.op) {
        case OP_ADD:
            result.value.d_value = left.value.d_value + right.value.d_value;
            break;
        case OP_SUB:
            result.value.d_value = left.value.d_value - right.value.d_value;
            break;
        case OP_MUL:
            result.value.d_value = left.value.d_value * right.value.d_value;
            break;
        case OP_DIV:
            if (right.value.d_value == 0) {
                fprintf(stderr, "Error: Division by zero\n");
                result.value.d_value = 0.0;
            } else {
                result.value.d_value = left.value.d_value / right.value.d_value;
            }
            break;
    }
    
    return result;
}

/* Evaluate variable declaration */
static EvalResult eval_var_decl(Interpreter *interpreter, ASTNode *node) {
    VarDecl *var_decl = &node->data.var_decl;
    DataType type = var_decl->type;
    ASTNode *value_node = var_decl->value;
    
    /* Evaluate the value expression */
    RuntimeValue value = interpreter_eval_node(interpreter, value_node).value;
    
    /* Determine if this is a local or global variable */
    Scope *current_scope = interpreter->scope_manager->current;
    SymbolEntry *entry = var_decl->entry;
    
    /* If we're in a nested scope (not global), create a local entry for shadowing */
    if (current_scope && current_scope->parent != NULL) {
        /* Local variable - create new entry in current scope */
        entry = scope_manager_define(interpreter->scope_manager, 
                                    var_decl->entry->identifier);
        if (!entry) {
            /* Variable already defined in this scope - error handled by scope_manager */
            return eval_result_create(value_create(TYPE_INT));
        }
    }
    /* else: use the global entry from parser */
    
    /* Set the type and store the value in symbol table with proper type conversion */
    entry->data_type = type;
    
    switch (type) {
        case TYPE_INT: {
            switch (value.type) {
                case TYPE_DOUBLE:
                    entry->data.i_value = (int)value.value.d_value;
                    break;
                case TYPE_INT:
                    entry->data.i_value = value.value.i_value;
                    break;
                default:
                    entry->data.i_value = 0;
            }
            break;
        }
        case TYPE_DOUBLE: {
            switch (value.type) {
                case TYPE_DOUBLE:
                    entry->data.d_value = value.value.d_value;
                    break;
                case TYPE_INT:
                    entry->data.d_value = (double)value.value.i_value;
                    break;
                default:
                    entry->data.d_value = 0.0;
            }
            break;
        }
        case TYPE_STRING:
            if (value.value.s_value) {
                entry->data.s_value = strdup(value.value.s_value);
            }
            break;
        case TYPE_CHAR:
            entry->data.c_value = value.value.c_value;
            break;
        case TYPE_BOOL:
            entry->data.b_value = value.value.b_value;
            break;
    }
    
    return eval_result_create(value_create(TYPE_INT));
}

/* Evaluate print statement */
static EvalResult eval_print(Interpreter *interpreter, ASTNode *node) {
    (void)interpreter;
    
    SymbolEntry *entry = node->data.print_stmt.entry;
    
    switch (entry->data_type) {
        case TYPE_INT:
            printf("%d\n", entry->data.i_value);
            break;
        case TYPE_DOUBLE:
            printf("%f\n", entry->data.d_value);
            break;
        case TYPE_STRING:
            printf("%s\n", entry->data.s_value);
            break;
        case TYPE_CHAR:
            printf("%c\n", entry->data.c_value);
            break;
        case TYPE_BOOL:
            printf("%s\n", entry->data.b_value ? "true" : "false");
            break;
    }
    
    return eval_result_create(value_create(entry->data_type));
}

/* Evaluate identifier (retrieve value) */
static RuntimeValue eval_identifier(Interpreter *interpreter, ASTNode *node) {
    SymbolEntry *entry = node->data.identifier;
    
    /* Look up the variable in the current scope (or parent scopes) */
    SymbolEntry *scope_entry = scope_manager_lookup(interpreter->scope_manager, entry->identifier);
    
    /* Use the scope entry if found, otherwise use the global entry */
    if (scope_entry) {
        entry = scope_entry;
    }
    
    RuntimeValue val = value_create(entry->data_type);
    
    /* Copy value based on type */
    switch (entry->data_type) {
        case TYPE_INT:
            val.value.i_value = entry->data.i_value;
            break;
        case TYPE_DOUBLE:
            val.value.d_value = entry->data.d_value;
            break;
        case TYPE_CHAR:
            val.value.c_value = entry->data.c_value;
            break;
        case TYPE_STRING:
            val.value.s_value = entry->data.s_value;
            break;
        case TYPE_BOOL:
            val.value.b_value = entry->data.b_value;
            break;
    }
    
    return val;
}

/* Evaluate function declaration */
static EvalResult eval_func_decl(Interpreter *interpreter, ASTNode *node) {
    FuncDecl *func_decl = &node->data.func_decl;
    
    /* Register function definition */
    interpreter_register_function(interpreter, 
                                 func_decl->name,
                                 func_decl->body,
                                 func_decl->param_names,
                                 func_decl->param_types,
                                 func_decl->param_count,
                                 func_decl->return_type);
    
    return eval_result_create(value_create(TYPE_INT));
}

/* Evaluate function call */
static EvalResult eval_func_call(Interpreter *interpreter, ASTNode *node) {
    FuncCall *call = &node->data.func_call;
    
    /* Find function definition */
    FunctionDef *func = interpreter_find_function(interpreter, call->name);
    if (!func) {
        fprintf(stderr, "Error: Undefined function '%s'\n", call->name);
        return eval_result_create(value_create(TYPE_INT));
    }
    
    /* Check parameter count */
    if (call->arg_count != func->param_count) {
        fprintf(stderr, "Error: Function '%s' expects %d arguments, got %d\n",
                call->name, func->param_count, call->arg_count);
        return eval_result_create(value_create(TYPE_INT));
    }
    
    /* Create new scope for function execution */
    scope_manager_push(interpreter->scope_manager, call->name);
    
    /* Bind parameters to local scope */
    for (int i = 0; i < call->arg_count; i++) {
        RuntimeValue arg_value = interpreter_eval_node(interpreter, call->args[i]).value;
        SymbolEntry *param_entry = scope_manager_define(interpreter->scope_manager, 
                                                       func->param_names[i]);
        if (param_entry) {
            param_entry->data_type = func->param_types[i];
            
            /* Store parameter value with type conversion */
            switch (func->param_types[i]) {
                case TYPE_INT:
                    param_entry->data.i_value = (int)coerce_to_numeric(arg_value).value.d_value;
                    break;
                case TYPE_DOUBLE:
                    param_entry->data.d_value = coerce_to_numeric(arg_value).value.d_value;
                    break;
                case TYPE_STRING:
                    param_entry->data.s_value = strdup(arg_value.value.s_value);
                    break;
                case TYPE_CHAR:
                    param_entry->data.c_value = arg_value.value.c_value;
                    break;
                case TYPE_BOOL:
                    param_entry->data.b_value = arg_value.value.b_value;
                    break;
            }
        }
    }
    
    /* Execute function body */
    EvalResult result = eval_result_create(value_create(func->return_type));
    if (func->body) {
        result = eval_block_internal(interpreter, func->body);
    }
    
    /* Pop function scope */
    scope_manager_pop(interpreter->scope_manager);
    
    return result;
}

/* Evaluate block of statements with early return support */
static EvalResult eval_block_internal(Interpreter *interpreter, ASTNode *node) {
    EvalResult result = eval_result_create(value_create(TYPE_INT));
    
    Block *block = (node->type == AST_BLOCK) ? &node->data.block :
                   (node->type == AST_PROGRAM) ? &node->data.block : NULL;
    
    if (!block) return result;
    
    for (int i = 0; i < block->statement_count; i++) {
        result = interpreter_eval_node(interpreter, block->statements[i]);
        if (result.is_return) {
            break;  /* Early return from function */
        }
    }
    
    return result;
}

/* Forward declaration for eval_block_internal */
static EvalResult eval_block_internal(Interpreter *interpreter, ASTNode *node);

/* Evaluate return statement */
static EvalResult eval_return(Interpreter *interpreter, ASTNode *node) {
    RuntimeValue value;
    
    if (node->data.return_stmt.value) {
        value = interpreter_eval_node(interpreter, node->data.return_stmt.value).value;
    } else {
        value = value_create(TYPE_INT);
    }
    
    return eval_result_return(value);
}

/* Main evaluation function */
EvalResult interpreter_eval_node(Interpreter *interpreter, ASTNode *node) {
    if (!node) {
        return eval_result_create(value_create(TYPE_INT));
    }
    
    switch (node->type) {
        case AST_PROGRAM:
        case AST_BLOCK:
            return eval_block_internal(interpreter, node);
            
        case AST_VAR_DECL:
            return eval_var_decl(interpreter, node);
            
        case AST_PRINT:
            return eval_print(interpreter, node);
            
        case AST_BINARY_OP: {
            RuntimeValue val = eval_binary_op(interpreter, node);
            return eval_result_create(val);
        }
            
        case AST_LITERAL: {
            RuntimeValue val = value_create(node->data.literal.type);
            
            switch (node->data.literal.type) {
                case TYPE_INT:
                    val.value.i_value = node->data.literal.value.i_value;
                    break;
                case TYPE_DOUBLE:
                    val.value.d_value = node->data.literal.value.d_value;
                    break;
                case TYPE_CHAR:
                    val.value.c_value = node->data.literal.value.c_value;
                    break;
                case TYPE_STRING:
                    val.value.s_value = node->data.literal.value.s_value;
                    break;
                case TYPE_BOOL:
                    val.value.b_value = node->data.literal.value.b_value;
                    break;
            }
            return eval_result_create(val);
        }
        
        case AST_IDENTIFIER: {
            RuntimeValue val = eval_identifier(interpreter, node);
            return eval_result_create(val);
        }
        
        case AST_FUNC_DECL:
            return eval_func_decl(interpreter, node);
            
        case AST_FUNC_CALL:
            return eval_func_call(interpreter, node);
            
        case AST_RETURN:
            return eval_return(interpreter, node);
    }
    
    return eval_result_create(value_create(TYPE_INT));
}

/* Create interpreter */
Interpreter *interpreter_create(ASTNode *program) {
    Interpreter *interp = (Interpreter *)malloc(sizeof(Interpreter));
    if (!interp) {
        fprintf(stderr, "Error: Memory allocation failed for interpreter\n");
        exit(1);
    }
    
    interp->program = program;
    interp->scope_manager = scope_manager_create();
    interp->functions = (FunctionDef *)malloc(sizeof(FunctionDef) * 10);
    interp->func_count = 0;
    interp->func_capacity = 10;
    
    return interp;
}

/* Destroy interpreter */
void interpreter_destroy(Interpreter *interpreter) {
    if (!interpreter) return;
    
    /* Free function definitions */
    for (int i = 0; i < interpreter->func_count; i++) {
        free(interpreter->functions[i].name);
        for (int j = 0; j < interpreter->functions[i].param_count; j++) {
            free(interpreter->functions[i].param_names[j]);
        }
        free(interpreter->functions[i].param_names);
        free(interpreter->functions[i].param_types);
    }
    free(interpreter->functions);
    
    if (interpreter->scope_manager) {
        scope_manager_destroy(interpreter->scope_manager);
    }
    
    if (interpreter->program) {
        ast_free(interpreter->program);
    }
    
    free(interpreter);
}

/* Execute program */
/* First pass - register all function declarations */
static void register_all_functions(Interpreter *interpreter, ASTNode *node) {
    if (!node || node->type != AST_PROGRAM) return;
    
    Block *block = &node->data.block;
    for (int i = 0; i < block->statement_count; i++) {
        ASTNode *stmt = block->statements[i];
        if (stmt && stmt->type == AST_FUNC_DECL) {
            FuncDecl *func_decl = &stmt->data.func_decl;
            interpreter_register_function(interpreter,
                                         func_decl->name,
                                         func_decl->body,
                                         func_decl->param_names,
                                         func_decl->param_types,
                                         func_decl->param_count,
                                         func_decl->return_type);
        }
    }
}

int interpreter_execute(Interpreter *interpreter) {
    if (!interpreter || !interpreter->program) {
        fprintf(stderr, "Error: Invalid interpreter or program\n");
        return 1;
    }
    
    /* First pass: register all functions */
    register_all_functions(interpreter, interpreter->program);
    
    /* Second pass: execute the program */
    interpreter_eval_node(interpreter, interpreter->program);
    return 0;
}
