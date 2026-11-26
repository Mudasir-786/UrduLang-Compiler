#include <stdio.h>
#include <stdlib.h>
#include "ast.h"
#include "tokens.h"

extern int yyparse(void);
extern FILE *yyin;
extern ASTNode *ast_root;

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <source_file.urdu>\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        perror("Error opening source file");
        return 1;
    }

    yyparse();
    fclose(yyin);

    printf("\n================ ABSTRACT SYNTAX TREE ================\n");
    if (ast_root) {
        ast_print(ast_root, 0);
    } else {
        printf("(Empty AST)\n");
    }
    printf("======================================================\n");

    print_errors();
    ast_free(ast_root);

    return (error_count > 0) ? 1 : 0;
}