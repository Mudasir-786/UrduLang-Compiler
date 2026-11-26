#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ir.h"

Quadruple tac_table[MAX_QUADS];
int quad_count = 0;

static int temp_counter = 0;
static int label_counter = 0;
static int scope_id_counter = 0;

typedef struct {
    char orig_name[64];
    char scoped_name[80];
    int depth;
} IRVarScope;

static IRVarScope var_stack[512];
static int var_stack_top = 0;
static int current_depth = 0;

static void ir_enter_scope(void) {
    current_depth++;
    scope_id_counter++;
}

static void ir_exit_scope(void) {
    while (var_stack_top > 0 && var_stack[var_stack_top - 1].depth == current_depth) {
        var_stack_top--;
    }
    if (current_depth > 0) current_depth--;
}

static const char *ir_bind_var(const char *name, char *buf, size_t size) {
    if (current_depth == 0) {
        snprintf(buf, size, "%s", name);
    } else {
        snprintf(buf, size, "%s_s%d", name, scope_id_counter);
    }
    if (var_stack_top < 512) {
        strncpy(var_stack[var_stack_top].orig_name, name, 63);
        var_stack[var_stack_top].orig_name[63] = '\0';
        strncpy(var_stack[var_stack_top].scoped_name, buf, 79);
        var_stack[var_stack_top].scoped_name[79] = '\0';
        var_stack[var_stack_top].depth = current_depth;
        var_stack_top++;
    }
    return buf;
}

static void ir_resolve_var(const char *name, char *buf, size_t size) {
    for (int i = var_stack_top - 1; i >= 0; i--) {
        if (strcmp(var_stack[i].orig_name, name) == 0) {
            snprintf(buf, size, "%s", var_stack[i].scoped_name);
            return;
        }
    }
    snprintf(buf, size, "%s", name);
}

static void new_temp(char *buf, size_t size) {
    snprintf(buf, size, "t%d", temp_counter++);
}

static void new_label(char *buf, size_t size) {
    snprintf(buf, size, "L%d", label_counter++);
}

static void emit(const char *op, const char *arg1, const char *arg2, const char *result) {
    if (quad_count < MAX_QUADS) {
        strncpy(tac_table[quad_count].op, op, 15);
        tac_table[quad_count].op[15] = '\0';
        strncpy(tac_table[quad_count].arg1, arg1 ? arg1 : "-", 63);
        tac_table[quad_count].arg1[63] = '\0';
        strncpy(tac_table[quad_count].arg2, arg2 ? arg2 : "-", 63);
        tac_table[quad_count].arg2[63] = '\0';
        strncpy(tac_table[quad_count].result, result ? result : "-", 63);
        tac_table[quad_count].result[63] = '\0';
        quad_count++;
    }
}

static void gen_expr(ASTNode *expr, char *out_place, size_t size) {
    if (!expr) {
        strncpy(out_place, "0", size);
        return;
    }

    switch (expr->kind) {
        case AST_INT_LIT:
            snprintf(out_place, size, "%d", expr->int_val);
            break;

        case AST_FLOAT_LIT:
            snprintf(out_place, size, "%g", expr->float_val);
            break;

        case AST_ID:
            ir_resolve_var(expr->op, out_place, size);
            break;

        case AST_UNOP: {
            char operand[64], temp[32];
            gen_expr(expr->left, operand, sizeof(operand));
            new_temp(temp, sizeof(temp));
            if (strcmp(expr->op, "-") == 0) {
                emit("UMINUS", operand, "-", temp);
            } else {
                emit("NOT", operand, "-", temp);
            }
            strncpy(out_place, temp, size);
            break;
        }

        case AST_BINOP: {
            char lhs[64], rhs[64], temp[32];
            gen_expr(expr->left, lhs, sizeof(lhs));
            gen_expr(expr->right, rhs, sizeof(rhs));
            new_temp(temp, sizeof(temp));
            emit(expr->op, lhs, rhs, temp);
            strncpy(out_place, temp, size);
            break;
        }

        default:
            strncpy(out_place, "0", size);
            break;
    }
}

static void gen_stmt(ASTNode *node) {
    while (node) {
        switch (node->kind) {
            case AST_DECL: {
                char rhs[64], target[80];
                if (node->left) {
                    gen_expr(node->left, rhs, sizeof(rhs));
                } else {
                    strcpy(rhs, "0");
                }
                ir_bind_var(node->op, target, sizeof(target));
                emit("=", rhs, "-", target);
                break;
            }

            case AST_ASSIGN: {
                char rhs[64], target[80];
                gen_expr(node->left, rhs, sizeof(rhs));
                ir_resolve_var(node->op, target, sizeof(target));
                emit("=", rhs, "-", target);
                break;
            }

            case AST_IF: {
                char cond[64], label_else[32], label_end[32];
                gen_expr(node->left, cond, sizeof(cond));
                new_label(label_else, sizeof(label_else));

                if (node->third) {
                    new_label(label_end, sizeof(label_end));
                    emit("IFFALSE", cond, "-", label_else);
                    gen_stmt(node->right);
                    emit("GOTO", "-", "-", label_end);
                    emit("LABEL", "-", "-", label_else);
                    gen_stmt(node->third);
                    emit("LABEL", "-", "-", label_end);
                } else {
                    emit("IFFALSE", cond, "-", label_else);
                    gen_stmt(node->right);
                    emit("LABEL", "-", "-", label_else);
                }
                break;
            }

            case AST_WHILE: {
                char cond[64], label_start[32], label_end[32];
                new_label(label_start, sizeof(label_start));
                new_label(label_end, sizeof(label_end));

                emit("LABEL", "-", "-", label_start);
                gen_expr(node->left, cond, sizeof(cond));
                emit("IFFALSE", cond, "-", label_end);
                gen_stmt(node->right);
                emit("GOTO", "-", "-", label_start);
                emit("LABEL", "-", "-", label_end);
                break;
            }

            case AST_PRINT: {
                char val[64];
                gen_expr(node->left, val, sizeof(val));
                emit("PRINT", val, "-", "-");
                break;
            }

            case AST_INPUT: {
                char target[80];
                ir_resolve_var(node->op, target, sizeof(target));
                emit("READ", "-", "-", target);
                break;
            }

            case AST_BLOCK: {
                ir_enter_scope();
                gen_stmt(node->left);
                ir_exit_scope();
                break;
            }

            default:
                break;
        }
        node = node->next;
    }
}

void ir_generate(ASTNode *root) {
    quad_count = 0;
    temp_counter = 0;
    label_counter = 0;
    scope_id_counter = 0;
    var_stack_top = 0;
    current_depth = 0;
    gen_stmt(root);
}

void print_tac_table(void) {
    printf("\n================ THREE-ADDRESS CODE (QUADRUPLES) ================\n");
    printf("%-5s | %-10s | %-12s | %-12s | %-12s\n", "#", "Op", "Arg1", "Arg2", "Result");
    printf("-----------------------------------------------------------------\n");
    for (int i = 0; i < quad_count; i++) {
        printf("%-5d | %-10s | %-12s | %-12s | %-12s\n",
               i,
               tac_table[i].op,
               tac_table[i].arg1,
               tac_table[i].arg2,
               tac_table[i].result);
    }
    printf("=================================================================\n");
}
