#ifndef TYPE_COERCION_H
#define TYPE_COERCION_H

#include "symbols.h"

/* Type conversion and coercion utilities
 * Handles safe type conversion during variable assignment
 */
void coerce_assign_numeric(SymbolEntry *entry, DataType data_type, double value);
void coerce_assign_string(SymbolEntry *entry, DataType data_type, char* value);

#endif

