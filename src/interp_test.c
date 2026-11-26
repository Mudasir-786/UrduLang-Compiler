#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"
#include "ir.h"
#include "interp.h"
#include "tokens.h"

extern int yyparse(void);
extern FILE *yyin;
extern ASTNode *ast_root;

int main(int argc, char **argv) {
    if (argc < 2) return 1;
    yyin = fopen(argv[1], "r");
    if (!yyin) { perror("Error"); return 1; }
    yyparse();
    fclose(yyin);
    if (ast_root && error_count == 0) {
        semantic_analyze(ast_root);
        if (error_count == 0) {
            ir_generate(ast_root);
            ir_execute();
        }
    }
    print_errors();
    ast_free(ast_root);
    return (error_count > 0) ? 1 : 0;
}
