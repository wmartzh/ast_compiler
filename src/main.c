#include <stdio.h>
#include <stdlib.h>
#include "headers/interpreter.h"
#include "headers/ast.h"

/* Global AST root - set by parser */
extern ASTNode *program_root;

/* Entry point for the WS compiler
 * Responsible for:
 * - Initializing the interpreter
 * - Executing the compiled AST
 * - Cleaning up resources
 */
int execute_program(ASTNode *program) {
    if (!program) {
        fprintf(stderr, "Error: No program to execute\n");
        return 1;
    }
    
    /* Create interpreter with the parsed AST */
    Interpreter *interpreter = interpreter_create(program);
    if (!interpreter) {
        fprintf(stderr, "Error: Failed to create interpreter\n");
        return 1;
    }
    
    /* Execute the program */
    int result = interpreter_execute(interpreter);
    
    /* Clean up */
    interpreter_destroy(interpreter);
    
    return result;
}
