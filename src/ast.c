#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

static ASTNode *alloc_node(ASTNodeKind kind, int line) {
    ASTNode *node = (ASTNode *)calloc(1, sizeof(ASTNode));
    if (!node) {
        fprintf(stderr, "Fatal: Out of memory allocating ASTNode\n");
        exit(1);
    }
    node->kind = kind;
    node->line = line;
    node->inferred_type = TYPE_UNKNOWN;
    return node;
}

ASTNode *ast_make_stmt_list(ASTNode *first) {
    return first;
}

ASTNode *ast_append_stmt(ASTNode *list, ASTNode *stmt) {
    if (!list) return stmt;
    if (!stmt) return list;
    ASTNode *curr = list;
    while (curr->next) {
        curr = curr->next;
    }
    curr->next = stmt;
    return list;
}

ASTNode *ast_make_decl(int line, DataType decl_type, const char *name, ASTNode *init_expr) {
    ASTNode *n = alloc_node(AST_DECL, line);
    n->decl_type = decl_type;
    strncpy(n->op, name, sizeof(n->op) - 1);
    n->left = init_expr;
    return n;
}

ASTNode *ast_make_assign(int line, const char *name, ASTNode *expr) {
    ASTNode *n = alloc_node(AST_ASSIGN, line);
    strncpy(n->op, name, sizeof(n->op) - 1);
    n->left = expr;
    return n;
}

ASTNode *ast_make_if(int line, ASTNode *cond, ASTNode *then_branch, ASTNode *else_branch) {
    ASTNode *n = alloc_node(AST_IF, line);
    n->left = cond;
    n->right = then_branch;
    n->third = else_branch;
    return n;
}

ASTNode *ast_make_while(int line, ASTNode *cond, ASTNode *body) {
    ASTNode *n = alloc_node(AST_WHILE, line);
    n->left = cond;
    n->right = body;
    return n;
}

ASTNode *ast_make_print(int line, ASTNode *expr) {
    ASTNode *n = alloc_node(AST_PRINT, line);
    n->left = expr;
    return n;
}

ASTNode *ast_make_input(int line, const char *name) {
    ASTNode *n = alloc_node(AST_INPUT, line);
    strncpy(n->op, name, sizeof(n->op) - 1);
    return n;
}

ASTNode *ast_make_block(int line, ASTNode *stmt_list) {
    ASTNode *n = alloc_node(AST_BLOCK, line);
    n->left = stmt_list;
    return n;
}

ASTNode *ast_make_binop(int line, const char *op, ASTNode *left, ASTNode *right) {
    ASTNode *n = alloc_node(AST_BINOP, line);
    strncpy(n->op, op, sizeof(n->op) - 1);
    n->left = left;
    n->right = right;
    return n;
}

ASTNode *ast_make_unop(int line, const char *op, ASTNode *operand) {
    ASTNode *n = alloc_node(AST_UNOP, line);
    strncpy(n->op, op, sizeof(n->op) - 1);
    n->left = operand;
    return n;
}

ASTNode *ast_make_id(int line, const char *name) {
    ASTNode *n = alloc_node(AST_ID, line);
    strncpy(n->op, name, sizeof(n->op) - 1);
    return n;
}

ASTNode *ast_make_int(int line, int val) {
    ASTNode *n = alloc_node(AST_INT_LIT, line);
    n->int_val = val;
    n->inferred_type = TYPE_INT;
    return n;
}

ASTNode *ast_make_float(int line, double val) {
    ASTNode *n = alloc_node(AST_FLOAT_LIT, line);
    n->float_val = val;
    n->inferred_type = TYPE_FLOAT;
    return n;
}

const char *ast_kind_name(ASTNodeKind kind) {
    switch (kind) {
        case AST_PROGRAM:   return "Program";
        case AST_STMT_LIST: return "StmtList";
        case AST_DECL:      return "VarDecl";
        case AST_ASSIGN:    return "Assign";
        case AST_IF:        return "IfStmt";
        case AST_WHILE:     return "WhileStmt";
        case AST_PRINT:     return "PrintStmt";
        case AST_INPUT:     return "InputStmt";
        case AST_BLOCK:     return "Block";
        case AST_BINOP:     return "BinaryOp";
        case AST_UNOP:      return "UnaryOp";
        case AST_ID:        return "Identifier";
        case AST_INT_LIT:   return "IntLiteral";
        case AST_FLOAT_LIT: return "FloatLiteral";
        default:            return "Unknown";
    }
}

const char *data_type_name(DataType t) {
    switch (t) {
        case TYPE_INT:     return "int";
        case TYPE_FLOAT:   return "float";
        case TYPE_BOOL:    return "bool";
        case TYPE_ERROR:   return "error";
        default:           return "inferred";
    }
}

void ast_print(ASTNode *node, int indent) {
    while (node) {
        for (int i = 0; i < indent; i++) printf("  ");
        printf("|- [%s] (Line %d)", ast_kind_name(node->kind), node->line);

        switch (node->kind) {
            case AST_DECL:
                printf(" name='%s' type=%s\n", node->op, data_type_name(node->decl_type));
                if (node->left) ast_print(node->left, indent + 1);
                break;
            case AST_ASSIGN:
                printf(" target='%s'\n", node->op);
                ast_print(node->left, indent + 1);
                break;
            case AST_IF:
                printf("\n");
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Cond:\n");
                ast_print(node->left, indent + 2);
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Then:\n");
                ast_print(node->right, indent + 2);
                if (node->third) {
                    for (int i = 0; i < indent + 1; i++) printf("  ");
                    printf("Else:\n");
                    ast_print(node->third, indent + 2);
                }
                break;
            case AST_WHILE:
                printf("\n");
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Cond:\n");
                ast_print(node->left, indent + 2);
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("Body:\n");
                ast_print(node->right, indent + 2);
                break;
            case AST_PRINT:
                printf("\n");
                ast_print(node->left, indent + 1);
                break;
            case AST_INPUT:
                printf(" target='%s'\n", node->op);
                break;
            case AST_BLOCK:
                printf("\n");
                ast_print(node->left, indent + 1);
                break;
            case AST_BINOP:
                printf(" op='%s'\n", node->op);
                ast_print(node->left, indent + 1);
                ast_print(node->right, indent + 1);
                break;
            case AST_UNOP:
                printf(" op='%s'\n", node->op);
                ast_print(node->left, indent + 1);
                break;
            case AST_ID:
                printf(" name='%s'\n", node->op);
                break;
            case AST_INT_LIT:
                printf(" val=%d\n", node->int_val);
                break;
            case AST_FLOAT_LIT:
                printf(" val=%g\n", node->float_val);
                break;
            default:
                printf("\n");
                break;
        }
        node = node->next;
    }
}

void ast_free(ASTNode *node) {
    while (node) {
        ASTNode *next = node->next;
        ast_free(node->left);
        ast_free(node->right);
        ast_free(node->third);
        free(node);
        node = next;
    }
}