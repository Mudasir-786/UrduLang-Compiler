cat << 'EOF' > src/lexer.l
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef USE_BISON
#include "parser.tab.h"
#endif
#include "tokens.h"

TokenRecord token_table[MAX_TOKENS];
int token_count = 0;

CompilerError error_table[MAX_ERRORS];
int error_count = 0;

void record_token(int line, const char *token_name, const char *lexeme) {
    if (token_count < MAX_TOKENS) {
        token_table[token_count].line = line;
        strncpy(token_table[token_count].token_name, token_name, 31);
        token_table[token_count].token_name[31] = '\0';
        strncpy(token_table[token_count].lexeme, lexeme, 127);
        token_table[token_count].lexeme[127] = '\0';
        token_count++;
    }
}

void record_error(int line, const char *phase, const char *message) {
    if (error_count < MAX_ERRORS) {
        error_table[error_count].line = line;
        strncpy(error_table[error_count].phase, phase, 23);
        error_table[error_count].phase[23] = '\0';
        strncpy(error_table[error_count].message, message, 255);
        error_table[error_count].message[255] = '\0';
        error_count++;
    }
    fprintf(stderr, "Line %d [%s Error]: %s\n", line, phase, message);
}

void print_token_table(void) {
    printf("\n================ TOKEN TABLE ================\n");
    printf("%-6s | %-16s | %-20s\n", "Line", "Token", "Lexeme");
    printf("---------------------------------------------\n");
    for (int i = 0; i < token_count; i++) {
        printf("%-6d | %-16s | %-20s\n",
               token_table[i].line,
               token_table[i].token_name,
               token_table[i].lexeme);
    }
    printf("=============================================\n");
}

void print_errors(void) {
    if (error_count == 0) {
        printf("\nNo errors found.\n");
        return;
    }
    printf("\n================ ERRORS (%d) ================\n", error_count);
    for (int i = 0; i < error_count; i++) {
        printf("Line %d [%s]: %s\n",
               error_table[i].line,
               error_table[i].phase,
               error_table[i].message);
    }
}
%}

%option noyywrap
%option yylineno

DIGIT       [0-9]
LETTER      [a-zA-Z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
FLOAT_LIT   {DIGIT}+\.{DIGIT}+
WHITESPACE  [ \t\r]+

%%

"//".*              { }
{WHITESPACE}        { }
\n                  { }

"rakho"|"var"|"let"             { record_token(yylineno, "TOK_RAKHO", yytext); return TOK_RAKHO; }
"int"               { record_token(yylineno, "TOK_INT_TYPE", yytext); return TOK_INT_TYPE; }
"float"             { record_token(yylineno, "TOK_FLOAT_TYPE", yytext); return TOK_FLOAT_TYPE; }
"agar"|"if"              { record_token(yylineno, "TOK_AGAR", yytext); return TOK_AGAR; }
"warna"|"else"             { record_token(yylineno, "TOK_WARNA", yytext); return TOK_WARNA; }
"jab_tak"|"while"           { record_token(yylineno, "TOK_JAB_TAK", yytext); return TOK_JAB_TAK; }
"likho"|"print"             { record_token(yylineno, "TOK_LIKHO", yytext); return TOK_LIKHO; }
"parho"|"input"|"scan"             { record_token(yylineno, "TOK_PARHO", yytext); return TOK_PARHO; }

"<="                { record_token(yylineno, "TOK_LE", yytext); return TOK_LE; }
">="                { record_token(yylineno, "TOK_GE", yytext); return TOK_GE; }
"=="                { record_token(yylineno, "TOK_EQ", yytext); return TOK_EQ; }
"!="                { record_token(yylineno, "TOK_NE", yytext); return TOK_NE; }
"&&"                { record_token(yylineno, "TOK_AND", yytext); return TOK_AND; }
"||"                { record_token(yylineno, "TOK_OR", yytext); return TOK_OR; }

"+"                 { record_token(yylineno, "TOK_PLUS", yytext); return TOK_PLUS; }
"-"                 { record_token(yylineno, "TOK_MINUS", yytext); return TOK_MINUS; }
"*"                 { record_token(yylineno, "TOK_MUL", yytext); return TOK_MUL; }
"/"                 { record_token(yylineno, "TOK_DIV", yytext); return TOK_DIV; }
"%"                 { record_token(yylineno, "TOK_MOD", yytext); return TOK_MOD; }
"<"                 { record_token(yylineno, "TOK_LT", yytext); return TOK_LT; }
">"                 { record_token(yylineno, "TOK_GT", yytext); return TOK_GT; }
"!"                 { record_token(yylineno, "TOK_NOT", yytext); return TOK_NOT; }
"="                 { record_token(yylineno, "TOK_ASSIGN", yytext); return TOK_ASSIGN; }
";"                 { record_token(yylineno, "TOK_SEMI", yytext); return TOK_SEMI; }
"("                 { record_token(yylineno, "TOK_LPAREN", yytext); return TOK_LPAREN; }
")"                 { record_token(yylineno, "TOK_RPAREN", yytext); return TOK_RPAREN; }
"{"                 { record_token(yylineno, "TOK_LBRACE", yytext); return TOK_LBRACE; }
"}"                 { record_token(yylineno, "TOK_RBRACE", yytext); return TOK_RBRACE; }

{FLOAT_LIT}         {
                        record_token(yylineno, "TOK_FLOAT_LIT", yytext);
                        #ifdef USE_BISON
                        yylval.float_val = atof(yytext);
                        #endif
                        return TOK_FLOAT_LIT;
                    }
{INT_LIT}           {
                        record_token(yylineno, "TOK_INT_LIT", yytext);
                        #ifdef USE_BISON
                        yylval.int_val = atoi(yytext);
                        #endif
                        return TOK_INT_LIT;
                    }
{ID}                {
                        record_token(yylineno, "TOK_ID", yytext);
                        #ifdef USE_BISON
                        yylval.str_val = strdup(yytext);
                        #endif
                        return TOK_ID;
                    }

.                   {
                        char msg[128];
                        snprintf(msg, sizeof(msg), "Unexpected character '%s'", yytext);
                        record_error(yylineno, "Lexical", msg);
                    }

%%
