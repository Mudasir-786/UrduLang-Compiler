#ifndef SYMTAB_H
#define SYMTAB_H

#include "ast.h"

#define MAX_SYMBOLS 512

typedef struct {
    char name[64];
    DataType type;
    int scope_level;
    int line;
    int is_active;
} SymbolEntry;

extern SymbolEntry symbol_table[MAX_SYMBOLS];
extern int symbol_count;

void symtab_init(void);
void symtab_enter_scope(void);
void symtab_exit_scope(void);
int  symtab_current_scope(void);
int  symtab_insert(const char *name, DataType type, int line);
SymbolEntry *symtab_lookup(const char *name);
void print_symbol_table(void);

#endif
