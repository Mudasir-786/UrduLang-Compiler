%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "tokens.h"

extern int yylex(void);
extern int yylineno;
extern char *yytext;

ASTNode *ast_root = NULL;

void yyerror(const char *s) {
    char msg[256];
    snprintf(msg, sizeof(msg), "%s near '%s'", s, yytext ? yytext : "EOF");
    record_error(yylineno, "Syntax", msg);
}
%}

/* Bison %code requires taake ASTNode aur DataType parser.tab.h mein bhi available hon */
%code requires {
    #include "ast.h"
}

/* Semantic value types (yylval) */
%union {
    int int_val;
    double float_val;
    char *str_val;
    DataType dtype;
    ASTNode *node;
}

/* Tokens with values */
%token <str_val>   TOK_ID
%token <int_val>   TOK_INT_LIT
%token <float_val> TOK_FLOAT_LIT

/* Keywords & Operators */
%token TOK_RAKHO TOK_INT_TYPE TOK_FLOAT_TYPE
%token TOK_AGAR TOK_WARNA TOK_JAB_TAK TOK_LIKHO TOK_PARHO
%token TOK_PLUS TOK_MINUS TOK_MUL TOK_DIV TOK_MOD
%token TOK_LT TOK_GT TOK_LE TOK_GE TOK_EQ TOK_NE
%token TOK_AND TOK_OR TOK_NOT
%token TOK_ASSIGN TOK_SEMI TOK_LPAREN TOK_RPAREN TOK_LBRACE TOK_RBRACE

/* Non-terminal types */
%type <node> program stmt_list stmt decl_stmt assign_stmt if_stmt while_stmt print_stmt input_stmt block_stmt expr
%type <dtype> type_opt

/* Operator Precedence & Associativity (Lowest se Highest) */
%right TOK_ASSIGN
%left TOK_OR
%left TOK_AND
%left TOK_EQ TOK_NE
%left TOK_LT TOK_GT TOK_LE TOK_GE
%left TOK_PLUS TOK_MINUS
%left TOK_MUL TOK_DIV TOK_MOD
%right TOK_NOT UMINUS

/* Dangling-Else Conflict Resolution:
   'warna' ko sab se qareebi unmatched 'agar' se bind karta hai */
%nonassoc LOWER_THAN_ELSE
%nonassoc TOK_WARNA

%%

program
    : stmt_list
        { ast_root = $1; $$ = $1; }
    ;

stmt_list
    : /* empty */
        { $$ = NULL; }
    | stmt_list stmt
        { $$ = ast_append_stmt($1, $2); }
    ;

stmt
    : decl_stmt     { $$ = $1; }
    | assign_stmt   { $$ = $1; }
    | if_stmt       { $$ = $1; }
    | while_stmt    { $$ = $1; }
    | print_stmt    { $$ = $1; }
    | input_stmt    { $$ = $1; }
    | block_stmt    { $$ = $1; }
    /* Panic-Mode Syntax Error Recovery */
    | error TOK_SEMI
        {
            yyerrok;
            $$ = NULL;
        }
    | error TOK_RBRACE
        {
            yyerrok;
            $$ = NULL;
        }
    ;

decl_stmt
    : TOK_RAKHO type_opt TOK_ID TOK_ASSIGN expr TOK_SEMI
        {
            $$ = ast_make_decl(yylineno, $2, $3, $5);
            free($3);
        }
    | TOK_RAKHO type_opt TOK_ID TOK_SEMI
        {
            $$ = ast_make_decl(yylineno, $2, $3, NULL);
            free($3);
        }
    ;

type_opt
    : /* empty: type initializer se infer hoga */
        { $$ = TYPE_UNKNOWN; }
    | TOK_INT_TYPE
        { $$ = TYPE_INT; }
    | TOK_FLOAT_TYPE
        { $$ = TYPE_FLOAT; }
    ;

assign_stmt
    : TOK_ID TOK_ASSIGN expr TOK_SEMI
        {
            $$ = ast_make_assign(yylineno, $1, $3);
            free($1);
        }
    ;

if_stmt
    : TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt %prec LOWER_THAN_ELSE
        { $$ = ast_make_if(yylineno, $3, $5, NULL); }
    | TOK_AGAR TOK_LPAREN expr TOK_RPAREN stmt TOK_WARNA stmt
        { $$ = ast_make_if(yylineno, $3, $5, $7); }
    ;

while_stmt
    : TOK_JAB_TAK TOK_LPAREN expr TOK_RPAREN stmt
        { $$ = ast_make_while(yylineno, $3, $5); }
    ;

print_stmt
    : TOK_LIKHO TOK_LPAREN expr TOK_RPAREN TOK_SEMI
        { $$ = ast_make_print(yylineno, $3); }
    ;

input_stmt
    : TOK_PARHO TOK_LPAREN TOK_ID TOK_RPAREN TOK_SEMI
        {
            $$ = ast_make_input(yylineno, $3);
            free($3);
        }
    ;

block_stmt
    : TOK_LBRACE stmt_list TOK_RBRACE
        { $$ = ast_make_block(yylineno, $2); }
    ;

expr
    : expr TOK_OR expr      { $$ = ast_make_binop(yylineno, "||", $1, $3); }
    | expr TOK_AND expr     { $$ = ast_make_binop(yylineno, "&&", $1, $3); }
    | expr TOK_EQ expr      { $$ = ast_make_binop(yylineno, "==", $1, $3); }
    | expr TOK_NE expr      { $$ = ast_make_binop(yylineno, "!=", $1, $3); }
    | expr TOK_LT expr      { $$ = ast_make_binop(yylineno, "<",  $1, $3); }
    | expr TOK_GT expr      { $$ = ast_make_binop(yylineno, ">",  $1, $3); }
    | expr TOK_LE expr      { $$ = ast_make_binop(yylineno, "<=", $1, $3); }
    | expr TOK_GE expr      { $$ = ast_make_binop(yylineno, ">=", $1, $3); }
    | expr TOK_PLUS expr    { $$ = ast_make_binop(yylineno, "+",  $1, $3); }
    | expr TOK_MINUS expr   { $$ = ast_make_binop(yylineno, "-",  $1, $3); }
    | expr TOK_MUL expr     { $$ = ast_make_binop(yylineno, "*",  $1, $3); }
    | expr TOK_DIV expr     { $$ = ast_make_binop(yylineno, "/",  $1, $3); }
    | expr TOK_MOD expr     { $$ = ast_make_binop(yylineno, "%",  $1, $3); }
    | TOK_NOT expr          { $$ = ast_make_unop(yylineno, "!", $2); }
    | TOK_MINUS expr %prec UMINUS
                            { $$ = ast_make_unop(yylineno, "-", $2); }
    | TOK_LPAREN expr TOK_RPAREN
                            { $$ = $2; }
    | TOK_ID
        {
            $$ = ast_make_id(yylineno, $1);
            free($1);
        }
    | TOK_INT_LIT
        { $$ = ast_make_int(yylineno, $1); }
    | TOK_FLOAT_LIT
        { $$ = ast_make_float(yylineno, $1); }
    ;

%%