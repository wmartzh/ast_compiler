#include "headers/scope.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Create a new scope */
static Scope *scope_create(const char *name, Scope *parent) {
    Scope *scope = (Scope *)malloc(sizeof(Scope));
    if (!scope) {
        fprintf(stderr, "Error: Memory allocation failed for scope\n");
        exit(1);
    }
    scope->symbols = NULL;
    scope->parent = parent;
    scope->scope_name = strdup(name ? name : "anonymous");
    return scope;
}

/* Free a scope and its symbols */
static void scope_free(Scope *scope) {
    if (!scope) return;
    
    /* Free all symbols in this scope */
    SymbolEntry *current = scope->symbols;
    while (current) {
        SymbolEntry *next = current->next;
        if (current->identifier) free(current->identifier);
        if (current->data_type == TYPE_STRING && current->data.s_value) {
            free(current->data.s_value);
        }
        free(current);
        current = next;
    }
    
    free(scope->scope_name);
    free(scope);
}

/* Create scope manager with global scope */
ScopeManager *scope_manager_create(void) {
    ScopeManager *manager = (ScopeManager *)malloc(sizeof(ScopeManager));
    if (!manager) {
        fprintf(stderr, "Error: Memory allocation failed for scope manager\n");
        exit(1);
    }
    manager->global = scope_create("global", NULL);
    manager->current = manager->global;
    return manager;
}

/* Destroy scope manager */
void scope_manager_destroy(ScopeManager *manager) {
    if (!manager) return;
    
    /* Free all scopes by traversing up */
    Scope *scope = manager->current;
    while (scope && scope->parent) {
        Scope *parent = scope->parent;
        scope_free(scope);
        scope = parent;
    }
    
    if (manager->global) {
        scope_free(manager->global);
    }
    
    free(manager);
}

/* Push new scope onto stack */
void scope_manager_push(ScopeManager *manager, const char *scope_name) {
    Scope *new_scope = scope_create(scope_name, manager->current);
    manager->current = new_scope;
}

/* Pop scope from stack */
void scope_manager_pop(ScopeManager *manager) {
    if (!manager || !manager->current || !manager->current->parent) {
        fprintf(stderr, "Error: Cannot pop global scope\n");
        return;
    }
    
    Scope *old_scope = manager->current;
    manager->current = old_scope->parent;
    scope_free(old_scope);
}

/* Define symbol in current scope */
SymbolEntry *scope_manager_define(ScopeManager *manager, const char *name) {
    if (!manager || !manager->current) return NULL;
    
    /* Check if already defined in current scope */
    SymbolEntry *existing = scope_manager_lookup_local(manager, name);
    if (existing) {
        fprintf(stderr, "Error: Symbol '%s' already defined in this scope\n", name);
        return existing;
    }
    
    /* Create new entry */
    SymbolEntry *entry = (SymbolEntry *)malloc(sizeof(SymbolEntry));
    if (!entry) {
        fprintf(stderr, "Error: Memory allocation failed for symbol\n");
        exit(1);
    }
    
    entry->identifier = strdup(name);
    entry->data_type = TYPE_INT;  /* Default type */
    entry->next = manager->current->symbols;
    manager->current->symbols = entry;
    
    return entry;
}

/* Lookup symbol in current and parent scopes */
SymbolEntry *scope_manager_lookup(ScopeManager *manager, const char *name) {
    if (!manager || !manager->current) return NULL;
    
    Scope *scope = manager->current;
    while (scope) {
        SymbolEntry *entry = scope->symbols;
        while (entry) {
            if (strcmp(entry->identifier, name) == 0) {
                return entry;
            }
            entry = entry->next;
        }
        scope = scope->parent;
    }
    
    return NULL;
}

/* Lookup symbol only in current scope */
SymbolEntry *scope_manager_lookup_local(ScopeManager *manager, const char *name) {
    if (!manager || !manager->current) return NULL;
    
    SymbolEntry *entry = manager->current->symbols;
    while (entry) {
        if (strcmp(entry->identifier, name) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    
    return NULL;
}

/* Get global scope */
Scope *scope_manager_get_global(ScopeManager *manager) {
    return manager ? manager->global : NULL;
}
