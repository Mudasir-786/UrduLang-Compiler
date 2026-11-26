#ifndef TOKENS_H
#define TOKENS_H

#if !defined(YYTOKENTYPE) && !defined(YY_YY_BUILD_PARSER_TAB_H_INCLUDED) && !defined(USE_BISON)
enum yytokentype {
    TOK_EOF = 0,
    TOK_RAKHO = 258,
    TOK_INT_TYPE,
    TOK_FLOAT_TYPE,
    TOK_AGAR,
    TOK_WARNA,
    TOK_JAB_TAK,
    TOK_LIKHO,
    TOK_PARHO,
    TOK_ID,
    TOK_INT_LIT,
    TOK_FLOAT_LIT,
    TOK_PLUS,
    TOK_MINUS,
    TOK_MUL,
    TOK_DIV,
    TOK_MOD,
    TOK_LT,
    TOK_GT,
    TOK_LE,
    TOK_GE,
    TOK_EQ,
    TOK_NE,
    TOK_AND,
    TOK_OR,
    TOK_NOT,
    TOK_ASSIGN,
    TOK_SEMI,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE
};
#endif

#define MAX_TOKENS 4096
#define MAX_ERRORS 256

typedef struct {
    int line;
    char token_name[32];
    char lexeme[128];
} TokenRecord;

typedef struct {
    int line;
    char phase[24];
    char message[256];
} CompilerError;

extern TokenRecord token_table[MAX_TOKENS];
extern int token_count;

extern CompilerError error_table[MAX_ERRORS];
extern int error_count;

void record_token(int line, const char *token_name, const char *lexeme);
void record_error(int line, const char *phase, const char *message);
void print_token_table(void);
void print_errors(void);

#endif /* TOKENS_H */