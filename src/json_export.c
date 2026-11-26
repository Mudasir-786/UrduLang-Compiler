#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json_export.h"
#include "tokens.h"
#include "symtab.h"
#include "ir.h"
#include "interp.h"

static void write_escaped_json_str(FILE *fp, const char *s) {
    fputc('"', fp);
    if (s) {
        for (const char *p = s; *p; p++) {
            switch (*p) {
                case '"':  fprintf(fp, "\\\""); break;
                case '\\': fprintf(fp, "\\\\"); break;
                case '\n': fprintf(fp, "\\n");  break;
                case '\r': fprintf(fp, "\\r");  break;
                case '\t': fprintf(fp, "\\t");  break;
                default:
                    if ((unsigned char)*p >= 32) {
                        fputc(*p, fp);
                    }
                    break;
            }
        }
    }
    fputc('"', fp);
}

static void write_ast_node_json(FILE *fp, ASTNode *node, int indent) {
    if (!node) {
        fprintf(fp, "null");
        return;
    }

    char label[128];
    switch (node->kind) {
        case AST_DECL:
            snprintf(label, sizeof(label), "VarDecl (%s %s)", data_type_name(node->decl_type), node->op);
            break;
        case AST_ASSIGN:
            snprintf(label, sizeof(label), "Assign (%s = ...)", node->op);
            break;
        case AST_IF:
            snprintf(label, sizeof(label), "IfStmt (agar)");
            break;
        case AST_WHILE:
            snprintf(label, sizeof(label), "WhileStmt (jab_tak)");
            break;
        case AST_PRINT:
            snprintf(label, sizeof(label), "PrintStmt (likho)");
            break;
        case AST_INPUT:
            snprintf(label, sizeof(label), "InputStmt (parho %s)", node->op);
            break;
        case AST_BLOCK:
            snprintf(label, sizeof(label), "Block { }");
            break;
        case AST_BINOP:
            snprintf(label, sizeof(label), "BinaryOp (%s) [%s]", node->op, data_type_name(node->inferred_type));
            break;
        case AST_UNOP:
            snprintf(label, sizeof(label), "UnaryOp (%s)", node->op);
            break;
        case AST_ID:
            snprintf(label, sizeof(label), "ID (%s : %s)", node->op, data_type_name(node->inferred_type));
            break;
        case AST_INT_LIT:
            snprintf(label, sizeof(label), "IntLit (%d)", node->int_val);
            break;
        case AST_FLOAT_LIT:
            snprintf(label, sizeof(label), "FloatLit (%g)", node->float_val);
            break;
        default:
            snprintf(label, sizeof(label), "%s", ast_kind_name(node->kind));
            break;
    }

    fprintf(fp, "{\n");
    for (int i = 0; i < indent + 2; i++) fputc(' ', fp);
    fprintf(fp, "\"kind\": ");
    write_escaped_json_str(fp, ast_kind_name(node->kind));
    fprintf(fp, ",\n");

    for (int i = 0; i < indent + 2; i++) fputc(' ', fp);
    fprintf(fp, "\"label\": ");
    write_escaped_json_str(fp, label);
    fprintf(fp, ",\n");

    for (int i = 0; i < indent + 2; i++) fputc(' ', fp);
    fprintf(fp, "\"line\": %d,\n", node->line);

    for (int i = 0; i < indent + 2; i++) fputc(' ', fp);
    fprintf(fp, "\"children\": [");

    int first_child = 1;
    ASTNode *kids[3] = { node->left, node->right, node->third };
    for (int k = 0; k < 3; k++) {
        ASTNode *curr = kids[k];
        while (curr) {
            if (!first_child) fprintf(fp, ",");
            fprintf(fp, "\n");
            for (int i = 0; i < indent + 4; i++) fputc(' ', fp);
            write_ast_node_json(fp, curr, indent + 4);
            first_child = 0;
            curr = curr->next;
        }
    }

    if (!first_child) {
        fprintf(fp, "\n");
        for (int i = 0; i < indent + 2; i++) fputc(' ', fp);
    }
    fprintf(fp, "]\n");
    for (int i = 0; i < indent; i++) fputc(' ', fp);
    fprintf(fp, "}");
}

void export_compiler_json(const char *json_path, const char *source_code, ASTNode *ast_root) {
    FILE *fp = fopen(json_path, "w");
    if (!fp) {
        perror("Failed to write JSON output");
        return;
    }

    fprintf(fp, "{\n");

    /* 1. Source Code */
    fprintf(fp, "  \"source\": ");
    write_escaped_json_str(fp, source_code);
    fprintf(fp, ",\n");

    /* 2. Tokens */
    fprintf(fp, "  \"tokens\": [\n");
    for (int i = 0; i < token_count; i++) {
        fprintf(fp, "    {\"line\": %d, \"token\": ", token_table[i].line);
        write_escaped_json_str(fp, token_table[i].token_name);
        fprintf(fp, ", \"lexeme\": ");
        write_escaped_json_str(fp, token_table[i].lexeme);
        fprintf(fp, "}%s\n", (i + 1 < token_count) ? "," : "");
    }
    fprintf(fp, "  ],\n");

    /* 3. AST Root List */
    fprintf(fp, "  \"ast\": [\n");
    ASTNode *curr = ast_root;
    int first = 1;
    while (curr) {
        if (!first) fprintf(fp, ",\n");
        fprintf(fp, "    ");
        write_ast_node_json(fp, curr, 4);
        first = 0;
        curr = curr->next;
    }
    fprintf(fp, "\n  ],\n");

    /* 4. Symbol Table */
    fprintf(fp, "  \"symbols\": [\n");
    for (int i = 0; i < symbol_count; i++) {
        fprintf(fp, "    {\"name\": ");
        write_escaped_json_str(fp, symbol_table[i].name);
        fprintf(fp, ", \"type\": ");
        write_escaped_json_str(fp, data_type_name(symbol_table[i].type));
        fprintf(fp, ", \"scope\": %d, \"line\": %d}%s\n",
                symbol_table[i].scope_level,
                symbol_table[i].line,
                (i + 1 < symbol_count) ? "," : "");
    }
    fprintf(fp, "  ],\n");

    /* 5. Three-Address Code (TAC) */
    fprintf(fp, "  \"tac\": [\n");
    for (int i = 0; i < quad_count; i++) {
        fprintf(fp, "    {\"index\": %d, \"op\": ", i);
        write_escaped_json_str(fp, tac_table[i].op);
        fprintf(fp, ", \"arg1\": ");
        write_escaped_json_str(fp, tac_table[i].arg1);
        fprintf(fp, ", \"arg2\": ");
        write_escaped_json_str(fp, tac_table[i].arg2);
        fprintf(fp, ", \"result\": ");
        write_escaped_json_str(fp, tac_table[i].result);
        fprintf(fp, "}%s\n", (i + 1 < quad_count) ? "," : "");
    }
    fprintf(fp, "  ],\n");

    /* 6. Program Output */
    fprintf(fp, "  \"output\": ");
    write_escaped_json_str(fp, program_output);
    fprintf(fp, ",\n");

    /* 7. Errors */
    fprintf(fp, "  \"errors\": [\n");
    for (int i = 0; i < error_count; i++) {
        fprintf(fp, "    {\"line\": %d, \"phase\": ", error_table[i].line);
        write_escaped_json_str(fp, error_table[i].phase);
        fprintf(fp, ", \"message\": ");
        write_escaped_json_str(fp, error_table[i].message);
        fprintf(fp, "}%s\n", (i + 1 < error_count) ? "," : "");
    }
    fprintf(fp, "  ]\n");

    fprintf(fp, "}\n");
    fclose(fp);
}
