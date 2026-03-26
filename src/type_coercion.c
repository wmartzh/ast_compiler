#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "headers/type_coercion.h"
#include "headers/symbols.h"

/* Coerce and assign numeric values with type conversion */
void coerce_assign_numeric(SymbolEntry *entry, DataType data_type, double value) {
    switch (data_type) {
        case TYPE_INT:
            entry->data.i_value = (int)value;
            break;
        case TYPE_DOUBLE:
            entry->data.d_value = (double)value;
            break;
        case TYPE_CHAR:
            entry->data.c_value = (char)value;
            break;
        case TYPE_BOOL:
            entry->data.b_value = (int)value;
            break;
        case TYPE_STRING:
            fprintf(stderr, "TYPE ERROR: Cannot assign numeric value to string\n");
            break;
    }
}

/* Coerce and assign string values with type conversion */
void coerce_assign_string(SymbolEntry *entry, DataType data_type, char* value) {
    if (data_type == TYPE_STRING) {
        /* Free previous value if exists */
        if (entry->data.s_value) {
            free(entry->data.s_value);
        }
        entry->data.s_value = strdup(value);
        free(value);
    } else {
        fprintf(stderr, "TYPE ERROR: Cannot assign string to non-string variable\n");
        free(value);
    }
}
