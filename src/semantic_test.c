#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "symtab.h"
#include "semantic.h"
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
    if (ast_root) semantic_analyze(ast_root);
    print_symbol_table();
    print_errors();
    ast_free(ast_root);
    return (error_count > 0) ? 1 : 0;
}
