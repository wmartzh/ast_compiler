# WS Compiler - Makefile
# Builds the WebAssembly-like compiler with AST and scope management

TARGET = ws_compiler

## Source Files
LEX_SRC = lexer.l
YAC_SRC = parser.y

# Source files in src/
SRC_DIR = src
SYM_SRC = $(SRC_DIR)/symbols.c
AST_SRC = $(SRC_DIR)/ast.c
SCOPE_SRC = $(SRC_DIR)/scope.c
INTERPRETER_SRC = $(SRC_DIR)/interpreter.c
TYPE_COERCION_SRC = $(SRC_DIR)/type_coercion.c
MAIN_SRC = $(SRC_DIR)/main.c

## Generated Files
LEX_OUT = lex.yy.c
YAC_OUT = y.tab.c
YAC_HDR = y.tab.h

## Compiler Settings
CC = gcc
LEX = flex
YAC = yacc -d
CFLAGS = -Wall -Isrc/headers

## Build Rules

# 1. Link all object files to create executable
$(TARGET): $(YAC_OUT) $(LEX_OUT) $(SYM_SRC) $(AST_SRC) $(SCOPE_SRC) $(INTERPRETER_SRC) $(TYPE_COERCION_SRC) $(MAIN_SRC)
	$(CC) $(CFLAGS) $(YAC_OUT) $(LEX_OUT) $(SYM_SRC) $(AST_SRC) $(SCOPE_SRC) $(INTERPRETER_SRC) $(TYPE_COERCION_SRC) $(MAIN_SRC) -o $(TARGET)

# 2. Generate Lexer C code (depends on Parser header)
$(LEX_OUT): $(LEX_SRC) $(YAC_HDR)
	$(LEX) $(LEX_SRC)

# 3. Generate Parser C code and Header
$(YAC_OUT) $(YAC_HDR): $(YAC_SRC)
	$(YAC) $(YAC_SRC)

## Utility Targets

clean:
	rm -f $(TARGET) $(LEX_OUT) $(YAC_OUT) $(YAC_HDR)

run: $(TARGET)
	./$(TARGET) source.ws

.PHONY: clean run
