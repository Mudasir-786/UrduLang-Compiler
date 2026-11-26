#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "tokens.h"
#include "symtab.h"
#include "semantic.h"
#include "ir.h"
#include "interp.h"
#include "json_export.h"

extern int yyparse(void);
extern FILE *yyin;
extern ASTNode *ast_root;

static char *read_entire_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = (char *)malloc(sz + 1);
    if (buf) {
        size_t n = fread(buf, 1, sz, f);
        buf[n] = '\0';
    }
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source.urdu> [output.json]\n", argv[0]);
        return 1;
    }

    const char *src_path = argv[1];
    const char *json_path = (argc >= 3) ? argv[2] : "output.json";

    char *source_code = read_entire_file(src_path);
    if (!source_code) {
        perror("Error reading source file");
        return 1;
    }

    yyin = fopen(src_path, "r");
    if (!yyin) {
        perror("Error opening source file");
        free(source_code);
        return 1;
    }

    printf("=== Compiling %s ===\n", src_path);

    /* Phase 1 & 2: Lexical & Syntax Analysis */
    yyparse();
    fclose(yyin);

    print_token_table();

    if (ast_root) {
        printf("\n================ ABSTRACT SYNTAX TREE ================\n");
        ast_print(ast_root, 0);
        printf("======================================================\n");
    }

    /* Phase 3: Semantic Analysis */
    if (ast_root && error_count == 0) {
        semantic_analyze(ast_root);
        print_symbol_table();
    }

    /* Phase 4 & 5: TAC Generation & Interpretation */
    if (ast_root && error_count == 0) {
        ir_generate(ast_root);
        print_tac_table();
        ir_execute();
    }

    print_errors();

    /* Phase 6: Export JSON for Visualizer */
    export_compiler_json(json_path, source_code, ast_root);
    printf("\nVisualizer JSON exported to: %s\n", json_path);

    ast_free(ast_root);
    free(source_code);

    return (error_count > 0) ? 1 : 0;
}
