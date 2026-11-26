#include <stdio.h>
#include <string.h>
#include "symtab.h"

SymbolEntry symbol_table[MAX_SYMBOLS];
int symbol_count = 0;
static int current_scope = 0;

void symtab_init(void) {
    symbol_count = 0;
    current_scope = 0;
}

void symtab_enter_scope(void) {
    current_scope++;
}

void symtab_exit_scope(void) {
    for (int i = symbol_count - 1; i >= 0; i--) {
        if (symbol_table[i].is_active && symbol_table[i].scope_level == current_scope) {
            symbol_table[i].is_active = 0;
        }
    }
    if (current_scope > 0) current_scope--;
}

int symtab_current_scope(void) {
    return current_scope;
}

int symtab_insert(const char *name, DataType type, int line) {
    for (int i = symbol_count - 1; i >= 0; i--) {
        if (symbol_table[i].is_active &&
            symbol_table[i].scope_level == current_scope &&
            strcmp(symbol_table[i].name, name) == 0) {
            return -1;
        }
    }
    if (symbol_count < MAX_SYMBOLS) {
        strncpy(symbol_table[symbol_count].name, name, 63);
        symbol_table[symbol_count].name[63] = '\0';
        symbol_table[symbol_count].type = type;
        symbol_table[symbol_count].scope_level = current_scope;
        symbol_table[symbol_count].line = line;
        symbol_table[symbol_count].is_active = 1;
        symbol_count++;
        return 0;
    }
    return -2;
}

SymbolEntry *symtab_lookup(const char *name) {
    for (int i = symbol_count - 1; i >= 0; i--) {
        if (symbol_table[i].is_active && strcmp(symbol_table[i].name, name) == 0) {
            return &symbol_table[i];
        }
    }
    return NULL;
}

void print_symbol_table(void) {
    printf("\n================ SYMBOL TABLE ================\n");
    printf("%-16s | %-8s | %-6s | %-6s\n", "Name", "Type", "Scope", "Line");
    printf("----------------------------------------------\n");
    for (int i = 0; i < symbol_count; i++) {
        printf("%-16s | %-8s | %-6d | %-6d\n",
               symbol_table[i].name,
               data_type_name(symbol_table[i].type),
               symbol_table[i].scope_level,
               symbol_table[i].line);
    }
    printf("==============================================\n");
}
