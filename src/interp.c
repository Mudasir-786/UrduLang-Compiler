#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "interp.h"
#include "ir.h"
#include "symtab.h"
#include "tokens.h"

#define MAX_MEM_SLOTS 1024

typedef struct {
    char name[64];
    double val;
    int is_float;
} MemSlot;

static MemSlot memory[MAX_MEM_SLOTS];
static int mem_count = 0;

char program_output[MAX_OUTPUT_LEN];

static void append_output(const char *str) {
    size_t cur = strlen(program_output);
    size_t add = strlen(str);
    if (cur + add + 1 < MAX_OUTPUT_LEN) {
        strcat(program_output, str);
    }
}

static MemSlot *get_slot(const char *name) {
    for (int i = 0; i < mem_count; i++) {
        if (strcmp(memory[i].name, name) == 0) {
            return &memory[i];
        }
    }
    if (mem_count < MAX_MEM_SLOTS) {
        strncpy(memory[mem_count].name, name, 63);
        memory[mem_count].name[63] = '\0';
        memory[mem_count].val = 0.0;
        /* Check symbol table ke variable ki type float hai ya int */
        memory[mem_count].is_float = 0;
        for (int s = 0; s < symbol_count; s++) {
            if (strcmp(symbol_table[s].name, name) == 0 && symbol_table[s].type == TYPE_FLOAT) {
                memory[mem_count].is_float = 1;
                break;
            }
        }
        return &memory[mem_count++];
    }
    return NULL;
}

static int is_number_literal(const char *s, double *out_val, int *out_is_float) {
    if (!s || s[0] == '\0' || strcmp(s, "-") == 0) return 0;
    char *endptr = NULL;
    double v = strtod(s, &endptr);
    if (endptr != s && *endptr == '\0') {
        *out_val = v;
        *out_is_float = (strchr(s, '.') != NULL) ? 1 : 0;
        return 1;
    }
    return 0;
}

static double eval_operand(const char *arg, int *is_flt) {
    double lit = 0.0;
    int flt = 0;
    if (is_number_literal(arg, &lit, &flt)) {
        if (is_flt) *is_flt = flt;
        return lit;
    }
    MemSlot *slot = get_slot(arg);
    if (slot) {
        if (is_flt) *is_flt = slot->is_float;
        return slot->val;
    }
    if (is_flt) *is_flt = 0;
    return 0.0;
}

static int find_label(const char *label_name) {
    for (int i = 0; i < quad_count; i++) {
        if (strcmp(tac_table[i].op, "LABEL") == 0 &&
            strcmp(tac_table[i].result, label_name) == 0) {
            return i;
        }
    }
    return -1;
}

void ir_execute(void) {
    mem_count = 0;
    program_output[0] = '\0';

    int pc = 0;
    int step_guard = 0;
    const int MAX_STEPS = 100000; /* Infinite loop protection */

    printf("\n================ PROGRAM OUTPUT ================\n");

    while (pc < quad_count) {
        if (++step_guard > MAX_STEPS) {
            record_error(0, "Runtime", "Infinite loop detected (max execution steps exceeded)");
            break;
        }

        Quadruple *q = &tac_table[pc];

        if (strcmp(q->op, "LABEL") == 0) {
            pc++;
            continue;
        }

        if (strcmp(q->op, "GOTO") == 0) {
            int target = find_label(q->result);
            if (target < 0) {
                record_error(0, "Runtime", "Jump target label not found");
                break;
            }
            pc = target;
            continue;
        }

        if (strcmp(q->op, "IFFALSE") == 0) {
            double cond = eval_operand(q->arg1, NULL);
            if (cond == 0.0) {
                int target = find_label(q->result);
                if (target < 0) {
                    record_error(0, "Runtime", "Conditional jump label not found");
                    break;
                }
                pc = target;
                continue;
            }
            pc++;
            continue;
        }

        if (strcmp(q->op, "PRINT") == 0) {
            int is_flt = 0;
            double v = eval_operand(q->arg1, &is_flt);
            char line_buf[64];
            if (is_flt) {
                snprintf(line_buf, sizeof(line_buf), "%g\n", v);
            } else {
                snprintf(line_buf, sizeof(line_buf), "%d\n", (int)v);
            }
            printf("%s", line_buf);
            append_output(line_buf);
            pc++;
            continue;
        }

        if (strcmp(q->op, "READ") == 0) {
            MemSlot *dst = get_slot(q->result);
            if (dst) {
                printf("Enter value for %s: ", q->result);
                fflush(stdout);
                double inp = 0.0;
                if (scanf("%lf", &inp) == 1) {
                    dst->val = dst->is_float ? inp : (double)((int)inp);
                }
            }
            pc++;
            continue;
        }

        if (strcmp(q->op, "=") == 0) {
            int src_flt = 0;
            double v = eval_operand(q->arg1, &src_flt);
            MemSlot *dst = get_slot(q->result);
            if (dst) {
                /* Agar temporary hai toh source ki floatness inherit kare */
                if (q->result[0] == 't' && isdigit((unsigned char)q->result[1])) {
                    dst->is_float = src_flt;
                }
                dst->val = dst->is_float ? v : (double)((int)v);
            }
            pc++;
            continue;
        }

        if (strcmp(q->op, "UMINUS") == 0) {
            int flt = 0;
            double v = eval_operand(q->arg1, &flt);
            MemSlot *dst = get_slot(q->result);
            if (dst) {
                dst->is_float = flt;
                dst->val = -v;
            }
            pc++;
            continue;
        }

        if (strcmp(q->op, "NOT") == 0) {
            double v = eval_operand(q->arg1, NULL);
            MemSlot *dst = get_slot(q->result);
            if (dst) {
                dst->is_float = 0;
                dst->val = (v == 0.0) ? 1.0 : 0.0;
            }
            pc++;
            continue;
        }

        /* Binary operations */
        int lf = 0, rf = 0;
        double a = eval_operand(q->arg1, &lf);
        double b = eval_operand(q->arg2, &rf);
        int res_flt = (lf || rf) ? 1 : 0;
        double res = 0.0;

        if (strcmp(q->op, "+") == 0)       res = a + b;
        else if (strcmp(q->op, "-") == 0)  res = a - b;
        else if (strcmp(q->op, "*") == 0)  res = a * b;
        else if (strcmp(q->op, "/") == 0) {
            if (b == 0.0) {
                record_error(0, "Runtime", "Division by zero");
                break;
            }
            res = res_flt ? (a / b) : (double)((int)a / (int)b);
        }
        else if (strcmp(q->op, "%") == 0) {
            if ((int)b == 0) {
                record_error(0, "Runtime", "Modulo by zero");
                break;
            }
            res = (double)((int)a % (int)b);
            res_flt = 0;
        }
        else if (strcmp(q->op, "<") == 0)  { res = (a < b)  ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, ">") == 0)  { res = (a > b)  ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, "<=") == 0) { res = (a <= b) ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, ">=") == 0) { res = (a >= b) ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, "==") == 0) { res = (a == b) ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, "!=") == 0) { res = (a != b) ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, "&&") == 0) { res = (a != 0.0 && b != 0.0) ? 1.0 : 0.0; res_flt = 0; }
        else if (strcmp(q->op, "||") == 0) { res = (a != 0.0 || b != 0.0) ? 1.0 : 0.0; res_flt = 0; }

        MemSlot *dst = get_slot(q->result);
        if (dst) {
            dst->is_float = res_flt;
            dst->val = res_flt ? res : (double)((int)res);
        }
        pc++;
    }

    printf("================================================\n");
}
