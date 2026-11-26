#include <stdio.h>
#include <string.h>
#include "semantic.h"
#include "symtab.h"
#include "tokens.h"

static void sem_error(int line, const char *msg) {
    char formatted[256];
    snprintf(formatted, sizeof(formatted), "Line %d: %s", line, msg);
    record_error(line, "Semantic", formatted);
}

static DataType analyze_expr(ASTNode *expr) {
    if (!expr) return TYPE_UNKNOWN;

    switch (expr->kind) {
        case AST_INT_LIT:
            expr->inferred_type = TYPE_INT;
            return TYPE_INT;
        case AST_FLOAT_LIT:
            expr->inferred_type = TYPE_FLOAT;
            return TYPE_FLOAT;
        case AST_ID: {
            SymbolEntry *sym = symtab_lookup(expr->op);
            if (!sym) {
                char msg[128];
                snprintf(msg, sizeof(msg), "variable '%s' is not declared", expr->op);
                sem_error(expr->line, msg);
                expr->inferred_type = TYPE_ERROR;
                return TYPE_ERROR;
            }
            expr->inferred_type = sym->type;
            return sym->type;
        }
        case AST_UNOP: {
            DataType t = analyze_expr(expr->left);
            if (t == TYPE_ERROR) { expr->inferred_type = TYPE_ERROR; return TYPE_ERROR; }
            if (strcmp(expr->op, "!") == 0) { expr->inferred_type = TYPE_BOOL; return TYPE_BOOL; }
            expr->inferred_type = t;
            return t;
        }
        case AST_BINOP: {
            DataType lt = analyze_expr(expr->left);
            DataType rt = analyze_expr(expr->right);
            if (lt == TYPE_ERROR || rt == TYPE_ERROR) { expr->inferred_type = TYPE_ERROR; return TYPE_ERROR; }
            if (strcmp(expr->op, "%") == 0) {
                if (lt != TYPE_INT || rt != TYPE_INT) {
                    sem_error(expr->line, "operator '%' requires integer operands");
                    expr->inferred_type = TYPE_ERROR;
                    return TYPE_ERROR;
                }
                expr->inferred_type = TYPE_INT;
                return TYPE_INT;
            }
            if (strcmp(expr->op, "&&") == 0 || strcmp(expr->op, "||") == 0 ||
                strcmp(expr->op, "<") == 0  || strcmp(expr->op, ">") == 0  ||
                strcmp(expr->op, "<=") == 0 || strcmp(expr->op, ">=") == 0 ||
                strcmp(expr->op, "==") == 0 || strcmp(expr->op, "!=") == 0) {
                expr->inferred_type = TYPE_BOOL;
                return TYPE_BOOL;
            }
            if (lt == TYPE_FLOAT || rt == TYPE_FLOAT) {
                expr->inferred_type = TYPE_FLOAT;
                return TYPE_FLOAT;
            }
            expr->inferred_type = TYPE_INT;
            return TYPE_INT;
        }
        default:
            return TYPE_UNKNOWN;
    }
}

static void analyze_stmt(ASTNode *node) {
    while (node) {
        switch (node->kind) {
            case AST_DECL: {
                DataType init_type = node->left ? analyze_expr(node->left) : TYPE_UNKNOWN;
                DataType final_type = node->decl_type;
                if (final_type == TYPE_UNKNOWN) {
                    final_type = (init_type == TYPE_FLOAT) ? TYPE_FLOAT : TYPE_INT;
                } else if (init_type != TYPE_UNKNOWN && init_type != TYPE_ERROR) {
                    if (final_type == TYPE_INT && init_type == TYPE_FLOAT) {
                        char msg[128];
                        snprintf(msg, sizeof(msg), "type mismatch in declaration of '%s' (cannot assign float to int)", node->op);
                        sem_error(node->line, msg);
                    }
                }
                node->decl_type = final_type;
                node->inferred_type = final_type;
                if (symtab_insert(node->op, final_type, node->line) == -1) {
                    char msg[128];
                    snprintf(msg, sizeof(msg), "variable '%s' is already declared in this scope", node->op);
                    sem_error(node->line, msg);
                }
                break;
            }
            case AST_ASSIGN: {
                SymbolEntry *sym = symtab_lookup(node->op);
                DataType rhs_type = analyze_expr(node->left);
                if (!sym) {
                    char msg[128];
                    snprintf(msg, sizeof(msg), "variable '%s' is not declared", node->op);
                    sem_error(node->line, msg);
                } else if (rhs_type != TYPE_ERROR) {
                    if (sym->type == TYPE_INT && rhs_type == TYPE_FLOAT) {
                        char msg[128];
                        snprintf(msg, sizeof(msg), "type mismatch assigning float to int variable '%s'", node->op);
                        sem_error(node->line, msg);
                    }
                    node->inferred_type = sym->type;
                }
                break;
            }
            case AST_IF:
                analyze_expr(node->left);
                analyze_stmt(node->right);
                if (node->third) analyze_stmt(node->third);
                break;
            case AST_WHILE:
                analyze_expr(node->left);
                analyze_stmt(node->right);
                break;
            case AST_PRINT:
                analyze_expr(node->left);
                break;
            case AST_INPUT: {
                SymbolEntry *sym = symtab_lookup(node->op);
                if (!sym) {
                    char msg[128];
                    snprintf(msg, sizeof(msg), "variable '%s' is not declared", node->op);
                    sem_error(node->line, msg);
                } else {
                    node->inferred_type = sym->type;
                }
                break;
            }
            case AST_BLOCK:
                symtab_enter_scope();
                analyze_stmt(node->left);
                symtab_exit_scope();
                break;
            default:
                break;
        }
        node = node->next;
    }
}

void semantic_analyze(ASTNode *root) {
    symtab_init();
    analyze_stmt(root);
}
