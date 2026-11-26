#ifndef AST_H
#define AST_H

typedef enum {
    TYPE_UNKNOWN = 0,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_BOOL,
    TYPE_ERROR
} DataType;

typedef enum {
    AST_PROGRAM,
    AST_STMT_LIST,
    AST_DECL,
    AST_ASSIGN,
    AST_IF,
    AST_WHILE,
    AST_PRINT,
    AST_INPUT,
    AST_BLOCK,
    AST_BINOP,
    AST_UNOP,
    AST_ID,
    AST_INT_LIT,
    AST_FLOAT_LIT
} ASTNodeKind;

typedef struct ASTNode {
    ASTNodeKind kind;
    int line;
    DataType inferred_type; /* Semantic phase mein fill hoga */

    /* Node data */
    char op[16];            /* Operator (+, -, ==, &&, etc.) ya variable name */
    DataType decl_type;     /* Declaration mein explicit type (int/float/unknown) */
    int int_val;            /* Integer literal value */
    double float_val;       /* Float literal value */

    /* Tree pointers */
    struct ASTNode *left;   /* Condition, LHS, ya pehla child */
    struct ASTNode *right;  /* Body, RHS, ya true-branch */
    struct ASTNode *third;  /* Else-branch (sirf AST_IF ke liye) */
    struct ASTNode *next;   /* Statement list mein agli statement */
} ASTNode;

/* AST Constructors */
ASTNode *ast_make_stmt_list(ASTNode *first);
ASTNode *ast_append_stmt(ASTNode *list, ASTNode *stmt);
ASTNode *ast_make_decl(int line, DataType decl_type, const char *name, ASTNode *init_expr);
ASTNode *ast_make_assign(int line, const char *name, ASTNode *expr);
ASTNode *ast_make_if(int line, ASTNode *cond, ASTNode *then_branch, ASTNode *else_branch);
ASTNode *ast_make_while(int line, ASTNode *cond, ASTNode *body);
ASTNode *ast_make_print(int line, ASTNode *expr);
ASTNode *ast_make_input(int line, const char *name);
ASTNode *ast_make_block(int line, ASTNode *stmt_list);
ASTNode *ast_make_binop(int line, const char *op, ASTNode *left, ASTNode *right);
ASTNode *ast_make_unop(int line, const char *op, ASTNode *operand);
ASTNode *ast_make_id(int line, const char *name);
ASTNode *ast_make_int(int line, int val);
ASTNode *ast_make_float(int line, double val);

/* Helper functions */
const char *ast_kind_name(ASTNodeKind kind);
const char *data_type_name(DataType t);
void ast_print(ASTNode *node, int indent);
void ast_free(ASTNode *node);

#endif /* AST_H */