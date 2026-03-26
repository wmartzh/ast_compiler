#ifndef SCOPE_H
#define SCOPE_H

#include "symbols.h"

/* Scope represents a function or block scope */
typedef struct Scope {
    SymbolEntry *symbols;      /* Local symbols in this scope */
    struct Scope *parent;      /* Parent scope (for nested scopes) */
    char *scope_name;          /* For debugging */
} Scope;

/* Scope Manager */
typedef struct {
    Scope *current;            /* Current active scope */
    Scope *global;             /* Global scope reference */
} ScopeManager;

/* Initialization & Cleanup */
ScopeManager *scope_manager_create(void);
void scope_manager_destroy(ScopeManager *manager);

/* Scope Operations */
void scope_manager_push(ScopeManager *manager, const char *scope_name);
void scope_manager_pop(ScopeManager *manager);

/* Symbol Operations within scope */
SymbolEntry *scope_manager_define(ScopeManager *manager, const char *name);
SymbolEntry *scope_manager_lookup(ScopeManager *manager, const char *name);
SymbolEntry *scope_manager_lookup_local(ScopeManager *manager, const char *name);

/* Helpers */
Scope *scope_manager_get_global(ScopeManager *manager);

#endif // SCOPE_H
