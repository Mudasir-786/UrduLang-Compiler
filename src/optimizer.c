#include "optimizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int is_int_str(const char *s, long *out) {
    if (!s || !*s) return 0;
    char *end = NULL;
    long v = strtol(s, &end, 10);
    if (*end == '\0') {
        if (out) *out = v;
        return 1;
    }
    return 0;
}

static int is_float_str(const char *s, double *out) {
    if (!s || !*s) return 0;
    char *end = NULL;
    double v = strtod(s, &end);
    if (*end == '\0') {
        if (out) *out = v;
        return 1;
    }
    return 0;
}

OptStats optimize_tac(IRList *ir) {
    OptStats stats = {0, 0, 0, 0, 0};
    if (!ir || !ir->code) return stats;

    stats.before_count = ir->count;

    // Pass 1: Constant Folding & Algebraic Simplification
    for (int i = 0; i < ir->count; i++) {
        Quad *q = &ir->code[i];
        long a = 0, b = 0;
        double fa = 0.0, fb = 0.0;

        int a_int = is_int_str(q->arg1, &a);
        int b_int = is_int_str(q->arg2, &b);
        int a_flt = is_float_str(q->arg1, &fa);
        int b_flt = is_float_str(q->arg2, &fb);

        // Constant Folding (Integer)
        if (a_int && b_int) {
            long res = 0;
            int folded = 1;
            if (strcmp(q->op, "+") == 0) res = a + b;
            else if (strcmp(q->op, "-") == 0) res = a - b;
            else if (strcmp(q->op, "*") == 0) res = a * b;
            else if (strcmp(q->op, "/") == 0 && b != 0) res = a / b;
            else if (strcmp(q->op, "%") == 0 && b != 0) res = a % b;
            else folded = 0;

            if (folded) {
                strcpy(q->op, "=");
                snprintf(q->arg1, sizeof(q->arg1), "%ld", res);
                q->arg2[0] = '\0';
                stats.folded_constants++;
                continue;
            }
        }
        // Constant Folding (Float)
        else if (a_flt && b_flt && (strchr(q->arg1, '.') || strchr(q->arg2, '.'))) {
            double res = 0.0;
            int folded = 1;
            if (strcmp(q->op, "+") == 0) res = fa + fb;
            else if (strcmp(q->op, "-") == 0) res = fa - fb;
            else if (strcmp(q->op, "*") == 0) res = fa * fb;
            else if (strcmp(q->op, "/") == 0 && fb != 0.0) res = fa / fb;
            else folded = 0;

            if (folded) {
                strcpy(q->op, "=");
                snprintf(q->arg1, sizeof(q->arg1), "%.4g", res);
                q->arg2[0] = '\0';
                stats.folded_constants++;
                continue;
            }
        }

        // Algebraic Identities & Strength Reduction
        if (strcmp(q->op, "+") == 0) {
            if (b_int && b == 0) {
                strcpy(q->op, "="); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            } else if (a_int && a == 0) {
                strcpy(q->op, "="); strcpy(q->arg1, q->arg2); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            }
        } else if (strcmp(q->op, "-") == 0) {
            if (b_int && b == 0) {
                strcpy(q->op, "="); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            } else if (strcmp(q->arg1, q->arg2) == 0 && q->arg1[0] != '\0') {
                strcpy(q->op, "="); strcpy(q->arg1, "0"); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            }
        } else if (strcmp(q->op, "*") == 0) {
            if ((b_int && b == 0) || (a_int && a == 0)) {
                strcpy(q->op, "="); strcpy(q->arg1, "0"); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            } else if (b_int && b == 1) {
                strcpy(q->op, "="); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            } else if (a_int && a == 1) {
                strcpy(q->op, "="); strcpy(q->arg1, q->arg2); q->arg2[0] = '\0'; stats.algebraic_simplified++;
            } else if (b_int && b == 2) {
                // Strength reduction: x * 2 -> x + x
                strcpy(q->op, "+"); strcpy(q->arg2, q->arg1); stats.algebraic_simplified++;
            }
        } else if (strcmp(q->op, "/") == 0 && b_int && b == 1) {
            strcpy(q->op, "="); q->arg2[0] = '\0'; stats.algebraic_simplified++;
        }
    }

    // Pass 2: Redundant Self-Assignment Removal (e.g., x = x)
    int write_idx = 0;
    for (int i = 0; i < ir->count; i++) {
        Quad *q = &ir->code[i];
        if (strcmp(q->op, "=") == 0 && strcmp(q->result, q->arg1) == 0) {
            stats.dead_removed++;
            continue;
        }
        if (write_idx != i) {
            ir->code[write_idx] = ir->code[i];
        }
        write_idx++;
    }
    ir->count = write_idx;
    stats.after_count = ir->count;
    return stats;
}
