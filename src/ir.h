#ifndef IR_H
#define IR_H

#include "ast.h"

#define MAX_QUADS 2048

typedef struct {
    char op[16];
    char arg1[64];
    char arg2[64];
    char result[64];
} Quadruple;

extern Quadruple tac_table[MAX_QUADS];
extern int quad_count;

void ir_generate(ASTNode *root);
void print_tac_table(void);

#endif
