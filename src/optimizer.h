#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "ir.h"

typedef struct {
    int folded_constants;
    int algebraic_simplified;
    int dead_removed;
    int before_count;
    int after_count;
} OptStats;

OptStats optimize_tac(IRList *ir);

#endif
