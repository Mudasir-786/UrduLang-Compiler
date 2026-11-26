#include <stdio.h>
#include <stdlib.h>
#include "tokens.h"

extern int yylex(void);
extern FILE *yyin;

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
    while (yylex() != 0) {}
    fclose(yyin);
    print_token_table();
    print_errors();
    return (error_count > 0) ? 1 : 0;
}